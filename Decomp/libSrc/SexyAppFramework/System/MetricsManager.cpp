//
//  MetricsManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "MetricsManager.h"
#include "SexyAppBase.h"
#include "IDiagDriver.h"
#include "Buffer.h"

#include "Base64.h"
#include "Crypt/sha256.h"

using namespace Sexy;

std::string MetricsManager::sThrottlesSchemaJSON = "{  \"type\" : \"object\",  \"Throttles\" : {    \"type\" : \"object\",    \"additionalProperties\" : {      \"type\" : \"object\",      \"properties\" : {        \"value\" : {          \"type\" : \"number\",          \"required\" : true        },        \"admin\" : {          \"type\" : \"boolean\",          \"required\" : false        }      }    }  }}";

static const std::string kMetricsManagerVersion = "1.8";
static const std::string kMetricsCacheName = "MetricsCache";
static const std::string kDefaultGatsServer = "http://gats.popcap.com.cn";
static const std::string kGatsSchemaName = "GATS";
static const std::string kDefaultCopernicusServer = "http://stats.popcap.com.cn/";

static MetricsManager* sSharedMetricsManager = NULL;

/////////////// Hash ///////////////

namespace Sexy
{

std::string Hash(const std::string& theString)
{
	SHA256Context aContext;
	uint8 aDigest[SHA256_DIGEST_LENGTH];
	SHA256Init(&aContext);
	SHA256Update(&aContext, (const uint8*)"nonisrevenge902!0", sizeof("nonisrevenge902!0"));
	SHA256Update(&aContext, (const uint8*)theString.data(), theString.length());
	SHA256Final(&aContext, aDigest);

	Base64 aBase64;
	uchar* aBuffer = new uchar[aBase64.SizeForEncodeBuffer(SHA256_DIGEST_LENGTH)];
	size_t aLength = aBase64.Encode(aBuffer, aDigest, SHA256_DIGEST_LENGTH);
	std::string aResult((char*)aBuffer, aLength);
	delete[] aBuffer;
	return aResult;
}

}

/////////////// Lifecycle ///////////////

MetricsManager::MetricsManager()
	: mNetwork(NULL)
	, mGatsData(StructuredData::EMPTY_OBJECT)
	, mGatsTimestamp(0)
	, mErrorTimestamp(0)
	, mDefaultThrottle(0)
	, mAppLaunchDefaultThrottle(1.0)
	, mMetricsEnabled(true)
	, mGatsServer(kDefaultGatsServer)
	, mCopernicusServer(kDefaultCopernicusServer)
	, mLaunchStandard(true)
	, mReportsLimit(1000)
	, mActiveReport(NULL)
	, mRequestThrottleIssued(false)
{
	mRand.SRand(time(NULL));
	mSamplingKey = (uint32)mRand.Next() * (1.0 / 2147483647.0);

	const char* aDeviceId = gSexyAppBase->mDiagDriver->GetInfoString(IDiagDriver::INFO_DeviceID);
	mDeviceId = aDeviceId ? Hash(aDeviceId) : "";

	mProductName = gSexyAppBase->mProdName;
	mClientVersion = gSexyAppBase->mProductVersion;
	mPlatformName = "Android";
}

MetricsManager::~MetricsManager()
{
}

/////////////// Accessors ///////////////

MetricsManager* MetricsManager::SharedMetricsManagerOptional()
{
	return sSharedMetricsManager;
}

MetricsManager* MetricsManager::SharedMetricsManagerRequired()
{
	if (sSharedMetricsManager == NULL)
		sSharedMetricsManager = new MetricsManager();
	return sSharedMetricsManager;
}

void MetricsManager::DeleteSharedMetricsManager()
{
	if (sSharedMetricsManager)
	{
		delete sSharedMetricsManager;
		sSharedMetricsManager = NULL;
	}
}

const std::string MetricsManager::VersionString() const
{
	return StrFormat("%s;%d", kMetricsManagerVersion.c_str(), 2);
}

void MetricsManager::RegisterThrottlesSchema()
{
	mNetwork->RegisterSchemaJSON(kGatsSchemaName, sThrottlesSchemaJSON, NULL);
}

void MetricsManager::SetCacheReportLimit(size_t reportCount)
{
	mReportsLimit = reportCount;
}

void MetricsManager::SetPlatformName(const std::string& platformName)
{
	mPlatformName = platformName;
}

void MetricsManager::SetProductName(const std::string& productName)
{
	mProductName = productName;
}

void MetricsManager::SetSkuCode(const std::string& skuCode)
{
	mSkuCode = skuCode;
}

void MetricsManager::SetClientVersion(const std::string& clientVersion)
{
	mClientVersion = clientVersion;
}

void MetricsManager::SetAppLaunchDefaultThrottle(double throttle)
{
	mAppLaunchDefaultThrottle = throttle;
}

void MetricsManager::SetSamplingKey(double samplingKey)
{
	mSamplingKey = samplingKey;
}

void MetricsManager::ClearSamplingConditions()
{
	mSamplingConditions.clear();
}

void MetricsManager::AddSamplingCondition(const std::string& condition)
{
	mSamplingConditions.insert(condition);
}

void MetricsManager::SetGatsServer(const std::string& url)
{
	mGatsServer = url;
}

void MetricsManager::SetCopernicusServer(const std::string& url)
{
	mCopernicusServer = url;
}

const std::string& MetricsManager::PlatformName() const
{
	return mPlatformName;
}

const std::string& MetricsManager::ProductName() const
{
	return mProductName;
}

const std::string& MetricsManager::ClientVersion() const
{
	return mClientVersion;
}

const std::string& MetricsManager::DeviceId() const
{
	return mDeviceId;
}

double MetricsManager::SamplingKey() const
{
	return mSamplingKey;
}

time_t MetricsManager::GatsTimestamp() const
{
	return mGatsTimestamp;
}

const StructuredData* MetricsManager::GatsErrorResponse() const
{
	return &mErrorResponse;
}

time_t MetricsManager::GatsErrorTimestamp() const
{
	return mErrorTimestamp;
}

const std::string& MetricsManager::GatsServer() const
{
	return mGatsServer;
}

const std::string& MetricsManager::CopernicusServer() const
{
	return mCopernicusServer;
}

/////////////// Reports ///////////////

void MetricsManager::Enable(bool enable)
{
	mMetricsEnabled = enable;
	if (!enable)
	{
		delete mActiveReport;
		mActiveReport = NULL;
	}
}

StructuredData* MetricsManager::BeginReport(const std::string& metricsType, const std::string& metricsVersion)
{
	return BeginReportHelper(metricsType, metricsVersion, GetThrottleValue(metricsType, mDefaultThrottle));
}

StructuredData* MetricsManager::BeginReportUnthrottled(const std::string& metricsType, const std::string& metricsVersion)
{
	return BeginReportHelper(metricsType, metricsVersion, 1);
}

void MetricsManager::ReportNumber(const std::string& name, double value)
{
	if (mActiveReport)
		mActiveReport->data.AddNumber(name.c_str(), value);
}

void MetricsManager::ReportInteger(const std::string& name, int64 value)
{
	if (mActiveReport)
		mActiveReport->data.AddInteger(name.c_str(), value);
}

void MetricsManager::ReportBoolean(const std::string& name, bool value)
{
	if (mActiveReport)
		mActiveReport->data.AddBoolean(name.c_str(), value);
}

void MetricsManager::ReportString(const std::string& name, const std::string& value)
{
	if (mActiveReport)
		mActiveReport->data.AddString(name.c_str(), value.c_str());
}

void MetricsManager::ReportHashedString(const std::string& name, const std::string& value)
{
	if (mActiveReport)
	{
		std::string aHash = Hash(value);
		mActiveReport->data.AddString(name.c_str(), aHash.c_str());
	}
}

void MetricsManager::ReportDeviceId(const std::string& name)
{
	if (mActiveReport)
		mActiveReport->data.AddString(name.c_str(), mDeviceId.c_str());
}

void MetricsManager::EndReport()
{
	if (mActiveReport)
	{
		gSexyAppBase->mHttpDriver->GetNetworkStatus();
		time_t now = time(NULL);
		mActiveReport->data.AddInteger("UnixTime", now);
		mActiveReport->data.EndObject();
		mReports.push_back(mActiveReport);
		mActiveReport = NULL;
	}
	SendReports();
}

StructuredData* MetricsManager::BeginReportHelper(const std::string& metricsType, const std::string& metricsVersion, const int samplingProb)
{
	delete mActiveReport;
	if (mMetricsEnabled && mSamplingKey < samplingProb)
	{
		mActiveReport = new Report();
		mActiveReport->data.BeginObject();
		mActiveReport->data.AddString("MetricsType", metricsType);
		mActiveReport->data.AddString("MetricsVersion", metricsVersion);
		mActiveReport->data.AddString("ClientVersion", mClientVersion);
		mActiveReport->data.AddString("PlatformName", mPlatformName);
		mActiveReport->data.AddString("ProductName", mProductName);
		mActiveReport->data.AddNumber("SamplingProb", samplingProb);
		return &mActiveReport->data;
	}
	return NULL;
}

void MetricsManager::ReportAppLaunch()
{
	if (mLaunchSourceType.empty())
		return;

	double aThrottle = GetThrottleValue("AppLaunch", 1.0);
	if (mMetricsEnabled && mSamplingKey < aThrottle)
	{
		IDiagDriver* aDiag = gSexyAppBase->mDiagDriver;
		std::string aHardwareVersion = aDiag->GetInfoStringSafe(IDiagDriver::INFO_HardwareModel);
		std::string aOSVersion = aDiag->GetInfoStringSafe(IDiagDriver::INFO_OSVersion);
		std::string aLaunchType;
		if (mLastLaunchVersion.empty())
			aLaunchType = "Install";
		else if (mLastLaunchVersion != mClientVersion)
			aLaunchType = "Upgrade";
		else if (mLaunchStandard)
			aLaunchType = "Standard";
		else
			aLaunchType = "Foreground";
		mLaunchStandard = false;
		mLastLaunchVersion = mClientVersion;

		mActiveReport = new Report();
		mActiveReport->data.BeginObject();
		mActiveReport->data.AddString("ProductName", "Common");
		mActiveReport->data.AddString("PlatformName", "Mobile");
		mActiveReport->data.AddString("MetricsType", "AppLaunch");
		mActiveReport->data.AddString("MetricsVersion", "v1.0");
		mActiveReport->data.AddString("ClientVersion", mClientVersion);
		mActiveReport->data.AddNumber("SamplingProb", aThrottle);
		mActiveReport->data.AddString("DeviceID", mDeviceId);
		mActiveReport->data.AddString("OSVersion", aOSVersion);
		mActiveReport->data.AddString("HardwareVersion", aHardwareVersion);
		mActiveReport->data.AddString("Product", mProductName);
		mActiveReport->data.AddString("Platform", mPlatformName);
		mActiveReport->data.AddString("LaunchType", aLaunchType);
		mActiveReport->data.AddString("SourceType", mLaunchSourceType);
		mActiveReport->data.AddString("SourceSubtype1", mLaunchSourceSubtype1);
		mActiveReport->data.AddString("SourceSubtype2", mLaunchSourceSubtype2);
		mActiveReport->data.AddString("SourceSubtype3", mLaunchSourceSubtype3);
		if (mSkuCode.empty())
			mActiveReport->data.AddNull("SKUCode");
		else
			mActiveReport->data.AddString("SKUCode", mSkuCode);
		EndReport();

		mLaunchSourceType.clear();
		mLaunchSourceSubtype1.clear();
		mLaunchSourceSubtype2.clear();
		mLaunchSourceSubtype3.clear();
	}
}

/////////////// GATS ///////////////

double MetricsManager::GetThrottleValue(const std::string& metricsType, double defaultThrottle)
{
	if (mGatsData.Readable())
	{
		const StructuredData::Value* throttles = mGatsData.ObjectForPath("$.Throttles");
		if (throttles)
		{
			const StructuredData::Value* throttle = throttles->ObjectForName(metricsType.c_str());
			if (throttle)
			{
				double value = throttle->NumberForName("value", mDefaultThrottle);
				const StructuredData::Value* conditions = throttle->ObjectForName("conditions");
				if (conditions)
				{
					Conditions::iterator it;
					for (it = mSamplingConditions.begin(); it != mSamplingConditions.end(); ++it)
						value = std::max(value, conditions->NumberForName(it->c_str(), 0));
				}
				EnsureGatsThrottleFreshness();
				return value;
			}
		}
	}
	return defaultThrottle;
}

void MetricsManager::LogThrottles()
{
	if (mGatsData.Readable())
	{
		const StructuredData::Value* throttles = mGatsData.ObjectForPath("$.Throttles");
		if (throttles)
		{
			OutputDebugStrF("MetricsManager throttles: (%d)\n", throttles->ChildCount());
			for (const StructuredData::Value* throttle = throttles->ChildrenBegin(); throttle != throttles->ChildrenEnd(); throttle = throttle->Next())
				OutputDebugStrF("   %s = %f\n", throttle->Name(), throttle->NumberForPath(".value", -1.0));
		}
	}
}

std::string MetricsManager::GatsPath() const
{
	std::string aProduct = StringToLower(mProductName);
	std::string aPlatform = StringToLower(mPlatformName);
	return StrFormat("/v2/%s-%s.json", aProduct.c_str(), aPlatform.c_str());
}

const StructuredData::Value* MetricsManager::GatsValueForPath(const std::string& path)
{
	if (!mGatsData.Readable())
		return NULL;
	EnsureGatsThrottleFreshness();
	return mGatsData.ValueForPath(path.c_str());
}

void MetricsManager::ServiceRequestValidated(const StructuredData* response, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mGatsTimestamp = time(NULL);
		mGatsData.Clear();
		mGatsData.Clone(*response);
		mRequestThrottleIssued = false;
		ReportAppLaunch();
		OutputDebugStrF("METRICS MANAGER: ANDROID REPORTING APP LAUNCH");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		ClearSentReports();
	}
}

void MetricsManager::ServiceRequestCompleted(const StructuredData* response, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mErrorTimestamp = time(NULL);
		mErrorResponse.Clear();
		mErrorResponse.Clone(*response);
		mRequestThrottleIssued = false;
		OutputDebugStrF("MetricsManager recieved invalid GATS response.\n");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		ClearSentReports();
	}
}

void MetricsManager::ServiceRequestCompleted(ImageLib::Image*& image, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mErrorTimestamp = time(NULL);
		mErrorResponse.Clear();
		mRequestThrottleIssued = false;
		OutputDebugStrF("MetricsManager recieved a pretty picture from GATS.  O_o\n");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		ClearSentReports();
	}
}

void MetricsManager::ServiceRequestCompleted(const Buffer* buffer, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mErrorTimestamp = time(NULL);
		mErrorResponse.Clear();
		mRequestThrottleIssued = false;
		OutputDebugStrF("MetricsManager received unrecognized GATS response.\n");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		ClearSentReports();
	}
}

void MetricsManager::ServiceResumableRequestCompleted(const std::string& filePath, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mErrorTimestamp = time(NULL);
		mErrorResponse.Clear();
		mRequestThrottleIssued = false;
		OutputDebugStrF("MetricsManager received unrecognized GATS response.\n");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		ClearSentReports();
	}
}

void MetricsManager::ServiceProgressUpdate(uint64 inNumBytesDownloaded, uint64 inTotalBytes, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mErrorTimestamp = time(NULL);
		mErrorResponse.Clear();
		mRequestThrottleIssued = false;
		OutputDebugStrF("MetricsManager received unrecognized GATS response.\n");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		ClearSentReports();
	}
}

void MetricsManager::ServiceRequestFailed(const StructuredData* response, const void* context)
{
	if ((intptr_t)context == GET_THROTTLES)
	{
		mErrorTimestamp = time(NULL);
		mErrorResponse.Clear();
		mErrorResponse.Clone(*response);
		mRequestThrottleIssued = false;
		OutputDebugStrF("MetricsManager received no GATS response.\n");
	}
	else if ((intptr_t)context == POST_METRICS)
	{
		mReports.insert(mReports.begin(), mSentReports.begin(), mSentReports.end());
		mSentReports.clear();
	}
}

void MetricsManager::EnforceReportsLimit()
{
	size_t aCount = mReports.size();
	if (aCount > mReportsLimit)
	{
		aCount -= mReportsLimit;
		std::for_each(mReports.begin(), mReports.begin() + aCount, [](Report* report){ delete report; });
		mReports.erase(mReports.begin(), mReports.begin() + aCount);
	}
}

void MetricsManager::ClearReports()
{
	std::for_each(mReports.begin(), mReports.end(), [](Report* report){ delete report; });
	mReports.clear();
}

void MetricsManager::ClearSentReports()
{
	std::for_each(mSentReports.begin(), mSentReports.end(), [](Report* report){ delete report; });
	mSentReports.clear();
}

/////////////// Persistence ///////////////

void MetricsManager::Save()
{
	Buffer aBuffer;
	aBuffer.WriteInt32('MMRC');
	aBuffer.WriteInt32(2);
	aBuffer.WriteDouble(mSamplingKey);
	aBuffer.WriteString(mLastLaunchVersion);
	mGatsData.WriteToBuffer(&aBuffer);
	aBuffer.WriteInt32(mReports.size());
	for (Reports::iterator it = mReports.begin(); it != mReports.end(); ++it)
	{
		Report* aReport = *it;
		aBuffer.WriteInt32(aReport->creationTime);
		aReport->data.WriteToBuffer(&aBuffer);
	}
	std::string aFolder = GetAppDataFolder();
	std::string aPath = aFolder + kMetricsCacheName;
	gSexyAppBase->WriteBufferToFile(aPath, &aBuffer);
}

void MetricsManager::SendReports()
{
	EnforceReportsLimit();
	if (gSexyAppBase->mHttpDriver->GetNetworkStatus() != IHttpDriver::NET_NOT_REACHABLE && mSentReports.empty() && !mReports.empty())
	{
		mSentReports = mReports;
		mReports.clear();

		time_t now = time(NULL);
		StructuredData aRequest;
		aRequest.BeginObject();
		aRequest.AddString("url", mCopernicusServer);
		aRequest.AddString("channel", mNetworkChannel);
		aRequest.BeginObject("postData");
		aRequest.BeginObject("meta");
		aRequest.AddInteger("posttime", now);
		aRequest.EndObject();
		aRequest.BeginArray("payloads");
		for (Reports::iterator it = mSentReports.begin(); it != mSentReports.end(); ++it)
			aRequest.AddValue((*it)->data.Root());
		aRequest.EndArray();
		aRequest.EndObject();
		aRequest.EndObject();

		EnsureNetworkServiceManager();
		mNetwork->MakeRequest(&aRequest, this, (const void*)POST_METRICS);	}
}

/////////////// Network ///////////////

void MetricsManager::UseNetworkServiceManager(NetworkServiceManager* nsm, const std::string& channel)
{
	mNetwork = nsm;
	mNetworkChannel = channel;
	RegisterThrottlesSchema();
}

void MetricsManager::EnsureNetworkServiceManager()
{
	if (mNetwork)
		return;
	mNetwork = NetworkServiceManager::DefaultNetworkServiceManager();
	mNetworkChannel.clear();
	RegisterThrottlesSchema();
}

void MetricsManager::RequestThrottles()
{
}

void MetricsManager::EnsureGatsThrottleFreshness()
{
	time_t now = time(NULL);
	IHttpDriver::NetworkStatus status = gSexyAppBase->mHttpDriver->GetNetworkStatus();
	if (!mRequestThrottleIssued && mMetricsEnabled && status != IHttpDriver::NET_NOT_REACHABLE && now - mGatsTimestamp > 300 && now - mErrorTimestamp > 300)
		RequestThrottles();
}

void MetricsManager::ResetOpenURL()
{
}

void MetricsManager::NetworkStatusChanged(IHttpDriver::NetworkStatus status)
{
	if (status != IHttpDriver::NET_NOT_REACHABLE)
		SendReports();
}

void MetricsManager::ApplicationActivated()
{
	OutputDebugStrF("METRICS MANAGER: APPLICATION ACTIVATED\n");
	time_t now = time(NULL);
	if (now < mGatsTimestamp)
		mGatsTimestamp = now;
	EnsureGatsThrottleFreshness();
}

void MetricsManager::ApplicationDeactivated()
{
	mLaunchSourceType.clear();
	mLaunchSourceSubtype1.clear();
	mLaunchSourceSubtype2.clear();
	mLaunchSourceSubtype3.clear();
	Save();
}

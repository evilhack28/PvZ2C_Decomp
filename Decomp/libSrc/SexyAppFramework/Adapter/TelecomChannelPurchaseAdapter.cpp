//
//  TelecomChannelPurchaseAdapter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "drivers/app/android/JavaInterface.h"
#include "PurchaseAdapters.h"
#include "LawnApp.h"
#include "TodLib/TodStringFile.h"
#include "GameCommon.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

TelecomChannelPurchaseAdapter::TelecomChannelPurchaseAdapter()
{
	__android_log_print(ANDROID_LOG_INFO, "TelecomChannelPurchase", "Let's get retarded!");
	ConstructJava(Android::Util::GetJNIEnv(), "com/popcap/purchase/TelecomChannel/TelecomChannelPurchase", "(J)V", this);
}

TelecomChannelPurchaseAdapter::~TelecomChannelPurchaseAdapter()
{
}

void TelecomChannelPurchaseAdapter::Initialize()
{
	IPurchaseAdapter::Initialize();
	__android_log_print(ANDROID_LOG_VERBOSE, "TelecomChannelPurchase", "Initialize");
	JavaInitializeSDK(Android::Util::GetJNIEnv(), mJavaObject);
}

void TelecomChannelPurchaseAdapter::Destory()
{
	IPurchaseAdapter::Destory();
	__android_log_print(ANDROID_LOG_VERBOSE, "TelecomChannelPurchase", "Destory");
	JavaDestorySDK(Android::Util::GetJNIEnv(), mJavaObject);
}

bool TelecomChannelPurchaseAdapter::LaunchMoreGamesWebpage()
{
	gLawnApp->OpenURL("http://wapgame.189.cn", false);
	return true;
}

/////////////// Accessors ///////////////

bool TelecomChannelPurchaseAdapter::CanPay()
{
	return true;
}

bool TelecomChannelPurchaseAdapter::NeedShowDialog()
{
	return true;
}

std::string TelecomChannelPurchaseAdapter::GetPurchasePlatform()
{
	return "TelecomChannel";
}

SexyString TelecomChannelPurchaseAdapter::GetAboutContentStringId()
{
	return L"[";
}

int TelecomChannelPurchaseAdapter::GetTodayRechargeMax()
{
	return 100;
}

int TelecomChannelPurchaseAdapter::GetMonthRechargeMax()
{
	return 300;
}

/////////////// Purchase ///////////////

ProductInfo TelecomChannelPurchaseAdapter::GetProductInfo(const std::string& productId)
{
	ProductInfo info = IPurchaseAdapter::GetProductInfo(productId);
	PlatformType platform = gLawnApp->GetPlatform();
	if ((platform >= PLATFORM_91_HD && platform <= PLATFORM_THIRD_CHANNEL_HD_END) || (platform >= PLATFORM_TELECOM_ANHUIYITUO_HD && platform <= PLATFORM_TELECOM_CHANNEL_HD_END))
	{
		if (productId == "com.popcap.ios.chs.PVZ2.diamonds3" || productId == "com.popcap.ios.chs.PVZ2.diamonds.newer.present")
			info.productCode = "406";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds4")
			info.productCode = "407";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds5")
			info.productCode = "408";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds6")
			info.productCode = "409";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_1")
			info.productCode = "5171724";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_2")
			info.productCode = "5171725";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_3" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_4" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_5" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_6")
			info.productCode = "TOOL21";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_7" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_8")
			info.productCode = "TOOL22";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_9" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_10" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_11" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_12" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_13" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_14" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_15" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_16" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_17" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_18")
			info.productCode = "TOOL23";
		else if (productId == "com.popcap.chs.PVZ2.buy.mower")
			info.productCode = "TOOL18";
		else if (productId == "com.popcap.chs.PVZ2.buy.present")
			info.productCode = "TOOL19";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds.gemreturn")
			info.productCode = "TOOL20";
		else if (productId == "com.popcap.chs.PVZ2.buy.1000coins")
			info.productCode = "TOOL21";
		else if (productId == "com.popcap.chs.PVZ2.buy.2000coins")
			info.productCode = "TOOL22";
		else if (productId == "com.popcap.chs.PVZ2.buy.3000coins")
			info.productCode = "TOOL23";
	}
	else
	{
		if (productId == "com.popcap.ios.chs.PVZ2.diamonds3" || productId == "com.popcap.ios.chs.PVZ2.diamonds.newer.present")
			info.productCode = "399";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds4")
			info.productCode = "398";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds5")
			info.productCode = "400";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds6")
			info.productCode = "401";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_1")
			info.productCode = "5171740";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_2")
			info.productCode = "5171741";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_3" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_4" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_5" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_6")
			info.productCode = "TOOL21";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_7" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_8")
			info.productCode = "TOOL22";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_9" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_10" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_11" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_12" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_13" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_14" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_15" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_16" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_17" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_18")
			info.productCode = "TOOL23";
		else if (productId == "com.popcap.chs.PVZ2.buy.mower")
			info.productCode = "TOOL18";
		else if (productId == "com.popcap.chs.PVZ2.buy.present")
			info.productCode = "TOOL19";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds.gemreturn")
			info.productCode = "TOOL20";
		else if (productId == "com.popcap.chs.PVZ2.buy.1000coins")
			info.productCode = "TOOL21";
		else if (productId == "com.popcap.chs.PVZ2.buy.2000coins")
			info.productCode = "TOOL22";
		else if (productId == "com.popcap.chs.PVZ2.buy.3000coins")
			info.productCode = "TOOL23";
	}
	return info;
}

void TelecomChannelPurchaseAdapter::RequestPay(const std::string& productId, const std::string& orderNumber)
{
	IPurchaseAdapter::RequestPay(productId, orderNumber);
	__android_log_print(ANDROID_LOG_VERBOSE, "TelecomChannelPurchase", "RequestPay( %s )", productId.c_str());
	ProductInfo info = GetProductInfo(productId);
	std::string productName = info.productName;
	std::string tips = StrFormat(SexyStringToUTF8String(LANG_TRANS_SEXY_STRING("[TELECOM_PURCHASE_TIPS]")).c_str(), info.productPrice, info.productName.c_str());
	std::string success = StrFormat(SexyStringToUTF8String(LANG_TRANS_SEXY_STRING("[TELECOM_PURCHASE_SUCCESS]")).c_str(), info.productName.c_str());
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring javaName = env->NewStringUTF(productName.c_str());
	jstring javaCode = env->NewStringUTF(info.productCode.c_str());
	jstring javaTips = env->NewStringUTF(tips.c_str());
	jstring javaSuccess = env->NewStringUTF(success.c_str());
	JavaRequestPay(env, mJavaObject, javaName, javaCode, javaTips, javaSuccess);
	env->DeleteLocalRef(javaName);
	env->DeleteLocalRef(javaCode);
	env->DeleteLocalRef(javaTips);
	env->DeleteLocalRef(javaSuccess);
}

/////////////// Java ///////////////

void TelecomChannelPurchaseAdapter::BindJavaMethods(JNIEnv* env, const JavaClass& javaClass)
{
	JavaDestorySDK.init(env, javaClass, "DestorySDK", "()V");
	JavaInitializeSDK.init(env, javaClass, "InitializeSDK", "()V");
	JavaRequestPay.init(env, javaClass, "RequestPay", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
}

void TelecomChannelPurchaseAdapter::BindNativeMethods(JNIEnv* env, const JavaClass& javaClass)
{
	JNINativeMethod methods[] =
	{
		{ "FirePaymentComplete", "(JI)V", (void*)PaymentHook },
	};

	javaClass.registerNatives(methods, 1);
}

void TelecomChannelPurchaseAdapter::PaymentHook(JNIEnv* env, jobject javaObject, jlong nativeObject, jint resultCode)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "TelecomChannelPurchase", "PaymentHook( %d )", resultCode);

	std::string receipt = "";
	IPurchaseAdapter* adapter = (IPurchaseAdapter*)nativeObject;
	switch (resultCode)
	{
	case BILLING_RESULT_SUCCESS:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentComplete, receipt);
		break;
	case BILLING_RESULT_FAILED:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::Error);
		break;
	case BILLING_RESULT_CANCELED:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::Canceled);
		break;
	case BILLING_RESULT_ALREADY_PAID:
		AndroidAppDriver::StaticEnqueueCallback(*adapter, &IPurchaseAdapter::OnPaymentIncomplete, IPurchaseDriver::AlreadyPaid);
		break;
	}
}

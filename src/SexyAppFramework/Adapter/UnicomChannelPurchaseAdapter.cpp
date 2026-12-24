//
//  UnicomChannelPurchaseAdapter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "drivers/app/android/JavaInterface.h"
#include "PurchaseAdapters.h"
#include "LawnApp.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

UnicomChannelPurchaseAdapter::UnicomChannelPurchaseAdapter()
{
	__android_log_print(ANDROID_LOG_INFO, "UnicomChannelPurchaseAdapter", "Let's get retarded!");
	ConstructJava(Android::Util::GetJNIEnv(), "com/popcap/purchase/UnicomChannel/UnicomChannelPurchase", "(J)V", this);
}

UnicomChannelPurchaseAdapter::~UnicomChannelPurchaseAdapter()
{
}

void UnicomChannelPurchaseAdapter::Initialize()
{
	IPurchaseAdapter::Initialize();
	__android_log_print(ANDROID_LOG_VERBOSE, "UnicomChannelPurchaseAdapter", "Initialize");
	JNIEnv* env = Android::Util::GetJNIEnv();
	std::string appId = "";
	PlatformType platform = gLawnApp->GetPlatform();
	if (platform == PLATFORM_CHINA_UNICOM)
		appId = "903865228220130726145458058600";
	else if (platform == PLATFORM_CHINA_UNICOM_HD)
		appId = "903865228220130907091022285400";
	jstring javaAppId = env->NewStringUTF(appId.c_str());
	JavaInitializeSDK(env, mJavaObject, javaAppId);
	env->DeleteLocalRef(javaAppId);
}

/////////////// Accessors ///////////////

bool UnicomChannelPurchaseAdapter::CanPay()
{
	return true;
}

bool UnicomChannelPurchaseAdapter::NeedShowDialog()
{
	return true;
}

std::string UnicomChannelPurchaseAdapter::GetPurchasePlatform()
{
	return "UnicomChannel";
}

SexyString UnicomChannelPurchaseAdapter::GetAboutContentStringId()
{
	return L"[";
}

int UnicomChannelPurchaseAdapter::GetTodayRechargeMax()
{
	return 300;
}

int UnicomChannelPurchaseAdapter::GetMonthRechargeMax()
{
	return 500;
}

/////////////// Purchase ///////////////

ProductInfo UnicomChannelPurchaseAdapter::GetProductInfo(const std::string& productId)
{
	ProductInfo info = IPurchaseAdapter::GetProductInfo(productId);
	PlatformType platform = gLawnApp->GetPlatform();
	if ((platform > PLATFORM_THIRD_CHANNEL_START && platform < PLATFORM_THIRD_CHANNEL_END) || platform == PLATFORM_CHINA_UNICOM || platform == PLATFORM_CHINA_TELECOM)
	{
		if (productId == "com.popcap.ios.chs.PVZ2.diamonds3" || productId == "com.popcap.ios.chs.PVZ2.diamonds.newer.present")
			info.productCode = "001";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds4")
			info.productCode = "002";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds5")
			info.productCode = "003";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds6")
			info.productCode = "004";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds.gemreturn")
			info.productCode = "005";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_1")
			info.productCode = "006";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_2")
			info.productCode = "007";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_3" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_4" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_5" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_6")
			info.productCode = "021";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_7" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_8")
			info.productCode = "022";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_9" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_10" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_11" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_12" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_13" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_14" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_15" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_16" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_17" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_18")
			info.productCode = "023";
		else if (productId == "com.popcap.chs.PVZ2.buy.mower")
			info.productCode = "019";
		else if (productId == "com.popcap.chs.PVZ2.buy.present")
			info.productCode = "020";
		else if (productId == "com.popcap.chs.PVZ2.buy.1000coins")
			info.productCode = "023";
		else if (productId == "com.popcap.chs.PVZ2.buy.2000coins")
			info.productCode = "021";
		else if (productId == "com.popcap.chs.PVZ2.buy.3000coins")
			info.productCode = "022";
	}
	else if ((platform >= PLATFORM_91_HD && platform <= PLATFORM_THIRD_CHANNEL_HD_END) || platform == PLATFORM_CHINA_UNICOM_HD || platform == PLATFORM_CHINA_TELECOM_HD)
	{
		if (productId == "com.popcap.ios.chs.PVZ2.diamonds3" || productId == "com.popcap.ios.chs.PVZ2.diamonds.newer.present")
			info.productCode = "001";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds4")
			info.productCode = "002";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds5")
			info.productCode = "003";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds6")
			info.productCode = "004";
		else if (productId == "com.popcap.ios.chs.PVZ2.diamonds.gemreturn")
			info.productCode = "005";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_1")
			info.productCode = "006";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_2")
			info.productCode = "007";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_3" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_4" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_5" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_6")
			info.productCode = "023";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_7" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_8")
			info.productCode = "021";
		else if (productId == "com.popcap.ios.chs.PVZ2.money.planttrial_9" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_10" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_11" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_12" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_13" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_14" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_15" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_16" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_17" || productId == "com.popcap.ios.chs.PVZ2.money.planttrial_18")
			info.productCode = "022";
		else if (productId == "com.popcap.chs.PVZ2.buy.mower")
			info.productCode = "019";
		else if (productId == "com.popcap.chs.PVZ2.buy.present")
			info.productCode = "020";
		else if (productId == "com.popcap.chs.PVZ2.buy.1000coins")
			info.productCode = "023";
		else if (productId == "com.popcap.chs.PVZ2.buy.2000coins")
			info.productCode = "021";
		else if (productId == "com.popcap.chs.PVZ2.buy.3000coins")
			info.productCode = "022";
	}
	return info;
}

void UnicomChannelPurchaseAdapter::RequestPay(const std::string& productId, const std::string& orderNumber)
{
	IPurchaseAdapter::RequestPay(productId, orderNumber);
	__android_log_print(ANDROID_LOG_VERBOSE, "UnicomChannelPurchaseAdapter", "RequestPay( %s )", productId.c_str());
	ProductInfo info = GetProductInfo(productId);
	if (info.productCode == "")
	{
		OnPaymentIncomplete(IPurchaseDriver::Error);
		return;
	}

	std::string price;
	std::stringstream stream(std::ios_base::out | std::ios_base::in);
	stream << info.productPrice;
	stream >> price;
	JNIEnv* env = Android::Util::GetJNIEnv();
	jstring javaName = env->NewStringUTF(info.productName.c_str());
	jstring javaPrice = env->NewStringUTF(price.c_str());
	jstring javaCode = env->NewStringUTF(info.productCode.c_str());
	JavaRequestPay(env, mJavaObject, javaName, javaPrice, javaCode);
	env->DeleteLocalRef(javaName);
	env->DeleteLocalRef(javaPrice);
	env->DeleteLocalRef(javaCode);
}

/////////////// Java ///////////////

void UnicomChannelPurchaseAdapter::BindJavaMethods(JNIEnv* env, const JavaClass& javaClass)
{
	JavaInitializeSDK.init(env, javaClass, "InitSDK", "(Ljava/lang/String;)V");
	JavaRequestPay.init(env, javaClass, "RequestPay", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
}

void UnicomChannelPurchaseAdapter::BindNativeMethods(JNIEnv* env, const JavaClass& javaClass)
{
	JNINativeMethod methods[] =
	{
		{ "FirePaymentComplete", "(JI)V", (void*)PaymentHook },
	};

	javaClass.registerNatives(methods, 1);
}

void UnicomChannelPurchaseAdapter::PaymentHook(JNIEnv* env, jobject javaObject, jlong nativeObject, jint resultCode)
{
	__android_log_print(ANDROID_LOG_VERBOSE, "UnicomChannelPurchaseAdapter", "PaymentHook( %d )", resultCode);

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

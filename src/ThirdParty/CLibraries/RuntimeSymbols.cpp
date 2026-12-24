//
//  RuntimeSymbols.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-24.
//

#include "SexyAppFramework/Common.h"

#include <string>
#include <jni.h>
#include <android/log.h>

#include "PvZ/LawnApp.h"
#include "PvZ/TodLib/TodCommon.h"
#include "PvZ/TodLib/TodStringFile.h"
#include "PvZ/wechat/android/WGPlatformObserverForSO.h"
#include "PvZ/wechat/android/WGPlatform.h"
#include "PvZ/wechat/android/WGPlatformObserver.h"

extern JavaVM* g_JavaVM;
void InitCrashReport();
bool LawnGetCloseRequest();

namespace Android
{
	namespace Native
	{
		bool Native_GameAppInitialize(JNIEnv* env, jobject InGameObj, jobject InGLViewObj, jobject InHttpObj, jobject InPackageManagerObj);
		void Native_GameAppTeardown(JNIEnv* env, jobject thisObj);
	}
}

/////////////// Crashlytics ///////////////

// The reporting calls are compiled out: every one is an empty function in the game.
void CrashlyticsStubSetString(const std::string&, const std::string&) {}
void CrashlyticsStubSetInt(const std::string&, int) {}
void CrashlyticsStubSetBool(const std::string&, bool) {}
void CrashlyticsStubSetFloat(const std::string&, float) {}
void CrashlyticsStubLog(const std::string&) {}

extern "C" void CrashlyticsSetString(const char* key, const char* value)
{
	CrashlyticsStubSetString(key, value);
}

extern "C" void CrashlyticsSetInt(const char* key, int value)
{
	CrashlyticsStubSetInt(key, value);
}

extern "C" void CrashlyticsSetBool(const char* key, bool value)
{
	CrashlyticsStubSetBool(key, value);
}

extern "C" void CrashlyticsSetFloat(const char* key, float value)
{
	CrashlyticsStubSetFloat(key, value);
}

extern "C" void CrashlyticsLog(const char* message)
{
	CrashlyticsStubLog(message);
}

/////////////// JNI ///////////////

struct JVMDataCache
{
	JavaVM* mJVM;
	void* pad;
	jobject mGame;
	jobject mGLView;
	jobject mHttp;
	jobject mFacebook;
	jobject mPackageManager;
	jmethodID mGetElapsedRealtime;
	jmethodID mStartPNS;
	jmethodID mOpenSystemSetting;
	jmethodID mNotifyDecompressStage;
	jmethodID mIsAutosmoking;
	jmethodID mGetUUIDString;
	jmethodID mGetPackageName;
	jmethodID mPauseInJava;
	void* pad1;
	jmethodID mKeyExists;
	jmethodID mReadString;
	jmethodID mReadStringEx;
	jmethodID mReadInteger;
	jmethodID mReadBoolean;
	jmethodID mWriteString;
	jmethodID mWriteInteger;
	jmethodID mWriteBoolean;
	jmethodID mEraseKey;
	jmethodID mGetCurrentUIOrientation;
	jmethodID mIsSupportedUIOrientation;
	jmethodID mIsKeyboardShowing;
	jmethodID mShowKeyboard;
	jmethodID mHideKeyboard;
	jmethodID mGetCachesDir;
	jmethodID mExitToHome;
	jmethodID mExitApp;
	jmethodID mCopyToClipBoard;
	jmethodID mVibrate;
	jmethodID mVibrateWithPattern;
	jmethodID mCancelVibrate;
	jmethodID mProcessTouchEvents;
	jmethodID mProcessGesturePinchEvents;
	jmethodID mProcessKeyEvents;
	jmethodID mProcessEvents;
	jmethodID mDidRecieveFocus;
	jmethodID mDip2Pixels;
	jmethodID mShowAlertDialog;
	jmethodID mStartShowProgressbar;
	jmethodID mFinishShowProgressBar;
	jmethodID mShowExitGame;
	jmethodID mGetResourceFolder;
	jmethodID mGetUserDataFolder;
	jmethodID mGetCacheDataFolder;
	jmethodID mGetAppSupportDataFolder;
	jmethodID mGetAssetFileSize;
	jmethodID mGetAssetFileInfo;
	jmethodID mInstallApk;
	jmethodID mGetFileSystemBlockCount;
	jmethodID mGetFileSystemBlocksFree;
	jmethodID mGetFileSystemBlockSize;
	jmethodID mGetExternalStorageDirectory;
	jmethodID mGetExternalFilesDirectory;
	jmethodID mGetGLViewSysFBO;
	jmethodID mIsOpenGLES20;
	jmethodID mGetScreenSizeInPixels;
	jmethodID mGetScreenSizeInPoints;
	jmethodID mGetGLViewScaleFactor;
	jmethodID mSetGLViewScaleFactor;
	jmethodID mCanSetGLViewScaleFactor;
	jmethodID mSysGetProductVersion;
	jmethodID mSysGetProductVersionString;
	jmethodID mSysGetUserCurrencySymbol;
	jmethodID mSysGetPackageName;
	jmethodID mPrimaryMACAddress;
	jmethodID mOSVersion;
	jmethodID mHardwareModel;
	jmethodID mDeviceID;
	jmethodID mUniqueCharacterID;
	jmethodID mAvailMemory;
	jmethodID mUsedMemory;
	jmethodID mNetworkType;
	jmethodID mMobileCardType;
	jmethodID mSimProvince;
	jmethodID mDeviceIMSI;
	jmethodID mDeviceIMEI;
	jmethodID mDeviceMODEL;
	jmethodID mDeviceBRAND;
	jmethodID mHasNotchInScreen;
	jmethodID mNotchHeight;
	jmethodID mSwitchOpen;
	jmethodID mSysOpenURL;

	JVMDataCache(JavaVM* jvm);
	__attribute__((always_inline, visibility("hidden"))) ~JVMDataCache(); // the game build (LTO) inlines it
};

static JVMDataCache* gJVMDataCache;

JVMDataCache::JVMDataCache(JavaVM* jvm)
{
	mJVM = jvm;
	pad = (void*)-1;
	mGame = NULL;
	mGLView = NULL;
	mHttp = NULL;
	mFacebook = NULL;
	mPackageManager = NULL;
	mGetElapsedRealtime = NULL;
	mStartPNS = NULL;
	mOpenSystemSetting = NULL;
	mNotifyDecompressStage = NULL;
	mGetUUIDString = NULL;
	mGetPackageName = NULL;
	mPauseInJava = NULL;
	pad1 = NULL;
	mKeyExists = NULL;
	mReadString = NULL;
	mReadStringEx = NULL;
	mReadInteger = NULL;
	mReadBoolean = NULL;
	mWriteString = NULL;
	mWriteInteger = NULL;
	mWriteBoolean = NULL;
	mEraseKey = NULL;
	mGetCurrentUIOrientation = NULL;
	mIsSupportedUIOrientation = NULL;
	mIsKeyboardShowing = NULL;
	mShowKeyboard = NULL;
	mHideKeyboard = NULL;
	mGetCachesDir = NULL;
	mExitToHome = NULL;
	mExitApp = NULL;
	mCopyToClipBoard = NULL;
	mVibrate = NULL;
	mVibrateWithPattern = NULL;
	mCancelVibrate = NULL;
	mProcessTouchEvents = NULL;
	mProcessGesturePinchEvents = NULL;
	mProcessKeyEvents = NULL;
	mProcessEvents = NULL;
	mDidRecieveFocus = NULL;
	mDip2Pixels = NULL;
	mShowAlertDialog = NULL;
	mStartShowProgressbar = NULL;
	mFinishShowProgressBar = NULL;
	mShowExitGame = NULL;
	mGetResourceFolder = NULL;
	mGetUserDataFolder = NULL;
	mGetCacheDataFolder = NULL;
	mGetAppSupportDataFolder = NULL;
	mGetAssetFileSize = NULL;
	mGetAssetFileInfo = NULL;
	mInstallApk = NULL;
	mGetFileSystemBlockCount = NULL;
	mGetFileSystemBlocksFree = NULL;
	mGetFileSystemBlockSize = NULL;
	mGetExternalStorageDirectory = NULL;
	mGetExternalFilesDirectory = NULL;
	mGetGLViewSysFBO = NULL;
	mIsOpenGLES20 = NULL;
	mGetScreenSizeInPixels = NULL;
	mGetScreenSizeInPoints = NULL;
	mGetGLViewScaleFactor = NULL;
	mSetGLViewScaleFactor = NULL;
	mCanSetGLViewScaleFactor = NULL;
	mSysGetProductVersion = NULL;
	mSysGetProductVersionString = NULL;
	mSysGetUserCurrencySymbol = NULL;
	mSysGetPackageName = NULL;
	mPrimaryMACAddress = NULL;
	mOSVersion = NULL;
	mHardwareModel = NULL;
	mDeviceID = NULL;
	mUniqueCharacterID = NULL;
	mAvailMemory = NULL;
	mUsedMemory = NULL;
	mNetworkType = NULL;
	mMobileCardType = NULL;
	mSimProvince = NULL;
	mDeviceIMSI = NULL;
	mDeviceIMEI = NULL;
	mDeviceMODEL = NULL;
	mDeviceBRAND = NULL;
	mHasNotchInScreen = NULL;
	mNotchHeight = NULL;
	mSwitchOpen = NULL;
	mSysOpenURL = NULL;
}

JVMDataCache::~JVMDataCache()
{
}

extern "C" jint JNI_OnLoad(JavaVM* vm, void* reserved)
{
	gJVMDataCache = new JVMDataCache(vm);
	JNIEnv* env = NULL;
	if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK)
		return -1;
	jclass clazz = env->FindClass("com/popcap/SexyAppFramework/AndroidGameApp");
	if (clazz != NULL)
	{
		JNINativeMethod methods[] = {
			{ "Native_GameAppInitialize", "(Lcom/popcap/SexyAppFramework/AndroidSurfaceView;Lcom/popcap/SexyAppFramework/AndroidHttpProxy;Landroid/content/pm/PackageManager;)Z", (void*)Android::Native::Native_GameAppInitialize },
			{ "Native_GameAppTeardown", "()V", (void*)Android::Native::Native_GameAppTeardown },
		};
		__android_log_print(ANDROID_LOG_INFO, "debug", "RegisterNatives says %d\n", env->RegisterNatives(clazz, methods, LENGTH(methods)));
	}
	InitCrashReport();
	g_JavaVM = vm;
	return JNI_VERSION_1_6;
}

extern "C" void JNI_OnUnload(JavaVM* vm, void* reserved)
{
	JNIEnv* env = NULL;
	if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) == JNI_OK)
	{
		jclass clazz = env->FindClass("com/popcap/SexyAppFramework/AndroidGameApp");
		env->UnregisterNatives(clazz);
		delete gJVMDataCache;
		gJVMDataCache = NULL;
	}
}

/////////////// Entry point ///////////////

int main(int argc, char** argv)
{
	TodStringListSetColors(gLawnStringFormats, gLawnStringFormatCount);
	gAppCloseRequest = LawnGetCloseRequest;
	gLawnApp = new LawnApp();
	if (!Sexy::FileExists("properties/resources.xml") && Sexy::FileExists("../properties/resources.xml"))
		gLawnApp->mChangeDirTo = "..";
	else
		gLawnApp->mChangeDirTo = ".";
	Sexy::SexyAppRun(gLawnApp);
	return 0;
}

/////////////// MSDK callbacks ///////////////

extern "C" void Java_com_tencent_msdk_api_WGPlatformObserverForSO_OnLoginNotify(JNIEnv* env, jclass jc, jobject jLoginRet)
{
	LOGD("WGPlatformObserverForSO Java_com_tencent_msdk_api_WGPlatformObserverForSO_OnLoginNotify", "");
	LoginRet loginRet;
	jclass clazz = env->GetObjectClass(jLoginRet);
	jboolean isCopy;
	loginRet.flag = env->GetIntField(jLoginRet, env->GetFieldID(clazz, "flag", "I"));
	jstring desc = (jstring)env->GetObjectField(jLoginRet, env->GetFieldID(clazz, "desc", "Ljava/lang/String;"));
	const char* descChars = env->GetStringUTFChars(desc, &isCopy);
	loginRet.desc = descChars;
	env->ReleaseStringUTFChars(desc, descChars);
	int platform = env->GetIntField(jLoginRet, env->GetFieldID(clazz, "platform", "I"));
	LOGD("platform bug: %d;", platform);
	loginRet.platform = platform;
	jstring openId = (jstring)env->GetObjectField(jLoginRet, env->GetFieldID(clazz, "open_id", "Ljava/lang/String;"));
	const char* openIdChars = env->GetStringUTFChars(openId, &isCopy);
	loginRet.open_id = openIdChars;
	env->ReleaseStringUTFChars(openId, openIdChars);
	jobject tokenList = env->GetObjectField(jLoginRet, env->GetFieldID(clazz, "token", "Ljava/util/Vector;"));
	jclass listClass = env->GetObjectClass(tokenList);
	jmethodID sizeMethod = env->GetMethodID(listClass, "size", "()I");
	jmethodID getMethod = env->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
	int size = env->CallIntMethod(tokenList, sizeMethod);
	LOGD("Java_com_tencent_msdk_api_WGPlatformObserverForSO_OnLoginNotify: tokenListSize: %d", size);
	for (int i = 0; i < size; i++)
	{
		TokenRet tokenRet;
		jobject jToken = env->CallObjectMethod(tokenList, getMethod, i);
		jclass tokenClass = env->GetObjectClass(jToken);
		tokenRet.type = env->GetIntField(jToken, env->GetFieldID(tokenClass, "type", "I"));
		jstring value = (jstring)env->GetObjectField(jToken, env->GetFieldID(tokenClass, "value", "Ljava/lang/String;"));
		const char* valueChars = env->GetStringUTFChars(value, &isCopy);
		tokenRet.value = valueChars;
		env->ReleaseStringUTFChars(value, valueChars);
		tokenRet.expiration = env->GetIntField(jToken, env->GetFieldID(tokenClass, "expiration", "I"));
		loginRet.token.push_back(tokenRet);
	}
	jstring userId = (jstring)env->GetObjectField(jLoginRet, env->GetFieldID(clazz, "user_id", "Ljava/lang/String;"));
	const char* userIdChars = env->GetStringUTFChars(userId, &isCopy);
	loginRet.user_id = userIdChars;
	env->ReleaseStringUTFChars(userId, userIdChars);
	jstring pf = (jstring)env->GetObjectField(jLoginRet, env->GetFieldID(clazz, "pf", "Ljava/lang/String;"));
	const char* pfChars = env->GetStringUTFChars(pf, &isCopy);
	loginRet.pf = pfChars;
	env->ReleaseStringUTFChars(pf, pfChars);
	jstring pfKey = (jstring)env->GetObjectField(jLoginRet, env->GetFieldID(clazz, "pf_key", "Ljava/lang/String;"));
	const char* pfKeyChars = env->GetStringUTFChars(pfKey, &isCopy);
	loginRet.pf_key = pfKeyChars;
	env->ReleaseStringUTFChars(pfKey, pfKeyChars);
	if (WGPlatform::GetInstance()->GetObserver() != NULL)
		WGPlatform::GetInstance()->GetObserver()->OnLoginNotify(loginRet);
	else
		WGPlatform::GetInstance()->setLoginRet(loginRet);
}

extern "C" void Java_com_tencent_msdk_api_WGPlatformObserverForSO_OnWakeupNotify(JNIEnv* env, jclass jc, jobject jWakeupRet)
{
	jclass clazz = env->GetObjectClass(jWakeupRet);
	WakeupRet wakeupRet;
	wakeupRet.flag = env->GetIntField(jWakeupRet, env->GetFieldID(clazz, "flag", "I"));
	wakeupRet.platform = env->GetIntField(jWakeupRet, env->GetFieldID(clazz, "platform", "I"));
	jstring openId = (jstring)env->GetObjectField(jWakeupRet, env->GetFieldID(clazz, "open_id", "Ljava/lang/String;"));
	jboolean isCopy;
	const char* chars = env->GetStringUTFChars(openId, &isCopy);
	wakeupRet.open_id = chars;
	env->ReleaseStringUTFChars(openId, chars);
	if (WGPlatform::GetInstance()->GetObserver() != NULL)
		WGPlatform::GetInstance()->GetObserver()->OnWakeupNotify(wakeupRet);
	else
		WGPlatform::GetInstance()->setWakeup(wakeupRet);
}

extern "C" void Java_com_tencent_msdk_api_WGPlatformObserverForSO_OnShareNotify(JNIEnv* env, jclass jc, jobject jShareRet)
{
	jclass clazz = env->GetObjectClass(jShareRet);
	ShareRet shareRet;
	shareRet.platform = env->GetIntField(jShareRet, env->GetFieldID(clazz, "platform", "I"));
	shareRet.flag = env->GetIntField(jShareRet, env->GetFieldID(clazz, "flag", "I"));
	jstring desc = (jstring)env->GetObjectField(jShareRet, env->GetFieldID(clazz, "desc", "Ljava/lang/String;"));
	jboolean isCopy;
	const char* chars = env->GetStringUTFChars(desc, &isCopy);
	shareRet.desc = chars;
	env->ReleaseStringUTFChars(desc, chars);
	if (WGPlatform::GetInstance()->GetObserver() != NULL)
		WGPlatform::GetInstance()->GetObserver()->OnShareNotify(shareRet);
}

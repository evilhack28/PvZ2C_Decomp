//
//  JavaInterface.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-23.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IMEDispatcher.h"
#include "drivers/app/android/JavaInterface.h"
#include "drivers/app/android/AndroidAppDriver.h"

#include <android/keycodes.h>
#include <android/log.h>

JavaVM* g_JavaVM;

static bool gSurfaceCreated;
static Sexy::AndroidAppDriver* volatile gAndroidAppDriver;

namespace Android
{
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

		void SetGameObject(JNIEnv* env, jobject obj) { mGame = env->NewGlobalRef(obj); }
		void SetGLViewObject(JNIEnv* env, jobject obj) { mGLView = env->NewGlobalRef(obj); }
		void SetHttpObject(JNIEnv* env, jobject obj) { mHttp = env->NewGlobalRef(obj); }
		void SetPackageManagerObject(JNIEnv* env, jobject obj) { mPackageManager = env->NewGlobalRef(obj); }
		void ClearObjects(JNIEnv* env)
		{
			mGame = NULL;
			mGLView = NULL;
			mHttp = NULL;
			mFacebook = NULL;
			mPackageManager = NULL;
		}
	};
	JVMDataCache* sGlobals __attribute__((visibility("hidden")));

	namespace Util
	{
		static JNIEnv* GetEnv(JavaVM* jvm)
		{
			JNIEnv* env;
			if (jvm)
				jvm->GetEnv((void**)&env, JNI_VERSION_1_6);
			return env;
		}

		static jobject GetGlobalRef(jobject* ref, JNIEnv* env)
		{
			if (env->IsSameObject(*ref, NULL))
				return NULL;
			return *ref;
		}
	}
}

/////////////// Android::Util ///////////////

JNIEnv* Android::Util::GetJNIEnv()
{
	if (sGlobals)
		return GetEnv(sGlobals->mJVM);
	return NULL;
}

JavaVM* Android::Util::GetJVM()
{
	return ::g_JavaVM;
}

jobject Android::Util::GetGameObject(JNIEnv* pEnv)
{
	return GetGlobalRef(&sGlobals->mGame, pEnv);
}

jobject Android::Util::GetGLViewObject(JNIEnv* pEnv)
{
	return GetGlobalRef(&sGlobals->mGLView, pEnv);
}

jobject Android::Util::GetHttpObject(JNIEnv* pEnv)
{
	return GetGlobalRef(&sGlobals->mHttp, pEnv);
}

jobject Android::Util::GetFacebookObject(JNIEnv* pEnv)
{
	return GetGlobalRef(&sGlobals->mFacebook, pEnv);
}

jobject Android::Util::GetPackageManagerObject(JNIEnv* pEnv)
{
	return GetGlobalRef(&sGlobals->mPackageManager, pEnv);
}

bool Android::Util::Util_MonitorEnter(jobject o)
{
	JNIEnv* env = GetJNIEnv();
	return env && env->MonitorEnter(o) == 0;
}

bool Android::Util::Util_MonitorExit(jobject o)
{
	JNIEnv* env = GetJNIEnv();
	return env && env->MonitorExit(o) == 0;
}

long Android::Util::GetElapsedRealtime()
{
	JNIEnv* env = GetJNIEnv();
	if (env)
		return env->CallLongMethod(GetGameObject(env), sGlobals->mGetElapsedRealtime);
}

bool Android::Util::IsAutosmoking()
{
	JNIEnv* env = GetJNIEnv();
	return env && env->CallBooleanMethod(GetGameObject(env), sGlobals->mIsAutosmoking) != 0;
}

void Android::Util::UI_DeserializeBackButtonEvent(uint8_t*& cursor)
{
	cursor += 0x10;
}

void Android::Util::UI_DeserializeLongPressEvent(uint8_t*& cursor, Sexy::Point& pt)
{
	const int* p = (const int*)cursor;
	pt.mX = p[1];
	pt.mY = p[2];
	cursor += 0x10;
}

void Android::Util::UI_DeserializeFlickEvent(uint8_t*& cursor, Sexy::Point& pt, double& vx, double& vy)
{
	const uint8_t* p = cursor;
	pt.mX = *(const int*)(p + 4);
	pt.mY = *(const int*)(p + 8);
	vx = *(const double*)(p + 0xc);
	vy = *(const double*)(p + 0x14);
	cursor += 0x20;
}

void Android::Util::UI_DeserializePinchEvent(uint8_t*& cursor, Sexy::Point& pt, float& a, float& b)
{
	const uint8_t* p = cursor;
	pt.mX = *(const int*)(p + 4);
	pt.mY = *(const int*)(p + 8);
	a = *(const float*)(p + 0xc);
	b = *(const float*)(p + 0x10);
	cursor += 0x20;
}

bool Android::Util::UI_DeserializeTouchEvent(uint8_t*& cursor, Sexy::Touch& touch)
{
	touch.event = NULL;
	uint8_t* p = cursor;
	uint8_t* next = p + 0x30;
	touch.ident = *(const int*)(p + 4);
	touch.location.mX = *(const int*)(p + 8);
	touch.location.mY = *(const int*)(p + 0xc);
	touch.previousLocation.mX = *(const int*)(p + 0x10);
	touch.previousLocation.mY = *(const int*)(p + 0x14);
	touch.tapCount = *(const int*)(p + 0x18);
	touch.timestamp = *(const double*)(p + 0x1c);
	touch.phase = (Sexy::TouchPhase)*(const int*)(p + 0x24);
	cursor = next;
	return true;
}

bool Android::Util::UI_DeserializeKeyEvent(uint8_t*& cursor, AndroidKeyEvent& key)
{
	const uint8_t* p = cursor;
	key.mA = *(const int*)(p + 4);
	key.mB = *(const int*)(p + 8);
	key.mC = *(const int*)(p + 0xc);
	key.mE = *(const long long*)(p + 0x14);
	key.mF = *(const int*)(p + 0x18);
	cursor += 0x20;
	return true;
}

void Android::Util::StartPNS(int version)
{
	JNIEnv* env = GetJNIEnv();
	if (env)
		env->CallVoidMethod(GetGameObject(env), sGlobals->mStartPNS, version);
}

void Android::Util::OpenSystemSetting()
{
	JNIEnv* env = GetJNIEnv();
	if (env)
		env->CallVoidMethod(GetGameObject(env), sGlobals->mOpenSystemSetting);
}

void Android::Util::NotifyDecompressStage()
{
	JNIEnv* env = GetJNIEnv();
	if (env)
		env->CallVoidMethod(GetGameObject(env), sGlobals->mNotifyDecompressStage);
}

bool Android::Util::StringFromJString(JNIEnv* InEnv, std::string& outStr, jstring jsStr)
{
	bool ok = false;
	if (jsStr != NULL)
	{
		const char* chars = InEnv->GetStringUTFChars(jsStr, NULL);
		if (chars)
		{
			outStr.assign(chars);
			ok = true;
		}
		InEnv->ReleaseStringUTFChars(jsStr, chars);
	}
	return ok;
}

bool Android::Util::WStringFromJString(JNIEnv* InEnv, std::wstring& outStr, jstring jsStr)
{
	bool ok = false;
	if (jsStr != NULL)
	{
		jsize len = InEnv->GetStringLength(jsStr);
		const jchar* chars = InEnv->GetStringCritical(jsStr, NULL);
		if (chars)
		{
			outStr = std::wstring((const wchar_t*)chars, len);
			ok = true;
		}
		InEnv->ReleaseStringCritical(jsStr, chars);
	}
	return ok;
}

std::string Android::Util::GetUUIDString()
{
	std::string result("");
	JNIEnv* env = GetJNIEnv();
	if (env)
	{
		jstring js = (jstring)env->CallObjectMethod(GetGameObject(env), sGlobals->mGetUUIDString);
		if (js)
		{
			if (!StringFromJString(env, result, js))
				result = "";
			env->DeleteLocalRef(js);
		}
	}
	return result;
}

std::string Android::Util::GetPackageName()
{
	std::string result("");
	JNIEnv* env = GetJNIEnv();
	if (env)
	{
		jstring js = (jstring)env->CallObjectMethod(GetGameObject(env), sGlobals->mGetPackageName);
		if (js)
		{
			if (!StringFromJString(env, result, js))
				result = "";
			env->DeleteLocalRef(js);
		}
	}
	return result;
}

bool Android::Util::Register(JNIEnv* env, jclass cls)
{
	bool result = true;
	result = result && (sGlobals->mGetUUIDString = env->GetMethodID(cls, "Util_GetUUIDString", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetPackageName = env->GetMethodID(cls, "Util_GetPackageName", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetElapsedRealtime = env->GetMethodID(cls, "Util_GetElapsedRealtime", "()J")) != NULL;
	result = result && (sGlobals->mStartPNS = env->GetMethodID(cls, "Util_StartPNS", "(I)V")) != NULL;
	result = result && (sGlobals->mOpenSystemSetting = env->GetMethodID(cls, "Util_OpenSystemSetting", "()V")) != NULL;
	result = result && (sGlobals->mNotifyDecompressStage = env->GetMethodID(cls, "Util_NotifyDecompressStage", "()V")) != NULL;
	result = result && (sGlobals->mIsAutosmoking = env->GetMethodID(cls, "Util_IsAutosmoking", "()Z")) != NULL;
	return result;
}

/////////////// Android::Game ///////////////

int main(int argc, char** argv);

namespace Android
{
	namespace Game
	{
		void Native_applicationWillFinishLaunching(JNIEnv* env, jobject thisObj, jstring InStartUrl)
		{
			std::string startUrl;
			const char* url = Util::StringFromJString(env, startUrl, InStartUrl) ? startUrl.c_str() : NULL;
			char* argv[] = { (char*)"Game", (char*)url, NULL };
			int argc = 1;
			if (url)
				argc = 2;
			main(argc, argv);
		}

		void Native_applicationDidFinishLaunching(JNIEnv* env, jobject thisObj)
		{
		}

		void Native_applicationWillBecomeForeground(JNIEnv* env, jobject thisObj)
		{
			Sexy::AndroidAppDriver::StaticNotifyApplicationWillBecomeForeground();
			Sexy::gSexyAppBase->mLostFocusOnly = false;
		}

		void Native_applicationDidBecomeActive(JNIEnv* env, jobject thisObj)
		{
			Sexy::AndroidAppDriver::StaticNotifyApplicationDidBecomeActive();
		}

		void Native_applicationWillResignActive(JNIEnv* env, jobject thisObj)
		{
			Sexy::AndroidAppDriver::StaticNotifyApplicationWillResignActive();
			gAndroidAppDriver->DeactivateAudioSession();
		}

		void Native_applicationDidEnterBackground(JNIEnv* env, jobject thisObj)
		{
			Sexy::AndroidAppDriver::StaticNotifyApplicationDidEnterBackground();
		}

		void Native_applicationWillTerminate(JNIEnv* env, jobject thisObj)
		{
			gAndroidAppDriver->mApp->Shutdown();
		}

		void Native_applicationGainFocus(JNIEnv* env, jobject thisObj)
		{
			Sexy::AndroidAppDriver::StaticNotifyApplicationGainFocus();
			Sexy::gSexyAppBase->mLostFocusOnly = false;
		}

		void Native_applicationLoseFocus(JNIEnv* env, jobject thisObj)
		{
			Sexy::AndroidAppDriver::StaticNotifyApplicationLoseFocus();
			Sexy::gSexyAppBase->mLostFocusOnly = true;
		}

		void Native_onOrientationChanged(JNIEnv* env, jobject thisObj, jint InOldOrientation, jint InNewOrientation, jint InNewWidth, jint InNewHeight)
		{
			Sexy::AndroidAppDriver::StaticNotifyOrientationChanged((Sexy::UI_ORIENTATION)InOldOrientation, (Sexy::UI_ORIENTATION)InNewOrientation, InNewWidth, InNewHeight);
		}

		void Native_setStartUrl(JNIEnv* env, jobject thisObj, jstring InStartUrl)
		{
			std::string startUrl;
			Util::StringFromJString(env, startUrl, InStartUrl);
			Sexy::AndroidAppDriver::StaticApplicationOpenURL(startUrl);
		}

		jstring Native_getEditText(JNIEnv* env, jobject thisObj)
		{
			return env->NewStringUTF(Sexy::IMEDispatcher::GetInstancePtr()->GetText().c_str());
		}

		void Native_setEditText(JNIEnv* env, jobject thisObj, jstring InText)
		{
			std::string text;
			Util::StringFromJString(env, text, InText);
			Sexy::IMEDispatcher::GetInstancePtr()->SetText(text);
		}

		bool RegisterCallbacks(JNIEnv* InEnv, jclass InGameClass)
		{
			JNINativeMethod methods[] =
			{
				{ (char*)"Native_applicationWillFinishLaunching", (char*)"(Ljava/lang/String;)V", (void*)Native_applicationWillFinishLaunching },
				{ (char*)"Native_applicationDidFinishLaunching", (char*)"()V", (void*)Native_applicationDidFinishLaunching },
				{ (char*)"Native_applicationWillBecomeForeground", (char*)"()V", (void*)Native_applicationWillBecomeForeground },
				{ (char*)"Native_applicationDidBecomeActive", (char*)"()V", (void*)Native_applicationDidBecomeActive },
				{ (char*)"Native_applicationWillResignActive", (char*)"()V", (void*)Native_applicationWillResignActive },
				{ (char*)"Native_applicationDidEnterBackground", (char*)"()V", (void*)Native_applicationDidEnterBackground },
				{ (char*)"Native_applicationWillTerminate", (char*)"()V", (void*)Native_applicationWillTerminate },
				{ (char*)"Native_applicationGainFocus", (char*)"()V", (void*)Native_applicationGainFocus },
				{ (char*)"Native_applicationLoseFocus", (char*)"()V", (void*)Native_applicationLoseFocus },
				{ (char*)"Native_onOrientationChanged", (char*)"(IIII)V", (void*)Native_onOrientationChanged },
				{ (char*)"Native_setStartUrl", (char*)"(Ljava/lang/String;)V", (void*)Native_setStartUrl },
				{ (char*)"Native_getEditText", (char*)"()Ljava/lang/String;", (void*)Native_getEditText },
				{ (char*)"Native_setEditText", (char*)"(Ljava/lang/String;)V", (void*)Native_setEditText },
			};

			return InEnv->RegisterNatives(InGameClass, methods, LENGTH(methods)) == 0;
		}
	}
}

bool Android::Game::Register(JNIEnv* InEnv, jclass InGameClass)
{
	return true;
}

bool Android::Game::GameMonitorEnter()
{
	return Util::Util_MonitorEnter(Util::GetGameObject(Util::GetJNIEnv()));
}

bool Android::Game::GameMonitorExit()
{
	return Util::Util_MonitorExit(Util::GetGameObject(Util::GetJNIEnv()));
}

void Android::Game::SetAppDriverPointer(Sexy::AndroidAppDriver* InAppDriverPtr)
{
	gAndroidAppDriver = InAppDriverPtr;
}

/////////////// Android::DEBUG ///////////////

bool Android::DEBUG::Register(JNIEnv* InEnv, jclass InGameClass)
{
	JVMDataCache* aGlobals = sGlobals;
	aGlobals->mPauseInJava = InEnv->GetMethodID(InGameClass, "DEBUG_PauseInJava", "(Ljava/lang/String;I)V");
	return aGlobals->mPauseInJava != NULL;
}

void Android::DEBUG::PauseInJava(char const* InFileName, int InLineNo)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring fileName = env->NewStringUTF(InFileName);
		jobject gameObject = Android::Util::GetGameObject(env);
		env->CallVoidMethod(gameObject, sGlobals->mPauseInJava, fileName, InLineNo);
		env->DeleteLocalRef(fileName);
	}
}

/////////////// Android::Config ///////////////

bool Android::Config::Register(JNIEnv* InEnv, jclass InGameClass)
{
	bool result = true;
	result = result && (sGlobals->mKeyExists = InEnv->GetMethodID(InGameClass, "Config_ConfigKeyExists", "(Ljava/lang/String;)Z")) != NULL;
	result = result && (sGlobals->mEraseKey = InEnv->GetMethodID(InGameClass, "Config_ConfigEraseKey", "(Ljava/lang/String;)V")) != NULL;
	result = result && (sGlobals->mReadString = InEnv->GetMethodID(InGameClass, "Config_ConfigReadString", "(Ljava/lang/String;)Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mReadStringEx = InEnv->GetMethodID(InGameClass, "Config_ConfigReadStringEx", "(Ljava/lang/String;)Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mReadInteger = InEnv->GetMethodID(InGameClass, "Config_ConfigReadInteger", "(Ljava/lang/String;)I")) != NULL;
	result = result && (sGlobals->mReadBoolean = InEnv->GetMethodID(InGameClass, "Config_ConfigReadBoolean", "(Ljava/lang/String;)Z")) != NULL;
	result = result && (sGlobals->mWriteString = InEnv->GetMethodID(InGameClass, "Config_ConfigWriteString", "(Ljava/lang/String;Ljava/lang/String;)Z")) != NULL;
	result = result && (sGlobals->mWriteInteger = InEnv->GetMethodID(InGameClass, "Config_ConfigWriteInteger", "(Ljava/lang/String;I)Z")) != NULL;
	result = result && (sGlobals->mWriteBoolean = InEnv->GetMethodID(InGameClass, "Config_ConfigWriteBoolean", "(Ljava/lang/String;Z)Z")) != NULL;
	return result;
}

bool Android::Config::InitConfig()
{
	return true;
}

bool Android::Config::ConfigReadUTF8String(std::string const& theKeyName, std::string& theString)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		jstring str = (jstring)env->CallObjectMethod(gameObject, sGlobals->mReadString, key);
		bool ret = false;
		if (str)
		{
			if (!Android::Util::StringFromJString(env, theString, str))
				theString = "";
			ret = true;
			env->DeleteLocalRef(str);
		}
		env->DeleteLocalRef(key);
		return ret;
	}
	return false;
}

bool Android::Config::ConfigReadUTF8StringEx(std::string const& theKeyName, std::string& theString)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		jstring str = (jstring)env->CallObjectMethod(gameObject, sGlobals->mReadStringEx, key);
		bool ret = false;
		if (str)
		{
			if (!Android::Util::StringFromJString(env, theString, str))
				theString = "";
			ret = true;
			env->DeleteLocalRef(str);
		}
		env->DeleteLocalRef(key);
		return ret;
	}
	return false;
}

bool Android::Config::ConfigReadWideString(std::string const& theKeyName, std::wstring& theString)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (!env)
		return false;
	jstring key = env->NewStringUTF(theKeyName.c_str());
	jobject gameObject = Android::Util::GetGameObject(env);
	jstring str = (jstring)env->CallObjectMethod(gameObject, sGlobals->mReadString, key);
	bool ret = false;
	if (str)
	{
		ret = true;
		Android::Util::WStringFromJString(env, theString, str);
		env->DeleteLocalRef(str);
	}
	env->DeleteLocalRef(key);
	return ret;
}

bool Android::Config::ConfigReadInteger(std::string const& theKeyName, int32& theValue)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		bool ret = false;
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		if (env->CallBooleanMethod(gameObject, sGlobals->mKeyExists, key))
		{
			ret = true;
			gameObject = Android::Util::GetGameObject(env);
			theValue = env->CallIntMethod(gameObject, sGlobals->mReadInteger, key);
		}
		env->DeleteLocalRef(key);
		return ret;
	}
	return false;
}

bool Android::Config::ConfigReadBoolean(std::string const& theKeyName, bool& theValue)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		bool ret = false;
		if (env->CallBooleanMethod(gameObject, sGlobals->mKeyExists, key))
		{
			theValue = env->CallBooleanMethod(gameObject, sGlobals->mReadBoolean, key);
			ret = true;
		}
		env->DeleteLocalRef(key);
		return ret;
	}
	return false;
}

bool Android::Config::ConfigWriteUTF8String(std::string const& theKeyName, std::string const& theString)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jstring str = env->NewStringUTF(theString.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		bool ok = env->CallBooleanMethod(gameObject, sGlobals->mWriteString, key, str);
		env->DeleteLocalRef(str);
		env->DeleteLocalRef(key);
		return ok;
	}
	return false;
}

bool Android::Config::ConfigWriteWideString(std::string const& theKeyName, std::wstring const& theString)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jstring str = env->NewString((const jchar*)theString.c_str(), theString.size());
		jobject gameObject = Android::Util::GetGameObject(env);
		bool ok = env->CallBooleanMethod(gameObject, sGlobals->mWriteString, key, str);
		env->DeleteLocalRef(str);
		env->DeleteLocalRef(key);
		return ok;
	}
	return false;
}

bool Android::Config::ConfigWriteInteger(std::string const& theKeyName, int32 theValue)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (!env)
		return false;
	jstring key = env->NewStringUTF(theKeyName.c_str());
	jobject gameObject = Android::Util::GetGameObject(env);
	bool ok = env->CallBooleanMethod(gameObject, sGlobals->mWriteInteger, key, theValue) != 0;
	env->DeleteLocalRef(key);
	return ok;
}

bool Android::Config::ConfigWriteBoolean(std::string const& theKeyName, bool theValue)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (!env)
		return false;
	jstring key = env->NewStringUTF(theKeyName.c_str());
	jobject gameObject = Android::Util::GetGameObject(env);
	bool ok = env->CallBooleanMethod(gameObject, sGlobals->mWriteBoolean, key, theValue) != 0;
	env->DeleteLocalRef(key);
	return ok;
}

void Android::Config::ConfigEraseKey(std::string const& theKeyName)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewStringUTF(theKeyName.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		env->CallVoidMethod(gameObject, sGlobals->mEraseKey, key);
		env->DeleteLocalRef(key);
	}
}

void Android::Config::ConfigEraseKey(std::wstring const& theKeyName)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring key = env->NewString((const jchar*)theKeyName.c_str(), theKeyName.size());
		jobject gameObject = Android::Util::GetGameObject(env);
		env->CallVoidMethod(gameObject, sGlobals->mEraseKey, key);
		env->DeleteLocalRef(key);
	}
}

/////////////// Android::Info ///////////////

bool Android::Info::Register(JNIEnv* InEnv, jclass InGameClass)
{
	bool result = true;
	result = result && (sGlobals->mSysGetProductVersion = InEnv->GetMethodID(InGameClass, "Info_SysGetProductVersion", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mSysGetProductVersionString = InEnv->GetMethodID(InGameClass, "Info_SysGetProductVersionString", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mSysGetUserCurrencySymbol = InEnv->GetMethodID(InGameClass, "Info_SysGetUserCurrencySymbol", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mSysGetPackageName = InEnv->GetMethodID(InGameClass, "Info_SysGetPackageName", "()Ljava/lang/String;")) != NULL;
	return result;
}

std::string Android::Info::SysGetProductVersion()
{
	std::string result = "";
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mSysGetProductVersionString);
		if (str)
		{
			if (!Util::StringFromJString(env, result, str))
				result = "";
			env->DeleteLocalRef(str);
		}
	}
	return result;
}

int Android::Info::SysGetProductVersionCode()
{
	std::string result = "-1";
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return -1;
	jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mSysGetProductVersion);
	if (str)
	{
		if (!Util::StringFromJString(env, result, str))
			result = "-1";
		env->DeleteLocalRef(str);
	}
	return atoi(result.c_str());
}

std::string Android::Info::SysGetPackageName()
{
	std::string result = "";
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mSysGetPackageName);
		if (str)
		{
			if (!Util::StringFromJString(env, result, str))
				result = "";
			env->DeleteLocalRef(str);
		}
	}
	return result;
}

std::string Android::Info::SysGetUserCurrencySymbol()
{
	std::string result = "";
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mSysGetUserCurrencySymbol);
		if (str)
		{
			if (!Util::StringFromJString(env, result, str))
				result = "";
			env->DeleteLocalRef(str);
		}
	}
	return result;
}

std::string Android::Info::SysGetCPUInfo()
{
	return "";
}

/////////////// Android::Device ///////////////

static uint32 gStartupUIOrientation = -1;

bool Android::Device::Register(JNIEnv* InEnv, jclass InGameClass)
{
	bool result = true;
	result = result && (sGlobals->mGetCurrentUIOrientation = InEnv->GetMethodID(InGameClass, "Device_GetCurrentUIOrientation", "()I")) != NULL;
	result = result && (sGlobals->mIsSupportedUIOrientation = InEnv->GetMethodID(InGameClass, "Device_IsSupportedUIOrientation", "(I)Z")) != NULL;
	result = result && (sGlobals->mIsKeyboardShowing = InEnv->GetMethodID(InGameClass, "Device_IsKeyboardShowing", "(Z)Z")) != NULL;
	result = result && (sGlobals->mShowKeyboard = InEnv->GetMethodID(InGameClass, "Device_ShowKeyboard", "()Z")) != NULL;
	result = result && (sGlobals->mHideKeyboard = InEnv->GetMethodID(InGameClass, "Device_HideKeyboard", "()Z")) != NULL;
	result = result && (sGlobals->mGetCachesDir = InEnv->GetMethodID(InGameClass, "Device_GetCachesDir", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mExitToHome = InEnv->GetMethodID(InGameClass, "Device_ExitToHome", "()V")) != NULL;
	result = result && (sGlobals->mExitApp = InEnv->GetMethodID(InGameClass, "Device_ExitApp", "()V")) != NULL;
	result = result && (sGlobals->mCopyToClipBoard = InEnv->GetMethodID(InGameClass, "Device_CopyToClipBoard", "(Ljava/lang/String;)V")) != NULL;
	result = result && (sGlobals->mVibrate = InEnv->GetMethodID(InGameClass, "Device_Vibrate", "(J)V")) != NULL;
	result = result && (sGlobals->mVibrateWithPattern = InEnv->GetMethodID(InGameClass, "Device_VibrateWithPattern", "([JI)V")) != NULL;
	result = result && (sGlobals->mCancelVibrate = InEnv->GetMethodID(InGameClass, "Device_CancelVibrate", "()V")) != NULL;
	return result;
}

uint32 Android::Device::GetCurrentUIOrientation()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Util::GetGameObject(env), sGlobals->mGetCurrentUIOrientation);
	return 0;
}

uint32 Android::Device::GetStartupUIOrientation()
{
	if (gStartupUIOrientation == -1)
		gStartupUIOrientation = GetCurrentUIOrientation();
	return gStartupUIOrientation;
}

bool Android::Device::IsSupportedUIOrientation(uint32 InOrientation)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mIsSupportedUIOrientation, InOrientation) != 0;
	return false;
}

std::string Android::Device::GetCachesDir()
{
	std::string result;
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetCachesDir);
		if (str)
		{
			if (!Util::StringFromJString(env, result, str))
				result = "";
			env->DeleteLocalRef(str);
		}
		return result;
	}
	return "";
}

void Android::Device::ExitToHome()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mExitToHome);
}

void Android::Device::ExitApp()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mExitApp);
}

void Android::Device::CopyToClipBoard(const std::string& content)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = env->NewStringUTF(content.c_str());
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mCopyToClipBoard, str);
	}
}

bool Android::Device::IsKeyboardShowing(bool bIncludeHardKeyboard)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mIsKeyboardShowing, bIncludeHardKeyboard) != 0;
	return false;
}

void Android::Device::ShowKeyboard()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mShowKeyboard);
}

void Android::Device::HideKeyboard()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mHideKeyboard);
}

void Android::Device::Vibrate(long long milliseconds)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mVibrate, milliseconds);
}

void Android::Device::VibrateWithPattern(long long pattern[], int isRepeat)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jlongArray array = env->NewLongArray(8);
		env->SetLongArrayRegion(array, 0, 8, pattern);
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mVibrateWithPattern, array, isRepeat);
		env->DeleteLocalRef(array);
	}
}

void Android::Device::CancelVibrate()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mCancelVibrate);
}

void Android::Device::SetFPS(bool i_highFPS)
{
}

bool Android::Device::IsHighFPS()
{
	return false;
}

/////////////// Android::UI ///////////////

bool Android::UI::Register(JNIEnv* InEnv, jclass InGameClass)
{
	bool result = true;
	result = result && (sGlobals->mProcessTouchEvents = InEnv->GetMethodID(InGameClass, "UI_ProcessTouchEvents", "(Ljava/nio/ByteBuffer;)Z")) != NULL;
	result = result && (sGlobals->mProcessGesturePinchEvents = InEnv->GetMethodID(InGameClass, "UI_ProcessGesturePinchEvents", "(Ljava/nio/ByteBuffer;)Z")) != NULL;
	result = result && (sGlobals->mProcessKeyEvents = InEnv->GetMethodID(InGameClass, "UI_ProcessKeyEvents", "(Ljava/nio/ByteBuffer;)Z")) != NULL;
	result = result && (sGlobals->mDidRecieveFocus = InEnv->GetMethodID(InGameClass, "UI_DidRecieveFocus", "()V")) != NULL;
	result = result && (sGlobals->mDip2Pixels = InEnv->GetMethodID(InGameClass, "UI_Dip2Pixels", "(I)I")) != NULL;
	result = result && (sGlobals->mShowAlertDialog = InEnv->GetMethodID(InGameClass, "UI_ShowAlertDialog", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V")) != NULL;
	result = result && (sGlobals->mProcessEvents = InEnv->GetMethodID(InGameClass, "UI_ProcessEvents", "(Ljava/nio/ByteBuffer;)Z")) != NULL;
	result = result && (sGlobals->mStartShowProgressbar = InEnv->GetMethodID(InGameClass, "UI_StartShowProgressbar", "()V")) != NULL;
	result = result && (sGlobals->mFinishShowProgressBar = InEnv->GetMethodID(InGameClass, "UI_FinishShowProgressBar", "()V")) != NULL;
	result = result && (sGlobals->mShowExitGame = InEnv->GetMethodID(InGameClass, "UI_ShowExitGame", "()V")) != NULL;
	return result;
}

void HandleTouchEvent(Sexy::AndroidAppDriver* pDriver, unsigned char*& cursor)
{
	Sexy::Touch touch;
	Android::Util::UI_DeserializeTouchEvent(cursor, touch);
	Sexy::OutputDebugStrF("Touch Event - Phase:%d", touch.phase);
	switch (touch.phase)
	{
	case Sexy::TOUCH_BEGAN:
		pDriver->TouchBegan(touch);
		break;
	case Sexy::TOUCH_MOVED:
		pDriver->TouchMoved(touch);
		break;
	case Sexy::TOUCH_ENDED:
		pDriver->TouchEnded(touch);
		break;
	case Sexy::TOUCH_CANCELED:
		pDriver->TouchesCanceled();
		break;
	}
}

static Sexy::KeyCode CharToKeyCode(int theChar)
{
	switch (theChar)
	{
	case AKEYCODE_BACK:
		if (Android::Device::IsKeyboardShowing())
			Android::Device::HideKeyboard();
		return Sexy::KEYCODE_GOBACK;
	case AKEYCODE_ENTER:
		return Sexy::KEYCODE_RETURN;
	case AKEYCODE_DEL:
		return Sexy::KEYCODE_BACK;
	case AKEYCODE_MENU:
		return Sexy::KEYCODE_MENU;
	}
	return Sexy::KEYCODE_UNKNOWN;
}

void HandleKeyEvent(Sexy::AndroidAppDriver* pDriver, unsigned char*& cursor)
{
	AndroidKeyEvent key;
	Android::Util::UI_DeserializeKeyEvent(cursor, key);
	Sexy::OutputDebugStrF("Key Code:%d Unicode value:%d Event:%d repeat %d", key.mA, key.mC, key.mF);
	if (key.mC == 0)
	{
		Sexy::KeyCode aKeyCode = CharToKeyCode(key.mA);
		Sexy::OutputDebugStrF("CharToKeyCode translated %d to %d\n", key.mA, aKeyCode);
		pDriver->KeyDown(aKeyCode, key.mB);
	}
}

void HandleLongpressEvent(Sexy::AndroidAppDriver* pDriver, unsigned char*& cursor)
{
	Sexy::Point pt;
	Android::Util::UI_DeserializeLongPressEvent(cursor, pt);
	pDriver->OnGestureLongPress(pt);
}

void HandlePinchEvent(Sexy::AndroidAppDriver* pDriver, unsigned char*& cursor)
{
	Sexy::Point pt;
	float a, b;
	Android::Util::UI_DeserializePinchEvent(cursor, pt, a, b);
	pDriver->OnGesturePinch(pt, a, b);
}

void HandleFlickEvent(Sexy::AndroidAppDriver* pDriver, unsigned char*& cursor)
{
	Sexy::Point pt;
	double vx, vy;
	Android::Util::UI_DeserializeFlickEvent(cursor, pt, vx, vy);
	Sexy::GestureFlickDirection aDirection;
	if (abs((int)vx) > abs((int)vy))
		aDirection = vx > 0 ? Sexy::GESTURE_FLICK_DIRECTION_RIGHT : Sexy::GESTURE_FLICK_DIRECTION_LEFT;
	else
		aDirection = vy > 0 ? Sexy::GESTURE_FLICK_DIRECTION_DOWN : Sexy::GESTURE_FLICK_DIRECTION_UP;
	pDriver->OnGestureFlick(aDirection, pt);
}

void HandleBackButtonEvent(Sexy::AndroidAppDriver* pDriver, unsigned char*& cursor)
{
	Android::Util::UI_DeserializeBackButtonEvent(cursor);
	pDriver->OnBackButtonPressed();
}

static void (*const gEventHandlers[])(Sexy::AndroidAppDriver*, unsigned char*&) =
{
	HandleTouchEvent,
	HandleKeyEvent,
	HandleLongpressEvent,
	HandlePinchEvent,
	HandleFlickEvent,
	HandleBackButtonEvent,
};

void Android::UI::ProcessTouchEvents(Sexy::AndroidAppDriver* pDriver)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		unsigned char aBuffer[1024];
		jobject aByteBuffer = env->NewDirectByteBuffer(aBuffer, sizeof(aBuffer));
		bool hasMore;
		do
		{
			hasMore = env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mProcessTouchEvents, aByteBuffer);
			int aCount = *(int*)aBuffer;
			unsigned char* cursor = aBuffer + 0x10;
			for (int i = 0; i < aCount; i++)
			{
				Sexy::Touch touch;
				if (Util::UI_DeserializeTouchEvent(cursor, touch))
				{
					switch (touch.phase)
					{
					case Sexy::TOUCH_BEGAN:
						pDriver->TouchBegan(touch);
						break;
					case Sexy::TOUCH_MOVED:
						pDriver->TouchMoved(touch);
						break;
					case Sexy::TOUCH_STATIONARY:
						break;
					case Sexy::TOUCH_ENDED:
						pDriver->TouchEnded(touch);
						break;
					case Sexy::TOUCH_CANCELED:
						pDriver->TouchesCanceled();
						break;
					}
				}
			}
		} while (hasMore);
		env->DeleteLocalRef(aByteBuffer);
	}
}

void Android::UI::ProcessEvents(Sexy::AndroidAppDriver* pDriver)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		unsigned char aBuffer[1024];
		jobject aByteBuffer = env->NewDirectByteBuffer(aBuffer, sizeof(aBuffer));
		bool hasMore;
		do
		{
			hasMore = env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mProcessEvents, aByteBuffer);
			int aCount = *(int*)aBuffer;
			unsigned char* cursor = aBuffer + 0x10;
			for (int i = 0; i < aCount; i++)
				gEventHandlers[*(int*)cursor](pDriver, cursor);
		} while (hasMore);
		env->DeleteLocalRef(aByteBuffer);
	}
}

void Android::UI::DidRecieveFocus()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mDidRecieveFocus);
}

int Android::UI::Dip2Pixels(int dip)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Util::GetGameObject(env), sGlobals->mDip2Pixels, dip);
	return 0;
}

void Android::UI::ShowAlertDialog(const std::string i_title, const std::string i_msg, const std::string i_ok, bool bExitApp)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring title = env->NewStringUTF(i_title.c_str());
		jstring msg = env->NewStringUTF(i_msg.c_str());
		jstring ok = env->NewStringUTF(i_ok.c_str());
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mShowAlertDialog, title, msg, ok, bExitApp);
		env->DeleteLocalRef(title);
		env->DeleteLocalRef(msg);
		env->DeleteLocalRef(ok);
	}
}

void Android::UI::StartShowProgressBar()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		__android_log_print(ANDROID_LOG_INFO, "ZXCpro", "StartShowProgressBar()");
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mStartShowProgressbar);
	}
}

void Android::UI::FinishShowProgressBar()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		__android_log_print(ANDROID_LOG_INFO, "ZXCpro", "FinishShowProgressBar()");
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mFinishShowProgressBar);
	}
}

void Android::UI::ShowExitGame()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		__android_log_print(ANDROID_LOG_INFO, "ZXCpro", "ShowExitGame()");
		env->CallVoidMethod(Util::GetGameObject(env), sGlobals->mShowExitGame);
	}
}

/////////////// Android::Resources ///////////////

bool Android::Resources::Register(JNIEnv* InEnv, jclass InClass)
{
	bool result = true;
	result = result && (sGlobals->mGetResourceFolder = InEnv->GetMethodID(InClass, "Resources_GetResourceFolder", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetUserDataFolder = InEnv->GetMethodID(InClass, "Resources_GetUserDataFolder", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetCacheDataFolder = InEnv->GetMethodID(InClass, "Resources_GetCacheDataFolder", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetAppSupportDataFolder = InEnv->GetMethodID(InClass, "Resources_GetAppSupportDataFolder", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetAssetFileSize = InEnv->GetMethodID(InClass, "Resources_GetAssetFileSize", "(Ljava/lang/String;)J")) != NULL;
	result = result && (sGlobals->mGetAssetFileInfo = InEnv->GetMethodID(InClass, "Resources_GetAssetFileInfo", "(Ljava/lang/String;[J)Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mInstallApk = InEnv->GetMethodID(InClass, "Resources_InstallApk", "(Ljava/lang/String;)Z")) != NULL;
	result = result && (sGlobals->mGetFileSystemBlockCount = InEnv->GetMethodID(InClass, "Resources_GetFileSystemBlockCount", "(Ljava/lang/String;)J")) != NULL;
	result = result && (sGlobals->mGetFileSystemBlocksFree = InEnv->GetMethodID(InClass, "Resources_GetFileSystemBlocksFree", "(Ljava/lang/String;)J")) != NULL;
	result = result && (sGlobals->mGetFileSystemBlockSize = InEnv->GetMethodID(InClass, "Resources_GetFileSystemBlockSize", "(Ljava/lang/String;)J")) != NULL;
	result = result && (sGlobals->mGetExternalStorageDirectory = InEnv->GetMethodID(InClass, "Resources_GetExternalStorageDirectory", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mGetExternalFilesDirectory = InEnv->GetMethodID(InClass, "Resources_GetExternalFilesDirectory", "()Ljava/lang/String;")) != NULL;
	return result;
}

long Android::Resources::GetFileSystemBlockCount(const std::string& pathInFS)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring path = env->NewStringUTF(pathInFS.c_str());
		long aResult = env->CallLongMethod(Util::GetGameObject(env), sGlobals->mGetFileSystemBlockCount, path);
		env->DeleteLocalRef(path);
		return aResult;
	}
	return -1;
}

long Android::Resources::GetFileSystemBlocksFree(const std::string& pathInFS)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring path = env->NewStringUTF(pathInFS.c_str());
		long aResult = env->CallLongMethod(Util::GetGameObject(env), sGlobals->mGetFileSystemBlocksFree, path);
		env->DeleteLocalRef(path);
		return aResult;
	}
	return -1;
}

long Android::Resources::GetFileSystemBlockSize(const std::string& pathInFS)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring path = env->NewStringUTF(pathInFS.c_str());
		long aResult = env->CallLongMethod(Util::GetGameObject(env), sGlobals->mGetFileSystemBlockSize, path);
		env->DeleteLocalRef(path);
		return aResult;
	}
	return -1;
}

bool Android::Resources::InstallApk(const std::string& i_filePath)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring path = env->NewStringUTF(i_filePath.c_str());
		return env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mInstallApk, path);
	}
	return false;
}

std::string Android::Resources::GetUserDataFolder(Sexy::AndroidAppDriver*)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return "";
	jstring folder = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetUserDataFolder);
	std::string result;
	if (folder)
	{
		Util::StringFromJString(env, result, folder);
		env->DeleteLocalRef(folder);
	}
	return result;
}

std::string Android::Resources::GetResourceFolder(Sexy::AndroidAppDriver*)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return "";
	jstring folder = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetResourceFolder);
	std::string result;
	if (folder)
	{
		Util::StringFromJString(env, result, folder);
		env->DeleteLocalRef(folder);
	}
	return result;
}

std::string Android::Resources::GetCacheDataFolder(Sexy::AndroidAppDriver*)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return "";
	jstring folder = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetCacheDataFolder);
	std::string result;
	if (folder)
	{
		Util::StringFromJString(env, result, folder);
		env->DeleteLocalRef(folder);
	}
	return result;
}

std::string Android::Resources::GetAppSupportDataFolder(Sexy::AndroidAppDriver*)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return "";
	jstring folder = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetAppSupportDataFolder);
	std::string result;
	if (folder)
	{
		Util::StringFromJString(env, result, folder);
		env->DeleteLocalRef(folder);
	}
	return result;
}

std::string Android::Resources::GetExternalStorageDirectory(Sexy::AndroidAppDriver*)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return "";
	jstring folder = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetExternalStorageDirectory);
	std::string result;
	if (folder)
	{
		Util::StringFromJString(env, result, folder);
		env->DeleteLocalRef(folder);
	}
	return result;
}

std::string Android::Resources::GetExternalFilesDirectory(Sexy::AndroidAppDriver*)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return "";
	jstring folder = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetExternalFilesDirectory);
	std::string result;
	if (folder)
	{
		Util::StringFromJString(env, result, folder);
		env->DeleteLocalRef(folder);
	}
	return result;
}

bool Android::Resources::GetAssetFileInfo(const std::string& InFilename, std::string& outAssetPath, long& outOffset, long& outLength)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
		return false;
	jstring name = env->NewStringUTF(InFilename.c_str());
	jlongArray info = env->NewLongArray(2);
	jstring path = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mGetAssetFileInfo, name, info);
	if (path)
	{
		Util::StringFromJString(env, outAssetPath, path);
		env->DeleteLocalRef(path);
		jlong* values = (jlong*)env->GetPrimitiveArrayCritical(info, NULL);
		outOffset = values[0];
		outLength = values[1];
		env->ReleasePrimitiveArrayCritical(info, values, JNI_ABORT);
	}
	env->DeleteLocalRef(info);
	env->DeleteLocalRef(name);
	return true;
}

long Android::Resources::GetAssetFileSize(const std::string& InFilename)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (!env)
	{
		g_JavaVM->AttachCurrentThread(&env, NULL);
		if (!env)
			return -1;
	}
	jstring name = env->NewStringUTF(InFilename.c_str());
	long aSize = env->CallLongMethod(Util::GetGameObject(env), sGlobals->mGetAssetFileSize, name);
	env->DeleteLocalRef(name);
	return aSize;
}

/////////////// Android::Graphics ///////////////

bool Android::Graphics::RegisterCallbacks(JNIEnv* InEnv, jclass InGraphicsClass)
{
	JNINativeMethod methods[] =
	{
		{ (char*)"Native_onSurfaceCreated", (char*)"()V", (void*)Native_onSurfaceCreated },
		{ (char*)"Native_onSurfaceChanged", (char*)"(II)V", (void*)Native_onSurfaceChanged },
		{ (char*)"Native_onDrawFrame", (char*)"()V", (void*)Native_onDrawFrame },
	};

	return InEnv->RegisterNatives(InGraphicsClass, methods, 3) == 0;
}

bool Android::Graphics::Register(JNIEnv* InEnv, jclass InGraphicsClass)
{
	bool result = true;
	result = result && (sGlobals->mGetGLViewSysFBO = InEnv->GetMethodID(InGraphicsClass, "Graphics_GetGLViewSysFBO", "()I")) != NULL;
	result = result && (sGlobals->mIsOpenGLES20 = InEnv->GetMethodID(InGraphicsClass, "Graphics_IsOpenGLES20", "()Z")) != NULL;
	result = result && (sGlobals->mGetScreenSizeInPixels = InEnv->GetMethodID(InGraphicsClass, "Graphics_GetScreenSizeInPixels", "([I)V")) != NULL;
	result = result && (sGlobals->mGetScreenSizeInPoints = InEnv->GetMethodID(InGraphicsClass, "Graphics_GetScreenSizeInPoints", "([I)V")) != NULL;
	result = result && (sGlobals->mGetGLViewScaleFactor = InEnv->GetMethodID(InGraphicsClass, "Graphics_GetGLViewScaleFactor", "()F")) != NULL;
	result = result && (sGlobals->mSetGLViewScaleFactor = InEnv->GetMethodID(InGraphicsClass, "Graphics_SetGLViewScaleFactor", "(F)V")) != NULL;
	result = result && (sGlobals->mCanSetGLViewScaleFactor = InEnv->GetMethodID(InGraphicsClass, "Graphics_CanSetGLViewScaleFactor", "()Z")) != NULL;
	return result;
}

void Android::Graphics::Native_onSurfaceCreated(JNIEnv* env, jobject viewObj)
{
	Sexy::SexyAppBase* aApp = gAndroidAppDriver->mApp;
	aApp->SetMainThreadToCurrent();
	if (!gSurfaceCreated)
	{
		gAndroidAppDriver->InitPostAppLaunch();
		gSurfaceCreated = true;
		aApp->Init();
		aApp->Start();
	}
	gAndroidAppDriver->HandleAndroidSurfaceCreated();
}

void Android::Graphics::Native_onSurfaceChanged(JNIEnv* env, jobject viewObj, jint InWidth, jint InHeight)
{
	gAndroidAppDriver->HandleAndroidSurfaceChange(InWidth, InHeight);
}

void Android::Graphics::Native_onDrawFrame(JNIEnv* env, jobject viewObj)
{
	gAndroidAppDriver->DisplayLinkUpdateAppStep();
}

void Android::Graphics::GetScreenSizeInPixels(Sexy::AndroidAppDriver* pDriver, int* outWidth, int* outHeight)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jintArray anArray = env->NewIntArray(2);
		env->CallVoidMethod(Android::Util::GetGLViewObject(env), sGlobals->mGetScreenSizeInPixels, anArray);
		jint* aData = (jint*)env->GetPrimitiveArrayCritical(anArray, NULL);
		if (aData)
		{
			*outWidth = aData[0];
			*outHeight = aData[1];
		}
		else
		{
			*outWidth = -1;
			*outHeight = -1;
		}
		env->ReleasePrimitiveArrayCritical(anArray, aData, JNI_ABORT);
		env->DeleteLocalRef(anArray);
	}
}

void Android::Graphics::GetScreenSizeInPoints(int* pOutWidth, int* pOutHeight)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jintArray anArray = env->NewIntArray(2);
		env->CallVoidMethod(Android::Util::GetGLViewObject(env), sGlobals->mGetScreenSizeInPoints, anArray);
		jint* aData = (jint*)env->GetPrimitiveArrayCritical(anArray, NULL);
		if (aData)
		{
			*pOutWidth = aData[0];
			*pOutHeight = aData[1];
		}
		else
		{
			*pOutWidth = -1;
			*pOutHeight = -1;
		}
		env->ReleasePrimitiveArrayCritical(anArray, aData, JNI_ABORT);
		env->DeleteLocalRef(anArray);
	}
}

void Android::Graphics::GetGLViewSize(Sexy::AndroidAppDriver* pDriver, int* outWidth, int* outHeight)
{
	GetScreenSizeInPoints(outWidth, outHeight);
	float aScale = GetGLViewScaleFactor(pDriver);
	if (aScale != 1.0f)
	{
		*outWidth = (int)(aScale * *outWidth);
		*outHeight = (int)(aScale * *outHeight);
	}
}

void Android::Graphics::SetGLViewContext(Sexy::AndroidAppDriver* pDriver)
{
}

bool Android::Graphics::IsOpenGLES20(Sexy::AndroidAppDriver* theAppDriver)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
		return env->CallBooleanMethod(Android::Util::GetGLViewObject(env), sGlobals->mIsOpenGLES20) != 0;
	return false;
}

bool Android::Graphics::CanSetGLViewScaleFactor(Sexy::AndroidAppDriver* theAppDriver)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
		return env->CallBooleanMethod(Android::Util::GetGLViewObject(env), sGlobals->mCanSetGLViewScaleFactor) != 0;
	return false;
}

void Android::Graphics::SetGLViewScaleFactor(Sexy::AndroidAppDriver* theAppDriver, float theScale)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
		env->CallVoidMethod(Android::Util::GetGLViewObject(env), sGlobals->mSetGLViewScaleFactor, theScale);
}

float Android::Graphics::GetGLViewScaleFactor(Sexy::AndroidAppDriver* theAppDriver)
{
	if (!CanSetGLViewScaleFactor(theAppDriver))
		return 1.0f;
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
		return env->CallFloatMethod(Android::Util::GetGLViewObject(env), sGlobals->mGetGLViewScaleFactor);
	return 0.0f;
}

uint32 Android::Graphics::GetGLViewSysFBO(Sexy::AndroidAppDriver* theAppDriver)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Android::Util::GetGLViewObject(env), sGlobals->mGetGLViewSysFBO);
	return 0;
}

void Android::Graphics::SetLoadingContext(Sexy::AndroidAppDriver* theAppDriver)
{
}

/////////////// Android::Diag ///////////////

bool Android::Diag::Register(JNIEnv* InEnv, jclass InGameClass)
{
	bool result = true;
	result = result && (sGlobals->mPrimaryMACAddress = InEnv->GetMethodID(InGameClass, "Diag_GetPrimaryMACAddress", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mOSVersion = InEnv->GetMethodID(InGameClass, "Diag_GetOSVersion", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mHardwareModel = InEnv->GetMethodID(InGameClass, "Diag_GetHardwareModel", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mDeviceID = InEnv->GetMethodID(InGameClass, "Diag_GetDeviceID", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mUniqueCharacterID = InEnv->GetMethodID(InGameClass, "Diag_GetUniqueCharacterID", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mAvailMemory = InEnv->GetMethodID(InGameClass, "Diag_GetAvailMemory", "()J")) != NULL;
	result = result && (sGlobals->mUsedMemory = InEnv->GetMethodID(InGameClass, "Diag_GetUsedMemory", "()J")) != NULL;
	result = result && (sGlobals->mNetworkType = InEnv->GetMethodID(InGameClass, "Diag_GetNetworkType", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mMobileCardType = InEnv->GetMethodID(InGameClass, "Diag_GetMobileCardType", "()I")) != NULL;
	result = result && (sGlobals->mSimProvince = InEnv->GetMethodID(InGameClass, "Diag_GetSimProvince", "()I")) != NULL;
	result = result && (sGlobals->mDeviceIMSI = InEnv->GetMethodID(InGameClass, "Diag_GetDeviceIMSI", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mDeviceIMEI = InEnv->GetMethodID(InGameClass, "Diag_GetDeviceIMEI", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mDeviceMODEL = InEnv->GetMethodID(InGameClass, "Diag_GetDeviceMODEL", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mDeviceBRAND = InEnv->GetMethodID(InGameClass, "Diag_GetDeviceBRAND", "()Ljava/lang/String;")) != NULL;
	result = result && (sGlobals->mHasNotchInScreen = InEnv->GetMethodID(InGameClass, "Diag_HasNotchInScreen", "(I)Z")) != NULL;
	result = result && (sGlobals->mNotchHeight = InEnv->GetMethodID(InGameClass, "Diag_GetNotchHeight", "(I)I")) != NULL;
	result = result && (sGlobals->mSwitchOpen = InEnv->GetMethodID(InGameClass, "Diag_GetSwitchOpen", "()I")) != NULL;
	return result;
}

void Android::Diag::GetPrimaryMACAddress(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mPrimaryMACAddress);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetOSVersion(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mOSVersion);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetHardwareModel(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mHardwareModel);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetDeviceID(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mDeviceID);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetUniqueCharacterID(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mUniqueCharacterID);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetDeviceIMSI(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mDeviceIMSI);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetDeviceIMEI(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mDeviceIMEI);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetDeviceMODEL(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mDeviceMODEL);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

void Android::Diag::GetDeviceBRAND(std::string& outString)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mDeviceBRAND);
		if (str)
		{
			Util::StringFromJString(env, outString, str);
			env->DeleteLocalRef(str);
		}
	}
}

long Android::Diag::GetAvailMemory()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallLongMethod(Util::GetGameObject(env), sGlobals->mAvailMemory);
	return 0;
}

long Android::Diag::GetUsedMemory()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallLongMethod(Util::GetGameObject(env), sGlobals->mUsedMemory);
	return 0;
}

int Android::Diag::GetMobileCardType()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Util::GetGameObject(env), sGlobals->mMobileCardType);
	return 0;
}

int Android::Diag::GetSimProvince()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Util::GetGameObject(env), sGlobals->mSimProvince);
	return 0;
}

int Android::Diag::GetSwitchOpen()
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Util::GetGameObject(env), sGlobals->mSwitchOpen);
	return 0;
}

int Android::Diag::GetNotchHeight(int i_type)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
		return env->CallIntMethod(Util::GetGameObject(env), sGlobals->mNotchHeight, i_type);
	return 0;
}

bool Android::Diag::HasNotchInScreen(int i_type)
{
	JNIEnv* env = Util::GetJNIEnv();
	if (env && env->CallBooleanMethod(Util::GetGameObject(env), sGlobals->mHasNotchInScreen, i_type))
		return GetSwitchOpen() != 1;
	return false;
}

std::string Android::Diag::GetNetworkType()
{
	std::string result = "";
	JNIEnv* env = Util::GetJNIEnv();
	if (env)
	{
		jstring str = (jstring)env->CallObjectMethod(Util::GetGameObject(env), sGlobals->mNetworkType);
		if (str)
		{
			if (!Util::StringFromJString(env, result, str))
				result = "";
			env->DeleteLocalRef(str);
		}
	}
	return result;
}

void Android::Diag::GetLocal(std::string& outString)
{
	outString = "zh-cn";
}

bool Android::Diag::IsMobileCardType(MobileCardType i_type)
{
	return (GetMobileCardType() & i_type) != 0;
}

/////////////// Android::Web ///////////////

bool Android::Web::Register(JNIEnv* InEnv, jclass InGameClass)
{
	JVMDataCache* aGlobals = sGlobals;
	aGlobals->mSysOpenURL = InEnv->GetMethodID(InGameClass, "Web_SysOpenURL", "(Ljava/lang/String;)Z");
	return aGlobals->mSysOpenURL != NULL;
}

bool Android::Web::SysOpenURL(const std::string& theURL)
{
	JNIEnv* env = Android::Util::GetJNIEnv();
	if (env)
	{
		jstring url = env->NewStringUTF(theURL.c_str());
		jobject gameObject = Android::Util::GetGameObject(env);
		env->CallBooleanMethod(gameObject, sGlobals->mSysOpenURL, url);
		env->DeleteLocalRef(url);
		return true;
	}
	return false;
}

/////////////// Android::Http ///////////////

int Android::Http::Register(JNIEnv* InEnv, jclass InHttpClass)
{
	return 1;
}

/////////////// Android::Native ///////////////

namespace Android
{
	namespace Native
	{
		bool Native_GameAppInitialize(JNIEnv* env, jobject InGameObj, jobject InGLViewObj, jobject InHttpObj, jobject InPackageManagerObj)
		{
			sGlobals->SetGameObject(env, InGameObj);
			sGlobals->SetGLViewObject(env, InGLViewObj);
			sGlobals->SetHttpObject(env, InHttpObj);
			sGlobals->SetPackageManagerObject(env, InPackageManagerObj);
			jclass aGameClass = env->GetObjectClass(InGameObj);
			jclass aGLViewClass = env->GetObjectClass(InGLViewObj);
			jclass aHttpClass = env->GetObjectClass(InHttpObj);
			bool result = true;
			result = result && Game::RegisterCallbacks(env, aGameClass);
			result = result && Util::Register(env, aGameClass);
			result = result && DEBUG::Register(env, aGameClass);
			result = result && Config::Register(env, aGameClass);
			result = result && Info::Register(env, aGameClass);
			result = result && Device::Register(env, aGameClass);
			result = result && UI::Register(env, aGameClass);
			result = result && Resources::Register(env, aGameClass);
			result = result && Graphics::RegisterCallbacks(env, aGLViewClass);
			result = result && Graphics::Register(env, aGLViewClass);
			result = result && Diag::Register(env, aGameClass);
			result = result && Web::Register(env, aGameClass);
			result = result && Http::Register(env, aHttpClass);
			return result;
		}

		void Native_GameAppTeardown(JNIEnv* env, jobject thisObj)
		{
			if (sGlobals)
				sGlobals->ClearObjects(env);
		}
	}
}

/////////////// System info ///////////////

std::string Sexy::GetLocale()
{
	return "zh-Hans";
}

std::string Sexy::GetCountryCodeString()
{
	return "US";
}

std::string Sexy::SysGetOSVersionString()
{
	std::string aVersion;
	Android::Diag::GetOSVersion(aVersion);
	return aVersion;
}

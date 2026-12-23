//
//  JavaInterface.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-23.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/SexyAppBase.h"
#include "drivers/app/android/JavaInterface.h"
#include "drivers/app/android/AndroidAppDriver.h"

JavaVM* g_JavaVM;

static bool gSurfaceCreated;
static Sexy::AndroidAppDriver* volatile gAndroidAppDriver;

namespace Android
{
	struct Globals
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
		char pad2[0xb0];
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
		char pad3[0x20];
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
	};
	Globals* sGlobals __attribute__((visibility("hidden")));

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

/////////////// Android::DEBUG ///////////////

bool Android::DEBUG::Register(JNIEnv* InEnv, jclass InGameClass)
{
	Globals* aGlobals = sGlobals;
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
	Globals* aGlobals = sGlobals;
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

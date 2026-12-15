//
//  Web.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "drivers/app/android/JavaInterface.h"

namespace Android
{
	namespace Web
	{
		struct Globals { char pad[0x2b8]; jmethodID mSysOpenURL; };
		static Globals* sGlobals;
	}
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

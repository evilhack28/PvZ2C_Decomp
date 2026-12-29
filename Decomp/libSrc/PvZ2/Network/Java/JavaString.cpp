//
//  JavaString.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/drivers/app/android/JavaBound.h"

/////////////// Conversion ///////////////

std::string JavaString::ToString(JNIEnv* env, jstring jstr)
{
	std::string aResult;
	if (jstr)
	{
		const char* aChars = env->GetStringUTFChars(jstr, NULL);
		if (aChars)
		{
			aResult = aChars;
			env->ReleaseStringUTFChars(jstr, aChars);
		}
	}
	return aResult;
}

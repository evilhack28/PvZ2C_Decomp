#pragma once

#include "../ThirdParty/JniHelpers/JniHelpers.h"

class ActivityThread : public spotify::jni::JavaClass
{
public:
	ActivityThread();
	ActivityThread(JNIEnv* env);
	virtual ~ActivityThread() {}

	virtual const char* getCanonicalName() const;
	virtual void initialize(JNIEnv* env);
	virtual void mapFields();

	void cacheStaticMethod(JNIEnv* env, const char* method_name, const char* return_type, ...);
};

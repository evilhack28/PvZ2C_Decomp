#pragma once

#include <string>

#include "../ThirdParty/JniHelpers/JniHelpers.h"

class JniInteractive : public spotify::jni::JavaClass
{
public:
	JniInteractive();
	JniInteractive(JNIEnv* env);
	virtual ~JniInteractive();

	virtual const char* getCanonicalName() const;
	virtual void initialize(JNIEnv* env);
	virtual void mapFields();

	void cacheStaticMethod(JNIEnv* env, const char* method_name, const char* return_type, ...);
	void OnSendMessage(const std::string& i_message) const;
};

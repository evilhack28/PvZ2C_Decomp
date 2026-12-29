//
//  JniInteractive.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "JniInteractive.h"

#include "YTS.h"

using namespace spotify::jni;

/////////////// Lifecycle ///////////////

JniInteractive::JniInteractive() : JavaClass()
{
	YTS::XYLOGI("JniInteractive::JniInteractive()");
}

JniInteractive::JniInteractive(JNIEnv* env) : JavaClass(env)
{
	YTS::XYLOGI("JniInteractive::JniInteractive(JNIEnv* env)");
	initialize(env);
}

JniInteractive::~JniInteractive()
{
	YTS::XYLOGI("JniInteractive::~JniInteractive()");
}

void JniInteractive::initialize(JNIEnv* env)
{
	YTS::XYLOGI("JniInteractive::initialize(JNIEnv* env)---0");
	setClass(env);
	YTS::XYLOGI("JniInteractive::initialize(JNIEnv* env)---1");
	YTS::XYLOGI("JniInteractive::initialize(JNIEnv* env)---2");
	cacheStaticMethod(env, "onSceneChange", kTypeVoid, kTypeString, NULL);
	YTS::XYLOGI("JniInteractive::initialize(JNIEnv* env)---3");
}

void JniInteractive::mapFields()
{
}

/////////////// Accessors ///////////////

const char* JniInteractive::getCanonicalName() const
{
	return "com/stvgame/ysdk/business/SdkHelper";
}

/////////////// Methods ///////////////

void JniInteractive::cacheStaticMethod(JNIEnv* env, const char* method_name, const char* return_type, ...)
{
	YTS::XYLOGI("Caching method '%s' in class '%s'", method_name, getSimpleName());
	if (!isInitialized())
	{
		JavaExceptionUtils::throwExceptionOfType(env, kTypeIllegalStateException, "Attempt to call cacheMethod without having set class info");
		return;
	}

	va_list arguments;
	va_start(arguments, return_type);
	std::string signature;
	JavaClassUtils::makeSignatureWithList(signature, return_type, arguments);
	va_end(arguments);

	jmethodID method = env->GetStaticMethodID(_clazz_global.get(), method_name, signature.c_str());
	JavaExceptionUtils::checkException(env);
	if (method != NULL)
		_methods_global[method_name] = method;
	else
		JavaExceptionUtils::throwExceptionOfType(env, kTypeJavaClass(NoSuchMethodError), "Method '%s' (signature: %s) not found on class '%s'", method_name, signature.c_str(), getCanonicalName());
}

void JniInteractive::OnSendMessage(const std::string& i_message) const
{
	JNIEnv* env = JavaThreadUtils::getEnvForCurrentThread();
	if (!env)
		env = JavaThreadUtils::attachCurrentThreadToJVM(nullptr);

	jstring message = env->NewStringUTF(i_message.c_str());
	env->CallStaticVoidMethod(_clazz, getMethod("onSceneChange"), message);
	env->DeleteLocalRef(message);
}

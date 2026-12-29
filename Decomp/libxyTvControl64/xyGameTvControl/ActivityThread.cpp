//
//  ActivityThread.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "ActivityThread.h"

using namespace spotify::jni;

/////////////// Lifecycle ///////////////

ActivityThread::ActivityThread() : JavaClass()
{
}

ActivityThread::ActivityThread(JNIEnv* env) : JavaClass(env)
{
	initialize(env);
}

void ActivityThread::initialize(JNIEnv* env)
{
	setClass(env);
	cacheStaticMethod(env, "currentApplication", "Landroid/app/Application", NULL);
}

void ActivityThread::mapFields()
{
}

/////////////// Accessors ///////////////

const char* ActivityThread::getCanonicalName() const
{
	return "android/app/ActivityThread";
}

/////////////// Methods ///////////////

void ActivityThread::cacheStaticMethod(JNIEnv* env, const char* method_name, const char* return_type, ...)
{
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

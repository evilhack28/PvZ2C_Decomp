//
//  JniInteractive.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "JniInteractive.h"

#include <functional>

#include "../ThirdParty/cJSON/cJSON.h"

#include "ControlWidget.h"
#include "YTS.h"

using namespace spotify::jni;

ClassRegistry gClasses;
ControlWidget* gCtrlWg = nullptr;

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
	cacheStaticMethod(env, "onSceneChange", kTypeVoid, kTypeString, nullptr);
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

/////////////// Entry points ///////////////

extern "C" JNIEXPORT void JNICALL Java_com_stvgame_ysdk_business_SdkHelper_nativeAndroidMessage(JNIEnv* env, jclass clazz, jstring jmsg)
{
	if (jmsg == nullptr)
	{
		YTS::XYLOGI("Java_com_stvgame_ysdk_business_SdkHelper_nativeAndroidMessage---jmsg == nullptr");
		return;
	}

	const char* cjsonMsg = env->GetStringUTFChars(jmsg, nullptr);
	if (cjsonMsg == nullptr)
	{
		env->ReleaseStringUTFChars(jmsg, cjsonMsg);
		YTS::XYLOGI("Java_com_stvgame_ysdk_business_SdkHelper_nativeAndroidMessage---cjsonMsg == nullptr");
		return;
	}

	YTS::XYLOGI("Java_com_stvgame_ysdk_business_SdkHelper_nativeAndroidMessage---msg:%s", cjsonMsg);
	std::string msg(cjsonMsg);
	env->ReleaseStringUTFChars(jmsg, cjsonMsg);

	cJSON* pJson = cJSON_Parse(msg.c_str());
	if (pJson == nullptr)
	{
		YTS::XYLOGI("Java_com_stvgame_ysdk_business_SdkHelper_nativeAndroidMessage---pJson == nullptr");
		cJSON_Delete(pJson);
		return;
	}

	cJSON* code = cJSON_GetObjectItem(pJson, "code");
	cJSON* action = cJSON_GetObjectItem(pJson, "action");
	if (code && action)
	{
		int keyCode = code->valueint;
		int keyAction = action->valueint;
		if (gCtrlWg && gCtrlWg->mDispatch)
			gCtrlWg->mDispatch->AddKeyEvent(keyCode, keyAction);
		cJSON_Delete(pJson);
		return;
	}

	if (gCtrlWg && gCtrlWg->mDispatch)
		gCtrlWg->mDispatch->AddMessage(msg);
	cJSON_Delete(pJson);
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved)
{
	JNIEnv* env = jniHelpersInitialize(vm);
	if (env == nullptr)
		return -1;

	YTS::XYLOGI("JNI_OnLoad---1");
	JniInteractive* interactive = new JniInteractive();
	interactive->initialize(env);
	gClasses.add(env, interactive);
	YTS::XYLOGI("JNI_OnLoad---2");
	interactive->merge(gClasses.get(interactive->getCanonicalName()));
	YTS::XYLOGI("JNI_OnLoad---3");
	gCtrlWg = new ControlWidget();
	gCtrlWg->Init();
	gCtrlWg->Set(std::bind(&JniInteractive::OnSendMessage, interactive, std::placeholders::_1));
	YTS::XYLOGI("JNI_OnLoad---4");
	return JNI_VERSION_1_4;
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(JavaVM* vm, void* reserved)
{
	YTS::XYLOGI("---------------JNI_OnUnload----------------------");
	if (gCtrlWg)
	{
		delete gCtrlWg;
		gCtrlWg = nullptr;
	}
}

//
//  QiHooPlatform.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "QiHooPlatform.h"
#include "GameEventMgr.h"
#include "Message.h"

/////////////// Lifecycle ///////////////

QiHooPlatform::QiHooPlatform()
{
}

QiHooPlatform::~QiHooPlatform()
{
}

void QiHooPlatform::Initialize()
{
}

/////////////// Login ///////////////

void QiHooPlatform::Login()
{
}

void QiHooPlatform::LoginHook(JNIEnv* env, jobject javaObject, jlong nativeObject)
{
	gMessageRouter->Post(&Message::LoginComplete);
}

/////////////// Java binding ///////////////

void QiHooPlatform::BindJavaMethods(JNIEnv* env, const JavaClass& javaClass)
{
}

void QiHooPlatform::BindNativeMethods(JNIEnv* env, const JavaClass& javaClass)
{
}

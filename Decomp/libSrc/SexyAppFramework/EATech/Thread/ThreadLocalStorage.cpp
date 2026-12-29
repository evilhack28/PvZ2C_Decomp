//
//  ThreadLocalStorage.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include <eathread/eathread_storage.h>

EA::Thread::ThreadLocalStorage::ThreadLocalStorage()
	: mTLSData()
{
	// To consider: Support the specification of a destructor instead of just passing NULL.
	mTLSData.mResult = pthread_key_create(&mTLSData.mKey, NULL);
	EAT_ASSERT(mTLSData.mResult == 0);
}


EA::Thread::ThreadLocalStorage::~ThreadLocalStorage()
{
	if(mTLSData.mResult == 0)
		pthread_key_delete(mTLSData.mKey);
}


void* EA::Thread::ThreadLocalStorage::GetValue()
{
	return pthread_getspecific(mTLSData.mKey);
}


bool EA::Thread::ThreadLocalStorage::SetValue(const void* pData)
{
	if(pthread_setspecific(mTLSData.mKey, pData) == 0)
		return true;
	return false;
}

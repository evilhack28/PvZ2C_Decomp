//
//  ThreadEnumData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include <eathread/eathread_thread.h>

EA::Thread::ThreadEnumData::ThreadEnumData()
: mpThreadDynamicData(NULL)
{
}

EA::Thread::ThreadEnumData::~ThreadEnumData()
{
	Release();
}

void EA::Thread::ThreadEnumData::Release()
{
	if(mpThreadDynamicData)
	{
		mpThreadDynamicData->Release();
		mpThreadDynamicData = NULL;
	}
}

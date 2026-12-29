//
//  MutexFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"
#include <eathread/eathread_mutex.h>

namespace EA
{
	namespace Thread
	{
		extern Allocator* gpAllocator;
	}
}

EA::Thread::Mutex* EA::Thread::MutexFactory::CreateMutex()
{
	if(gpAllocator)
		return new(gpAllocator->Alloc(sizeof(EA::Thread::Mutex))) EA::Thread::Mutex;
	else
		return new EA::Thread::Mutex;
}

void EA::Thread::MutexFactory::DestroyMutex(EA::Thread::Mutex* pMutex)
{
	if(gpAllocator)
	{
		pMutex->~Mutex();
		gpAllocator->Free(pMutex);
	}
	else
		delete pMutex;
}

size_t EA::Thread::MutexFactory::GetMutexSize()
{
	return sizeof(EA::Thread::Mutex);
}

EA::Thread::Mutex* EA::Thread::MutexFactory::ConstructMutex(void* pMemory)
{
	return new(pMemory) EA::Thread::Mutex;
}

void EA::Thread::MutexFactory::DestructMutex(EA::Thread::Mutex* pMutex)
{
	pMutex->~Mutex();
}

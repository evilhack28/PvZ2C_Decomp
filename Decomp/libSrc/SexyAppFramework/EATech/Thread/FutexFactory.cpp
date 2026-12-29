//
//  FutexFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"
#include <eathread/eathread_futex.h>

namespace EA
{
	namespace Thread
	{
		extern Allocator* gpAllocator;
	}
}

EA::Thread::Futex* EA::Thread::FutexFactory::CreateFutex()
{
	if(gpAllocator)
		return new(gpAllocator->Alloc(sizeof(EA::Thread::Futex))) EA::Thread::Futex;
	else
		return new EA::Thread::Futex;
}

void EA::Thread::FutexFactory::DestroyFutex(EA::Thread::Futex* pFutex)
{
	if(gpAllocator)
	{
		pFutex->~Futex();
		gpAllocator->Free(pFutex);
	}
	else
		delete pFutex;
}

size_t EA::Thread::FutexFactory::GetFutexSize()
{
	return sizeof(EA::Thread::Futex);
}

EA::Thread::Futex* EA::Thread::FutexFactory::ConstructFutex(void* pMemory)
{
	return new(pMemory) EA::Thread::Futex;
}

void EA::Thread::FutexFactory::DestructFutex(EA::Thread::Futex* pFutex)
{
	pFutex->~Futex();
}

//
//  SemaphoreFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"
#include <eathread/eathread_semaphore.h>

namespace EA
{
	namespace Thread
	{
		extern Allocator* gpAllocator;
	}
}

EA::Thread::Semaphore* EA::Thread::SemaphoreFactory::CreateSemaphore()
{
	if(gpAllocator)
		return new(gpAllocator->Alloc(sizeof(EA::Thread::Semaphore))) EA::Thread::Semaphore;
	else
		return new EA::Thread::Semaphore;
}

void EA::Thread::SemaphoreFactory::DestroySemaphore(EA::Thread::Semaphore* pSemaphore)
{
	if(gpAllocator)
	{
		pSemaphore->~Semaphore();
		gpAllocator->Free(pSemaphore);
	}
	else
		delete pSemaphore;
}

size_t EA::Thread::SemaphoreFactory::GetSemaphoreSize()
{
	return sizeof(EA::Thread::Semaphore);
}

EA::Thread::Semaphore* EA::Thread::SemaphoreFactory::ConstructSemaphore(void* pMemory)
{
	return new(pMemory) EA::Thread::Semaphore;
}

void EA::Thread::SemaphoreFactory::DestructSemaphore(EA::Thread::Semaphore* pSemaphore)
{
	pSemaphore->~Semaphore();
}

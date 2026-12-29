//
//  ThreadLocalStorageFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"
#include <eathread/eathread.h>
#include <eathread/eathread_storage.h>

namespace EA
{
	namespace Thread
	{
		extern Allocator* gpAllocator;
	}
}

EA::Thread::ThreadLocalStorage* EA::Thread::ThreadLocalStorageFactory::CreateThreadLocalStorage()
{
	if(gpAllocator)
		return new(gpAllocator->Alloc(sizeof(EA::Thread::ThreadLocalStorage))) EA::Thread::ThreadLocalStorage;
	else
		return new EA::Thread::ThreadLocalStorage;
}

void EA::Thread::ThreadLocalStorageFactory::DestroyThreadLocalStorage(EA::Thread::ThreadLocalStorage* pThreadLocalStorage)
{
	if(gpAllocator)
	{
		pThreadLocalStorage->~ThreadLocalStorage();
		gpAllocator->Free(pThreadLocalStorage);
	}
	else
		delete pThreadLocalStorage;
}

size_t EA::Thread::ThreadLocalStorageFactory::GetThreadLocalStorageSize()
{
	return sizeof(EA::Thread::ThreadLocalStorage);
}

EA::Thread::ThreadLocalStorage* EA::Thread::ThreadLocalStorageFactory::ConstructThreadLocalStorage(void* pMemory)
{
	return new(pMemory) EA::Thread::ThreadLocalStorage;
}

void EA::Thread::ThreadLocalStorageFactory::DestructThreadLocalStorage(EA::Thread::ThreadLocalStorage* pThreadLocalStorage)
{
	pThreadLocalStorage->~ThreadLocalStorage();
}

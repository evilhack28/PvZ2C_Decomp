//
//  ThreadFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"
#include <eathread/eathread_thread.h>
#include <new>

namespace EA
{
	namespace Thread
	{
		extern Allocator* gpAllocator;
	}
}

EA::Thread::Thread* EA::Thread::ThreadFactory::CreateThread()
{
	if(gpAllocator)
		return new(gpAllocator->Alloc(sizeof(EA::Thread::Thread))) EA::Thread::Thread;
	else
		return new EA::Thread::Thread;
}

void EA::Thread::ThreadFactory::DestroyThread(Thread* pThread)
{
	if(gpAllocator)
	{
		pThread->~Thread();
		gpAllocator->Free(pThread);
	}
	else
		delete pThread;
}

size_t EA::Thread::ThreadFactory::GetThreadSize()
{
	return sizeof(Thread);
}

EA::Thread::Thread* EA::Thread::ThreadFactory::ConstructThread(void* pMemory)
{
	return new(pMemory) Thread;
}

void EA::Thread::ThreadFactory::DestructThread(Thread* pThread)
{
	pThread->~Thread();
}

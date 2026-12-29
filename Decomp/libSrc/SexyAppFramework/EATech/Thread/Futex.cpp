//
//  Futex.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include <eathread/eathread_futex.h>

/////////////// Semaphore ///////////////

void EA::Thread::Futex::CreateFSemaphore()
{
	sem_init(&mSemaphore, 0, 0);
}

void EA::Thread::Futex::DestroyFSemaphore()
{
	sem_destroy(&mSemaphore); // Android's sem_destroy is broken.
}

void EA::Thread::Futex::SignalFSemaphore()
{
	sem_post(&mSemaphore);
}

void EA::Thread::Futex::WaitFSemaphore()
{
	while ((sem_wait(&mSemaphore) == -1) && (errno == EINTR))
		continue;
}

bool EA::Thread::Futex::WaitFSemaphore(const ThreadTime&)
{
	WaitFSemaphore();
	return true;
}

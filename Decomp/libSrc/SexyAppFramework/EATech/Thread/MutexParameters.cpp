//
//  MutexParameters.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include <eathread/eathread_mutex.h>

EA::Thread::MutexParameters::MutexParameters(bool bIntraProcess, const char* /*pName*/)
	: mbIntraProcess(bIntraProcess)
{
	// Empty
}

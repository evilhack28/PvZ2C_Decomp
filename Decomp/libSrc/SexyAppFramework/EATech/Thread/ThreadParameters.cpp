//
//  ThreadParameters.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include <eathread/eathread_thread.h>

EA::Thread::ThreadParameters::ThreadParameters()
  : mpStack(NULL),
    mnStackSize(0),
    mnPriority(kThreadPriorityDefault),
    mnProcessor(kProcessorDefault),
    mbSuspended(false),
    mpName(""),
    mnAffinityMask(kThreadAffinityMaskAny)
{
    // Empty
}

//
//  ThreadIdToStringBuffer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"
#include <eathread/eathread.h>

EA::Thread::detail::ThreadIdToStringBuffer::ThreadIdToStringBuffer(EA::Thread::ThreadId threadId)
{
	sprintf(mBuf, "%d", threadId);
}

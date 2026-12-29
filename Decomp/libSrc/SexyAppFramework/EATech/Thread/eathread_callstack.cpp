//
//  eathread_callstack.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-23.
//
#include "SexyAppFramework/Common.h"

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <eathread/eathread_callstack.h>
#include <eathread/eathread_callstack_context.h>
#include <eathread/eathread_storage.h>
#include <string.h>
#include <unwind.h>

namespace EA
{
namespace Thread
{

// To do: Remove the usage of sStackBase for the platforms that it's not needed,
// as can be seen from the logic below. For example iPhone probably doesn't need it.
EA::Thread::ThreadLocalStorage sStackBase;

///////////////////////////////////////////////////////////////////////////////
// SetStackBase
//
EATHREADLIB_API void SetStackBase(void* pStackBase)
{
	if(pStackBase)
		sStackBase.SetValue(pStackBase);
	else
	{
		// Can't call GetStackLimit() because doing so would disturb the stack. 
		// As of this writing, we don't have an EAGetStackTop macro which could do this.
		// So we implement it inline here.
		#if   defined(EA_COMPILER_ARM)
			pStackBase = (void*)__current_sp();
		#elif defined(EA_COMPILER_GNUC) || defined(EA_COMPILER_CLANG)
			pStackBase = __builtin_frame_address(0);
		#endif

		if(pStackBase)
			SetStackBase(pStackBase);
		// Else failure; do nothing.
	}
}

///////////////////////////////////////////////////////////////////////////////
// InitCallstack
//
EATHREADLIB_API void InitCallstack()
{
}

///////////////////////////////////////////////////////////////////////////////
// ShutdownCallstack
//
EATHREADLIB_API void ShutdownCallstack()
{
}

///////////////////////////////////////////////////////////////////////////////
// GetInstructionPointer
//
EATHREADLIB_API EA_NO_INLINE void GetInstructionPointer(void*& pInstruction)
{
	pInstruction = __builtin_return_address(0);
}

///////////////////////////////////////////////////////////////////////////////
// GetCallstackContextSysThreadId
//
EATHREADLIB_API bool GetCallstackContextSysThreadId(CallstackContext& context, intptr_t sysThreadId)
{
	return GetCallstackContext(context, sysThreadId);
}

///////////////////////////////////////////////////////////////////////////////
// GetCallstackContext
//
EATHREADLIB_API bool GetCallstackContext(CallstackContext& context, intptr_t threadId)
{
	if ((threadId == (intptr_t)kThreadIdInvalid) || (threadId == (intptr_t)kThreadIdCurrent) || (threadId == (intptr_t)EA::Thread::GetThreadId()))
	{
		context.mSP = (uintptr_t)__builtin_frame_address(0);
		context.mLR = (uintptr_t)__builtin_return_address(0);
		void* pInstruction;
		EAGetInstructionPointer(pInstruction);
		context.mPC = (uintptr_t)pInstruction;
		context.mStackPointer = context.mSP;
		return true;
	}
	return false;
}

EATHREADLIB_API void GetCallstackContext(CallstackContext& context, const Context* pContext)
{
	context.mSP = pContext->mGpr[31];
	context.mLR = pContext->mGpr[30];
	context.mPC = pContext->mPC;
}

///////////////////////////////////////////////////////////////////////////////
// GetCallstack
//
struct UnwindCallbackContext
{
	void** mpReturnAddressArray;
	size_t mnReturnAddressArrayCapacity;
	size_t mnReturnAddressArrayIndex;
};

static _Unwind_Reason_Code UnwindCallback(_Unwind_Context* pUnwindContext, void* pUnwindCallbackContextVoid)
{
	UnwindCallbackContext* pUnwindCallbackContext = (UnwindCallbackContext*)pUnwindCallbackContextVoid;

	if(pUnwindCallbackContext->mnReturnAddressArrayIndex < pUnwindCallbackContext->mnReturnAddressArrayCapacity)
		pUnwindCallbackContext->mpReturnAddressArray[pUnwindCallbackContext->mnReturnAddressArrayIndex++] = (void*)_Unwind_GetIP(pUnwindContext);

	return _URC_NO_REASON;
}

EATHREADLIB_API size_t GetCallstack(void* callstack[], size_t maxDepth, const CallstackContext* pContext)
{
	size_t count = 0;

	if(!pContext)
	{
		UnwindCallbackContext context = { callstack, maxDepth, 0 };
		_Unwind_Backtrace(UnwindCallback, &context);
		count = context.mnReturnAddressArrayIndex;
	}

	return count;
}

///////////////////////////////////////////////////////////////////////////////
// GetModuleFromAddress
//
EATHREADLIB_API size_t GetModuleFromAddress(const void* /*pAddress*/, char* pModuleFileName, size_t moduleNameCapacity)
{
	if(moduleNameCapacity > 0)
		pModuleFileName[0] = 0;
	return 0;
}

///////////////////////////////////////////////////////////////////////////////
// GetModuleHandleFromAddress
//
EATHREADLIB_API ModuleHandle GetModuleHandleFromAddress(const void* /*pAddress*/)
{
	return 0;
}

///////////////////////////////////////////////////////////////////////////////
// GetStackBase
//
EATHREADLIB_API void* GetStackBase()
{
	void* pBase;
	if(GetPthreadStackInfo(&pBase, NULL))
		return pBase;

	// Else we require the user to have set this previously, usually via a call 
	// to SetStackBase() in the start function of this currently executing 
	// thread (or main for the main thread).
	pBase = sStackBase.GetValue();

	if(pBase == NULL)
		pBase = (void*)(((uintptr_t)&pBase + 4095) & ~4095); // Make a guess, round up to next 4096.

	return pBase;
}

///////////////////////////////////////////////////////////////////////////////
// GetStackLimit
//
void* GetStackLimit()
{
	void* pLimit;
	if (GetPthreadStackInfo(NULL, &pLimit))
		return pLimit;
	return (void*)((uintptr_t)__builtin_frame_address(0) & ~(uintptr_t)4095);
}

} // namespace Thread
} // namespace EA

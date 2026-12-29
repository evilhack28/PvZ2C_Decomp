//
//  eathread_pthread_stack_info.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-23.
//
#include "SexyAppFramework/Common.h"

#include <eathread/eathread_callstack.h>
#include <pthread.h>

namespace EA
{
namespace Thread
{

bool GetPthreadStackInfo(void** pBase, void** pLimit)
{
	bool  returnValue = false;
	void* pBaseTemp   = NULL;
	void* pLimitTemp  = NULL;

	pthread_attr_t attr;
	pthread_attr_init(&attr);

	int result = pthread_getattr_np(pthread_self(), &attr);

	if(result == 0)
	{
		// The pthread_attr_getstack() function returns the stack address and stack size
		// attributes of the thread attributes object referred to by attr in the buffers
		// pointed to by stackaddr and stacksize, respectively. According to the documentation,
		// the stack address reported is the lowest memory address and not the stack 'base'.
		// http://pubs.opengroup.org/onlinepubs/007904975/functions/pthread_attr_setstack.html
		size_t stackSize;
		result = pthread_attr_getstack(&attr, &pLimitTemp, &stackSize);

		if((result == 0) && (pLimitTemp != NULL)) // If success...
		{
			pBaseTemp   = (void*)((uintptr_t)pLimitTemp + stackSize); // p is returned by pthread_attr_getstack as the lowest address in the stack, and not the stack base.
			returnValue = true;
		}
		else
		{
			pBaseTemp  = NULL;
			pLimitTemp = NULL;
		}
	}

	pthread_attr_destroy(&attr);

	if(pBase)
		*pBase = pBaseTemp;
	if(pLimit)
		*pLimit = pLimitTemp;

	return returnValue;
}

} // namespace Thread
} // namespace EA

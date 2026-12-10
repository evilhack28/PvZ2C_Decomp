//
//  Thread.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-23.
//

#include "SexyAppFramework/Common.h"

#include <eathread/eathread_callstack.h>
#include <eathread/android/eathread_atomic_android.h>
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

/////////////// Stack ///////////////

void* GetStackLimit()
{
	void* pLimit;
	if (GetPthreadStackInfo(NULL, &pLimit))
		return pLimit;
	return (void*)((uintptr_t)__builtin_frame_address(0) & ~(uintptr_t)4095);
}

/////////////// Fake 64-bit atomics ///////////////

static pthread_mutex_t sFakeAtomic64Locks[32];

int64_t android_fake_atomic_swap_64(int64_t value, volatile int64_t* addr)
{
	pthread_mutex_t* lock = &sFakeAtomic64Locks[((uintptr_t)addr >> 3) % 32];
	pthread_mutex_lock(lock);
	int64_t oldValue = *addr;
	*addr = value;
	pthread_mutex_unlock(lock);
	return oldValue;
}

int android_fake_atomic_cmpxchg_64(int64_t oldvalue, int64_t newvalue, volatile int64_t* addr)
{
	pthread_mutex_t* lock = &sFakeAtomic64Locks[((uintptr_t)addr >> 3) % 32];
	int result;
	pthread_mutex_lock(lock);
	if (*addr == oldvalue)
	{
		*addr = newvalue;
		result = 0;
	}
	else
		result = 1;
	pthread_mutex_unlock(lock);
	return result;
}

int64_t android_fake_atomic_read_64(volatile int64_t* addr)
{
	pthread_mutex_t* lock = &sFakeAtomic64Locks[((uintptr_t)addr >> 3) % 32];
	pthread_mutex_lock(lock);
	int64_t value = *addr;
	pthread_mutex_unlock(lock);
	return value;
}

} // namespace Thread
} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <eathread/internal/config.h>
#include <eathread/eathread.h>
#include <stdarg.h>
#include <stdio.h>

namespace EA
{
	namespace Thread
	{
		EA::Thread::Allocator* gpAllocator = NULL;

		EATHREADLIB_API void SetAllocator(Allocator* pEAThreadAllocator)
		{
			gpAllocator = pEAThreadAllocator;
		}

		EATHREADLIB_API Allocator* GetAllocator()
		{
			return gpAllocator;
		}

		// Currently we take advantage of the fact that ICoreAllocator
		// is a binary mapping to EA::Thread::Allocator.
		// To do: We need to come up with a better solution that this, 
		//        as it is not future-safe and not even guaranteed to
		//        be portable. The problem is that we can't make this
		//        package dependent on the CoreAllocator package without
		//        breaking users who aren't using it.

		EATHREADLIB_API void SetAllocator(EA::Allocator::ICoreAllocator* pCoreAllocator)
		{
			gpAllocator = (EA::Thread::Allocator*)(uintptr_t)pCoreAllocator;
		}

		EATHREADLIB_API void SetThreadAffinityMask(ThreadAffinityMask nAffinityMask)
		{ 
			EA::Thread::SetThreadAffinityMask(GetThreadId(), nAffinityMask);
		}

		EATHREADLIB_API ThreadAffinityMask GetThreadAffinityMask()
		{
			return GetThreadAffinityMask(GetThreadId());
		}
	}
}

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EABase/eabase.h>
#include <EABase/eahave.h>
#include <eathread/eathread.h>
#include <eathread/eathread_thread.h>

	#include <pthread.h>
	#include <sched.h>
	#include <string.h>
	#include <errno.h>
		#include <unistd.h>
			#include <sys/time.h>

			#include <sys/prctl.h>

	

			#include <sys/syscall.h>
		

	namespace EA
	{
		namespace Thread
		{
			// Assertion variables.
			EA::Thread::AssertionFailureFunction gpAssertionFailureFunction = NULL;
			void*                                gpAssertionFailureContext  = NULL;
		}
	}

	EA::Thread::ThreadId EA::Thread::GetThreadId()
	{
		return pthread_self();
	}

	EA::Thread::ThreadId EA::Thread::GetThreadId(EA::Thread::SysThreadId id)
	{
		EAThreadDynamicData* const pTDD = EA::Thread::FindThreadDynamicData(id);
		if(pTDD)
		{   
			return pTDD->mThreadId;
		}

		return EA::Thread::kThreadIdInvalid;
	}

	int EA::Thread::GetThreadPriority()
	{
		int         policy;
		sched_param param;
		ThreadId    currentThreadId = pthread_self();

		int result = pthread_getschedparam(currentThreadId, &policy, &param);

		if(result == 0)
		{
				return kThreadPriorityDefault + param.sched_priority; // This works for both SCHED_OTHER, SCHED_RR, and SCHED_FIFO.
		}

		return kThreadPriorityDefault;
	}

	bool EA::Thread::SetThreadPriority(int nPriority)
	{
		ThreadId    currentThreadId = pthread_self();
		int         policy;
		sched_param param;
		int         result = -1;

		EAT_ASSERT(nPriority != kThreadPriorityUnknown);

			// We are assuming Kernel 2.6 and later behavior, but perhaps we should dynamically detect.
			// Linux supports three scheduling policies SCHED_OTHER, SCHED_RR, and SCHED_FIFO. 
			// The process needs to be run with superuser privileges to use SCHED_RR or SCHED_FIFO.
			// Thread priorities for SCHED_OTHER do not exist; there is only one allowed thread priority: 0.
			// Thread priorities for SCHED_RR and SCHED_FIFO are limited to the range of [1, 99] (verified with Linux 2.6.17), 
			// despite documentation on the Internet that refers to ranges of 0-99, 1-100, 1-140, etc.
			// Higher values in this range mean higher priority.
			// All of the SCHED_RR and SCHED_FIFO privileges are higher than anything running at SCHED_OTHER,
			// as they are considered to be real-time scheduling. A result of this is that there is no
			// such thing as having a thread of lower priority than normal; there are only higher real-time priorities.
			if(nPriority <= kThreadPriorityDefault)
			{
				policy = SCHED_OTHER;
				param.sched_priority = 0;
			}
			else
			{
				policy = SCHED_RR;
				param.sched_priority = (nPriority - kThreadPriorityDefault);
			}

			result = pthread_setschedparam(currentThreadId, policy, &param);

		return (result == 0);
	}

	void* EA::Thread::GetThreadStackBase()
	{
			void*     stackLow = NULL;
			size_t    stackSize = 0;
			pthread_t threadId = pthread_self();

			pthread_attr_t sattr;
			pthread_attr_init(&sattr);

				// Note: this function is non-portable; various Unix systems may have different np alternatives
				pthread_getattr_np(threadId, &sattr);

			// See http://www.opengroup.org/onlinepubs/009695399/functions/pthread_attr_getstack.html
			// stackLow is a constant. It is not the current low location but rather is the lowest allowed location.
			
			pthread_attr_getstack(&sattr, &stackLow, &stackSize);
			pthread_attr_destroy(&sattr);

			return (char*)stackLow + stackSize;
	}

	void EA::Thread::SetThreadProcessor(int nProcessor)
	{
		// Posix threading doesn't have the ability to set the processor.
			// Other Unix platforms don't provide a means to specify what processor a thread runs on. 
			// You have no choice but to let the OS schedule threads for you.
			EA_UNUSED(nProcessor);
	}

	int EA::Thread::GetThreadProcessor()
	{
				// return zero until Google provides a alternative to smp_processor_id() 
				return 0;

	}

	
	
	EATHREADLIB_API void EA::Thread::SetThreadAffinityMask(const EA::Thread::ThreadId& id, ThreadAffinityMask nAffinityMask)
	{
		EAThreadDynamicData* const pTDD = FindThreadDynamicData(id);
		if(pTDD)
		{
			pTDD->mnThreadAffinityMask = nAffinityMask;
		}
	}

	EATHREADLIB_API EA::Thread::ThreadAffinityMask EA::Thread::GetThreadAffinityMask(const EA::Thread::ThreadId& id)
	{ 
		EAThreadDynamicData* const pTDD = FindThreadDynamicData(id);
		if(pTDD)
		{
			return pTDD->mnThreadAffinityMask;
		}
	
		return kThreadAffinityMaskAny;
	}

	// Internal SetThreadName API's so we don't repeat the implementations
	namespace Internal
	{
		// This function is not currently used if the thread name can be set from any other thread
		#if !EATHREAD_OTHER_THREAD_NAMING_SUPPORTED

			static void SetCurrentThreadName(const char8_t* pName)
			{
				// http://manpages.courier-mta.org/htmlman2/prctl.2.html
				// The Linux documentation says PR_SET_NAME sets the process name, but that 
				// documentation is wrong and instead it sets the current thread name.
				char8_t nameBuf[16]; // Limited to 16 bytes, null terminated if < 16 bytes
				strncpy(nameBuf, pName, sizeof(nameBuf));
				nameBuf[15] = 0;
				prctl(PR_SET_NAME, (unsigned long)nameBuf, 0, 0, 0);
			}

		#endif

		EA::Thread::ThreadId GetId(EAThreadDynamicData* pTDD);

		void SetThreadName(EAThreadDynamicData* pTDD);
	} // namespace Internal 

	int EA::Thread::GetProcessorCount()
	{
		return (int)sysconf(_SC_NPROCESSORS_ONLN);
	}

	void EA::Thread::ThreadSleep(const ThreadTime& timeRelative)
	{
			if(timeRelative == kTimeoutImmediate)
			{
				sched_yield();
			}
			else
			{
				#if defined(EA_HAVE_nanosleep_DECL)
					nanosleep(&timeRelative, 0);
				#else
					// What to do?
				#endif
			}
	}

	namespace EA 
	{ 
		namespace Thread 
		{ 
			EAThreadDynamicData* FindThreadDynamicData(ThreadId threadId);     
		}
	}
	
	void EA::Thread::ThreadEnd(intptr_t threadReturnValue)
	{
		EAThreadDynamicData* const pTDD = FindThreadDynamicData(GetThreadId());

		if(pTDD)
		{
			pTDD->mnStatus = Thread::kStatusEnded;
			pTDD->mnReturnValue = threadReturnValue;
			pTDD->mRunMutex.Unlock();
			pTDD->Release();
		}

		pthread_exit((void*)threadReturnValue);
	}

	
	
	EA::Thread::ThreadTime EA::Thread::GetThreadTime()
	{
			// For some systems we may need to use gettimeofday() instead of clock_gettime().
				ThreadTime threadTime;
				clock_gettime(CLOCK_REALTIME, &threadTime);  // If you get a linker error about clock_getttime, you need to link librt.a (specify -lrt to the linker).
				return threadTime;
	}

	void EA::Thread::SetAssertionFailureFunction(EA::Thread::AssertionFailureFunction pAssertionFailureFunction, void* pContext)
	{
		gpAssertionFailureFunction = pAssertionFailureFunction;
		gpAssertionFailureContext  = pContext;
	}

	void EA::Thread::AssertionFailure(const char* pExpression)
	{
		if(gpAssertionFailureFunction)
			gpAssertionFailureFunction(pExpression, gpAssertionFailureContext);
		else
		{
			#if EAT_ASSERT_ENABLED

				EATHREAD_DEBUG_BREAK();
			#endif
		}
	}

namespace EA
{
	namespace Thread
	{
		namespace detail
		{
			#if !defined(EAThreadIdToString_CUSTOM_IMPLEMENTATION)

			#endif
		}
	}
}

#if !defined(EAT_ASSERT_SNPRINTF)
		#define EAT_ASSERT_SNPRINTF snprintf
#endif

	void EA::Thread::AssertionFailureV(const char* pFormat, ...)
	{
		const size_t kBufferSize = 512;
		char buffer[kBufferSize];

		va_list arguments;
		va_start(arguments, pFormat);
		const int nReturnValue = EAT_ASSERT_SNPRINTF(buffer, kBufferSize, pFormat, arguments);
		va_end(arguments);

		if(nReturnValue > 0)
		{
			buffer[kBufferSize - 1] = 0;
			AssertionFailure(buffer);
		}
	}

///////////////////////////////////////////////////////////////////////////////
// non-threaded implementation
///////////////////////////////////////////////////////////////////////////////

#if !EA_THREADS_AVAILABLE

	#include <stdio.h>

	namespace EA
	{
		namespace Thread
		{
			// Assertion variables.
			EA::Thread::AssertionFailureFunction gpAssertionFailureFunction = NULL;
			void*                                gpAssertionFailureContext  = NULL;
		}
	}

	EA::Thread::ThreadId EA::Thread::GetThreadId()
	{
		 return 1;
	}

	int EA::Thread::GetThreadPriority()
	{
		return kThreadPriorityDefault;
	}

	bool EA::Thread::SetThreadPriority(int nPriority)
	{
		return true;
	}

	void* EA::Thread::GetThreadStackBase()
	{
		return NULL;
	}

	void EA::Thread::SetThreadProcessor(int /*nProcessor*/)
	{
	}

	int EA::Thread::GetThreadProcessor()
	{
		return 0;
	}

	int EA::Thread::GetProcessorCount()
	{
		return 1;
	}

	void EA::Thread::ThreadSleep(const ThreadTime& timeRelative)
	{
	}

	void EA::Thread::ThreadEnd(intptr_t /*threadReturnValue*/)
	{
		// We could possibly call exit here.
	}

	EA::Thread::ThreadTime EA::Thread::GetThreadTime()
	{
	}

	void EA::Thread::SetAssertionFailureFunction(EA::Thread::AssertionFailureFunction pAssertionFailureFunction, void* pContext)
	{
		gpAssertionFailureFunction = pAssertionFailureFunction;
		gpAssertionFailureContext  = pContext;
	}

	void EA::Thread::AssertionFailure(const char* pExpression)
	{
		if(gpAssertionFailureFunction)
			gpAssertionFailureFunction(pExpression, gpAssertionFailureContext);
		else
		{
			#if EAT_ASSERT_ENABLED
				printf("EA::Thread::AssertionFailure: %s\n", pExpression);
			#endif
		}
	}

#endif // EA_THREADS_AVAILABLE

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <eathread/internal/config.h>
#include "eathread/internal/eathread_global.h"
#include <eathread/eathread_thread.h>
#include <eathread/eathread_mutex.h>
#include <new> // include new for placement new operator

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EABase/eabase.h>
#include <eathread/eathread_thread.h>
#include <eathread/eathread.h>
#include <eathread/eathread_callstack.h>
#include <eathread/eathread_sync.h>
#include "eathread/internal/eathread_global.h"

    #include <new>
    #include <pthread.h>
    #include <time.h>
    #include <stdio.h>
    #include <string.h>
    #include <errno.h>
        #include <sched.h>
        #include <sys/prctl.h>
        #include <sys/syscall.h>
        #include <unistd.h>

        #define EA_ALLOW_POSIX_THREADS_PRIORITIES 0

        #include <jni.h>

namespace
{
    void SetCurrentThreadNameJava(JNIEnv* env, const char* name);

    // We convert a an EAThread priority (higher value implies higher priority) to a native priority 
    // value, as some implementations of pthreads use lower values to indicate higher priority.
    void ConvertToNativePriority(int eathreadPriority, sched_param& param, int& policy)
    {
        using namespace EA::Thread;

            // We are assuming Kernel 2.6 and later behaviour, but perhaps we should dynamically detect.
            // Linux supports three scheduling policies SCHED_OTHER, SCHED_RR, and SCHED_FIFO. 
            // The process needs to be run with superuser privileges to use SCHED_RR or SCHED_FIFO.
            // Thread priorities for SCHED_OTHER do not exist; there is only one allowed thread priority: 0.
            // Thread priorities for SCHED_RR and SCHED_FIFO are limited to the range of [1, 99] (verified with Linux 2.6.17), 
            // despite documentation on the Internet that refers to ranges of 0-99, 1-100, 1-140, etc.
            // Higher values in this range mean higher priority.
            // All of the SCHED_RR and SCHED_FIFO privileges are higher than anything running at SCHED_OTHER,
            // as they are considered to be real-time scheduling. A result of this is that there is no
            // such thing as having a thread of lower priority than normal; there are only higher real-time priorities.
            policy = 0;

            #if EA_ALLOW_POSIX_THREADS_PRIORITIES
                if(eathreadPriority <= kThreadPriorityDefault)
            #endif
                {
                    #if defined(SCHED_OTHER)
                        policy = SCHED_OTHER;
                    #endif
                    param.sched_priority = 0;
                }
            #if EA_ALLOW_POSIX_THREADS_PRIORITIES
                else
                {
                    #if defined(SCHED_RR)
                        policy = SCHED_RR;
                    #endif
                    param.sched_priority = (eathreadPriority - kThreadPriorityDefault);
                }
            #else
                EA_UNUSED(eathreadPriority);
            #endif

    }

    // We convert a native priority value to an EAThread priority (higher value implies higher 
    // priority), as some implementations of pthreads use lower values to indicate higher priority.
    int ConvertFromNativePriority(const sched_param& param, int policy)
    {
        using namespace EA::Thread;

            EA_UNUSED(policy);
            return kThreadPriorityDefault + param.sched_priority; // This works for both SCHED_OTHER, SCHED_RR, and SCHED_FIFO.
    }

    // Setup stack and/or priority of a new thread
    void SetupThreadAttributes(pthread_attr_t& creationAttribs, const EA::Thread::ThreadParameters* pTP)
    {
        int result = 0;
        EA_UNUSED( result ); //only used for assertions

        // We create the thread as attached, and we'll call either pthread_join or pthread_detach, 
        // depending on whether WaitForEnd (pthread_join) is called or not (pthread_detach).

        if(pTP)
        {
            // Set thread stack address and/or size
            if(pTP->mpStack)
            {
                EAT_ASSERT(pTP->mnStackSize != 0);

					#if defined(PTHREAD_STACK_MIN)
						EAT_ASSERT((pTP->mnStackSize >= PTHREAD_STACK_MIN));
					#endif
                    result = pthread_attr_setstack(&creationAttribs, (void*)pTP->mpStack, pTP->mnStackSize);
                    EAT_ASSERT(result == 0);
            }
            else if(pTP->mnStackSize)
            {
			#if defined(PTHREAD_STACK_MIN)
				EAT_ASSERT((pTP->mnStackSize >= PTHREAD_STACK_MIN));
			#endif
                result = pthread_attr_setstacksize(&creationAttribs, pTP->mnStackSize);
                EAT_ASSERT(result == 0);
            }

            // Set initial non-zero priority
            // Even if pTP->mnPriority == kThreadPriorityDefault, we need to run this on some platforms, as the thread priority for new threads on them isn't the same as the thread priority for the main thread.
            int         policy = SCHED_OTHER;
            sched_param param;

			// initialize all fields of param before we start tinkering with them
			result = pthread_attr_getschedparam(&creationAttribs, &param);
			EAT_ASSERT(result == 0);
            ConvertToNativePriority(pTP->mnPriority, param, policy);
            result = pthread_attr_setschedpolicy(&creationAttribs, policy);
            EAT_ASSERT(result == 0);
            result = pthread_attr_setschedparam(&creationAttribs, &param);
            EAT_ASSERT(result == 0);

            // Unix doesn't let you specify thread CPU affinity via pthread attributes.
            // Instead you need to call sched_setaffinity or pthread_setaffinity_np.
        }
    }

    static void SetPlatformThreadAffinity(EAThreadDynamicData* pTDD)
    {
        if(pTDD->mThreadId != EA::Thread::kThreadIdInvalid) // If the thread has been created...
        {
                EAT_ASSERT(pTDD && (pTDD->mThreadId != EA::Thread::kThreadIdInvalid));

                    if(pTDD->mThreadPid != 0) // If the running thread has assigned its pid yet (it does so right after starting)...
                    {
                        int processor = (1 << pTDD->mStartupProcessor);
                        syscall(__NR_sched_setaffinity, pTDD->mThreadPid, sizeof(processor), &processor);
                    }
                    // Else wait till the thread has started and let it set its own affinity.
        }
        // Else the thread hasn't started yet, or has already exited. Let the thread set its own 
        // affinity when it starts.
    }

    static JavaVM* gJavaVM = NULL;
    static jclass  gEAThreadClass = NULL;
    static jmethodID gSetNameMethodId = NULL;

    // This is called just after creation of a C/C++ thread. 
    // The Java JNI requires you to do this, else bad things will happen.
    static JNIEnv* AttachJavaThread()
    {
        if(gJavaVM)
        {
            JNIEnv* env;
            jint resultCode = gJavaVM->AttachCurrentThread(&env, NULL);
            (void)resultCode;
            EAT_ASSERT_MSG(resultCode == 0, "Unable to attach thread");

            return env;
        }

        return NULL;
    }

    // This is called just before destruction of a C/C++ thread.
    // It is the complement of AttachJavaThread.
    static void DetachJavaThread()
    {
        if(gJavaVM)
            gJavaVM->DetachCurrentThread();
    }

    void SetCurrentThreadNameJava(JNIEnv* env, const char* name)
    {
		if(gJavaVM)
        {
	        jstring threadName = env->NewStringUTF(name);
	        env->CallStaticVoidMethod(gEAThreadClass, gSetNameMethodId, threadName);
	        env->DeleteLocalRef(threadName);

	        EAT_ASSERT(env->ExceptionOccurred() == NULL);
	        if (env->ExceptionOccurred() != NULL)
	        {
	            env->ExceptionDescribe();
	            env->ExceptionClear();
	        }
		}
    }

    extern "C" __attribute__ ((visibility("default"))) JNIEXPORT void JNICALL Java_com_ea_EAThread_EAThread_Init(JNIEnv* env, jclass)
    {
        env->GetJavaVM(&gJavaVM);
    }

} // namespace

namespace EA
{ 
    namespace Thread
    {
        extern Allocator* gpAllocator;

        const size_t kMaxThreadDynamicDataCount = 32;

        struct EAThreadGlobalVars
        {
            EA_PREFIX_ALIGN(8)
            char        gThreadDynamicData[kMaxThreadDynamicDataCount][sizeof(EAThreadDynamicData)] EA_POSTFIX_ALIGN(8);
            AtomicInt32 gThreadDynamicDataAllocated[kMaxThreadDynamicDataCount];
            Mutex gThreadDynamicMutex;
        };
        EATHREAD_GLOBALVARS_CREATE_INSTANCE;


        EAThreadDynamicData* AllocateThreadDynamicData()
        {
            for(size_t i(0); i < kMaxThreadDynamicDataCount; i++)
            {
                if(EATHREAD_GLOBALVARS.gThreadDynamicDataAllocated[i].SetValueConditional(1, 0))
                    return (EAThreadDynamicData*)(void*)EATHREAD_GLOBALVARS.gThreadDynamicData[i];
            }

            // This is a safety fallback mechanism. In practice it won't be used in almost all situations.
            if(gpAllocator)
                return (EAThreadDynamicData*)gpAllocator->Alloc(sizeof(EAThreadDynamicData));
            else
                return (EAThreadDynamicData*)new char[sizeof(EAThreadDynamicData)]; // We assume the returned alignment is sufficient.
        }

        void FreeThreadDynamicData(EAThreadDynamicData* pEAThreadDynamicData)
        {
            if((pEAThreadDynamicData >= (EAThreadDynamicData*)(void*)EATHREAD_GLOBALVARS.gThreadDynamicData) && (pEAThreadDynamicData < ((EAThreadDynamicData*)(void*)EATHREAD_GLOBALVARS.gThreadDynamicData + kMaxThreadDynamicDataCount)))
            {
                pEAThreadDynamicData->~EAThreadDynamicData();
                EATHREAD_GLOBALVARS.gThreadDynamicDataAllocated[pEAThreadDynamicData - (EAThreadDynamicData*)(void*)EATHREAD_GLOBALVARS.gThreadDynamicData].SetValue(0);
            }
            else
            {
                // Assume the data was allocated via the fallback mechanism.
                pEAThreadDynamicData->~EAThreadDynamicData();
                if(gpAllocator)
                    gpAllocator->Free(pEAThreadDynamicData);
                else
                    delete[] (char*)pEAThreadDynamicData;
            }
        }

        // This is a public function.
        EAThreadDynamicData* FindThreadDynamicData(ThreadId threadId)
        {
            for(size_t i(0); i < kMaxThreadDynamicDataCount; i++)
            {
                EAThreadDynamicData* const pTDD = (EAThreadDynamicData*)(void*)EATHREAD_GLOBALVARS.gThreadDynamicData[i];

                if(pTDD->mThreadId == threadId)
                    return pTDD;
            }

            return NULL; // This is no practical way we can find the data unless thread-specific storage was involved.
        }
        

    }
}

size_t EA::Thread::EnumerateThreads(ThreadEnumData* pDataArray, size_t dataArrayCapacity)
{
	size_t requiredCount = 0;

	if(dataArrayCapacity > EA::Thread::kMaxThreadDynamicDataCount)
	   dataArrayCapacity = EA::Thread::kMaxThreadDynamicDataCount;  
	
	EATHREAD_GLOBALVARS.gThreadDynamicMutex.Lock();
	for(size_t i(0); i < EA::Thread::kMaxThreadDynamicDataCount; i++)
	{
		if(EATHREAD_GLOBALVARS.gThreadDynamicDataAllocated[i].GetValue() != 0)
		{
			if(i < dataArrayCapacity)
			{
				pDataArray[requiredCount].mpThreadDynamicData = (EAThreadDynamicData*)(void*)EATHREAD_GLOBALVARS.gThreadDynamicData[i];
				pDataArray[requiredCount].mpThreadDynamicData->AddRef(); 
			}
			requiredCount++;
		}
	} 
	EATHREAD_GLOBALVARS.gThreadDynamicMutex.Unlock();

	return requiredCount;
}

EA::Thread::RunnableFunctionUserWrapper  EA::Thread::Thread::sGlobalRunnableFunctionUserWrapper = NULL;
EA::Thread::RunnableClassUserWrapper     EA::Thread::Thread::sGlobalRunnableClassUserWrapper    = NULL;
EA::Thread::AtomicInt32                  EA::Thread::Thread::sDefaultProcessor                  = kProcessorAny;
EA::Thread::AtomicUint64                 EA::Thread::Thread::sDefaultProcessorMask              = UINT64_C(0xffffffffffffffff);

EA::Thread::RunnableFunctionUserWrapper EA::Thread::Thread::GetGlobalRunnableFunctionUserWrapper()
{
    return sGlobalRunnableFunctionUserWrapper;
}

void EA::Thread::Thread::SetGlobalRunnableFunctionUserWrapper(EA::Thread::RunnableFunctionUserWrapper pUserWrapper)
{
    if(sGlobalRunnableFunctionUserWrapper)
        EAT_FAIL_MSG("Thread::SetGlobalRunnableFunctionUserWrapper already set."); // Can only be set once for the application. 
    else
        sGlobalRunnableFunctionUserWrapper = pUserWrapper;
}

EA::Thread::RunnableClassUserWrapper EA::Thread::Thread::GetGlobalRunnableClassUserWrapper()
{
    return sGlobalRunnableClassUserWrapper;
}

void EA::Thread::Thread::SetGlobalRunnableClassUserWrapper(EA::Thread::RunnableClassUserWrapper pUserWrapper)
{
    if(sGlobalRunnableClassUserWrapper)
        EAT_FAIL_MSG("EAThread::SetGlobalRunnableClassUserWrapper already set."); // Can only be set once for the application. 
    else
        sGlobalRunnableClassUserWrapper = pUserWrapper;
}

EA::Thread::Thread::Thread()
{
    mThreadData.mpData = NULL;
}

EA::Thread::Thread::Thread(const Thread& t)
  : mThreadData(t.mThreadData)
{
    if(mThreadData.mpData)
        mThreadData.mpData->AddRef();
}

EA::Thread::Thread& EA::Thread::Thread::operator=(const Thread& t)
{
    // We don't synchronize access to mpData; we assume that the user 
    // synchronizes it or this Thread instances is used from a single thread.
    if(t.mThreadData.mpData)
        t.mThreadData.mpData->AddRef();

    if(mThreadData.mpData)
        mThreadData.mpData->Release();

    mThreadData = t.mThreadData;

    return *this;
}

EA::Thread::Thread::~Thread()
{
    // We don't synchronize access to mpData; we assume that the user 
    // synchronizes it or this Thread instances is used from a single thread.
    if(mThreadData.mpData)
        mThreadData.mpData->Release();
}

static void* RunnableFunctionInternal(void* pContext)
{
    // The parent thread is sharing memory with us and we need to 
    // make sure our view of it is synchronized with the parent.
    EAReadWriteBarrier();

    EAThreadDynamicData* const pTDD        = (EAThreadDynamicData*)pContext; 
    EA::Thread::RunnableFunction pFunction = (EA::Thread::RunnableFunction)pTDD->mpStartContext[0];
    void* pCallContext                     = pTDD->mpStartContext[1];

        // Unfortunately there's no reliable way to translate a pthread_t to a 
        // thread pid value. Thus we can know the thread's pid only via the 
        // thread itself calling gettid().

      //pTDD->mThreadPid = gettid();                    // Some Linux compiler distributions declare gettid(), some don't. 
        pTDD->mThreadPid = (pid_t)syscall(__NR_gettid); // It's safest to just make the syscall directly.

        if(pTDD->mStartupProcessor != EA::Thread::kProcessorDefault && pTDD->mStartupProcessor != EA::Thread::kProcessorAny)
            SetPlatformThreadAffinity(pTDD);
        else if(pTDD->mStartupProcessor == EA::Thread::kProcessorAny)
            EA::Thread::SetThreadAffinityMask(pTDD->mnThreadAffinityMask);

    // Lock the runtime mutex which is used to allow other threads to wait on this thread with a timeout.
    pTDD->mRunMutex.Lock();         // Important that this be before the semaphore post.
    pTDD->mStartedSemaphore.Post(); // Announce that the thread has started.
    pTDD->mnStatus = EA::Thread::Thread::kStatusRunning;
    pTDD->mpStackBase = EA::Thread::GetStackBase();

    JNIEnv* jni = AttachJavaThread();
    if(pTDD->mName[0])
        SetCurrentThreadNameJava(jni, pTDD->mName);

    if(pTDD->mpBeginThreadUserWrapper)
    {
        // If user wrapper is specified, call user wrapper and pass the pFunction and pContext.
        EA::Thread::RunnableFunctionUserWrapper pWrapperFunction = (EA::Thread::RunnableFunctionUserWrapper)pTDD->mpBeginThreadUserWrapper;
        pTDD->mnReturnValue = pWrapperFunction(pFunction, pCallContext);
    }
    else
        pTDD->mnReturnValue = pFunction(pCallContext);

        DetachJavaThread();

    void* pReturnValue = (void*)pTDD->mnReturnValue;
    pTDD->mnStatus = EA::Thread::Thread::kStatusEnded;
    pTDD->mRunMutex.Unlock();
    pTDD->Release();

    return pReturnValue;
}

static void* RunnableObjectInternal(void* pContext)
{
    EAThreadDynamicData* const pTDD  = (EAThreadDynamicData*)pContext; 
    EA::Thread::IRunnable* pRunnable = (EA::Thread::IRunnable*)pTDD->mpStartContext[0];
    void* pCallContext               = pTDD->mpStartContext[1];

        // Unfortunately there's no reliable way to translate a pthread_t to a 
        // thread pid value. Thus we can know the thread's pid only via the 
        // thread itself calling gettid().

      //pTDD->mThreadPid = gettid();                    // Some Linux compiler distributions declare gettid(), some don't. 
        pTDD->mThreadPid = (pid_t)syscall(__NR_gettid); // It's safest to just make the syscall directly.

        if(pTDD->mStartupProcessor != EA::Thread::kProcessorDefault && pTDD->mStartupProcessor != EA::Thread::kProcessorAny)
            SetPlatformThreadAffinity(pTDD);
        else if(pTDD->mStartupProcessor == EA::Thread::kProcessorAny)
            EA::Thread::SetThreadAffinityMask(pTDD->mnThreadAffinityMask);

    pTDD->mRunMutex.Lock();         // Important that this be before the semaphore post.
    pTDD->mStartedSemaphore.Post();

    pTDD->mnStatus = EA::Thread::Thread::kStatusRunning;

    JNIEnv* jni = AttachJavaThread();
    if(pTDD->mName[0])
        SetCurrentThreadNameJava(jni, pTDD->mName);

    if(pTDD->mpBeginThreadUserWrapper)
    {
        // If user wrapper is specified, call user wrapper and pass the pFunction and pContext.
        EA::Thread::RunnableClassUserWrapper pWrapperClass = (EA::Thread::RunnableClassUserWrapper)pTDD->mpBeginThreadUserWrapper;
        pTDD->mnReturnValue = pWrapperClass(pRunnable, pCallContext);
    }
    else
        pTDD->mnReturnValue = pRunnable->Run(pCallContext);

        DetachJavaThread();

    void* const pReturnValue = (void*)pTDD->mnReturnValue;
    pTDD->mnStatus = EA::Thread::Thread::kStatusEnded;
    pTDD->mRunMutex.Unlock();
    pTDD->Release();

    return pReturnValue;
}

/// BeginThreadInternal
/// Extraction of both RunnableFunction and RunnableObject EA::Thread::Begin in order to have thread initialization
/// in one place
static EA::Thread::ThreadId BeginThreadInternal(EAThreadData& mThreadData, void* pRunnableOrFunction, void* pContext, const EA::Thread::ThreadParameters* pTP,
                                                void* pUserWrapper, void* (*InternalThreadFunction)(void*))
{
    using namespace EA::Thread;

    // The parent thread is sharing memory with us and we need to
    // make sure our view of it is synchronized with the parent.
    EAReadWriteBarrier();

    // Check there is an entry for the current thread context in our ThreadDynamicData array.
    EA::Thread::ThreadId thisThreadId = EA::Thread::GetThreadId();
    if(!FindThreadDynamicData(thisThreadId))
    {
        EAThreadDynamicData* pData = new(AllocateThreadDynamicData()) EAThreadDynamicData;
        if(pData)
        {
            pData->AddRef(); // AddRef for ourselves, to be released upon this Thread class being deleted or upon Begin being called again for a new thread.
                             // Do no AddRef for thread execution because this is not an EAThread managed thread.
            pData->AddRef(); // AddRef for this function, to be released upon this function's exit.                
            pData->mThreadId = thisThreadId;
            pData->mSysThreadId = GetSysThreadId();
			pData->mThreadPid = 0;
            strncpy(pData->mName, "external", EATHREAD_NAME_SIZE);
            pData->mName[EATHREAD_NAME_SIZE - 1] = 0;
            pData->mpStackBase = EA::Thread::GetStackBase();
        }
    }
    
    if(mThreadData.mpData)
        mThreadData.mpData->Release(); // Matches the "AddRef for ourselves" below.

    // We use the pData temporary throughout this function because it's possible that mThreadData.mpData could be 
    // modified as we are executing, in particular in the case that mThreadData.mpData is destroyed and changed 
    // during execution.
    EAThreadDynamicData* pData = new(AllocateThreadDynamicData()) EAThreadDynamicData; // Note that we use a special new here which doesn't use the heap.
    EAT_ASSERT(pData);

    if(pData)
    {
        mThreadData.mpData = pData;

        pData->AddRef(); // AddRef for ourselves, to be released upon this Thread class being deleted or upon Begin being called again for a new thread.
        pData->AddRef(); // AddRef for the thread, to be released upon the thread exiting.
        pData->AddRef(); // AddRef for this function, to be released upon this function's exit.
        pData->mThreadId = kThreadIdInvalid;
        pData->mSysThreadId = 0;
        pData->mThreadPid = 0;
        pData->mnStatus = Thread::kStatusNone;
        pData->mpStartContext[0] = pRunnableOrFunction;
        pData->mpStartContext[1] = pContext;
        pData->mpBeginThreadUserWrapper = pUserWrapper;
        pData->mStartupProcessor = pTP ? pTP->mnProcessor % EA::Thread::GetProcessorCount() : kProcessorDefault;
        pData->mnThreadAffinityMask = pTP ? pTP->mnAffinityMask : kThreadAffinityMaskAny;
		if(pTP && pTP->mpName)
			strncpy(pData->mName, pTP->mpName, EATHREAD_NAME_SIZE);
		pData->mName[EATHREAD_NAME_SIZE - 1] = 0;
        
        // Pass NULL attribute pointer if there are no special setup steps
        pthread_attr_t* pCreationAttribs = NULL;
        int result(0);

        pthread_attr_t creationAttribs;

        // SetupThreadAttributes is always called in order to create threads as detached
        pthread_attr_init(&creationAttribs);

		SetupThreadAttributes(creationAttribs, pTP);
        pCreationAttribs = &creationAttribs;

        result = pthread_create(&pData->mThreadId, pCreationAttribs, InternalThreadFunction, pData);
        
        if(result == 0) // If success...
        {
            ThreadId threadIdTemp = pData->mThreadId; // Temp value because Release below might delete pData.

            // If additional attributes were used, free initialization data.
            if(pCreationAttribs)
            {
                result = pthread_attr_destroy(pCreationAttribs);
                EAT_ASSERT(result == 0);
            }

			if(pData->mStartupProcessor != kProcessorDefault && pData->mStartupProcessor != EA::Thread::kProcessorAny) 
				SetPlatformThreadAffinity(pData);
			else if(pData->mStartupProcessor == EA::Thread::kProcessorAny)
				EA::Thread::SetThreadAffinityMask(pData->mThreadId, pData->mnThreadAffinityMask);

            pData->Release(); // Matches AddRef for this function.
            return threadIdTemp;
        }

        // If additional attributes were used, free initialization data
        if(pCreationAttribs)
        {
            result = pthread_attr_destroy(pCreationAttribs);
            EAT_ASSERT(result == 0);
        }

        pData->Release(); // Matches AddRef for "cleanup" above.
        pData->Release(); // Matches AddRef for this Thread class above.
        pData->Release(); // Matches AddRef for thread above.
        mThreadData.mpData = NULL; // mThreadData.mpData == pData
    }

    return (ThreadId)kThreadIdInvalid;
}

EA::Thread::ThreadId EA::Thread::Thread::Begin(RunnableFunction pFunction, void* pContext, const ThreadParameters* pTP, RunnableFunctionUserWrapper pUserWrapper)
{
    ThreadId threadId = BeginThreadInternal(mThreadData, reinterpret_cast<void*>((uintptr_t)pFunction), pContext, pTP, reinterpret_cast<void*>((uintptr_t)pUserWrapper), RunnableFunctionInternal);

    if(pTP && pTP->mnProcessor == EA::Thread::kProcessorAny)
        EA::Thread::Thread::SetAffinityMask(pTP->mnAffinityMask);  

    if(pTP && pTP->mpName)
        SetName(pTP->mpName);

    return threadId;
}

EA::Thread::ThreadId EA::Thread::Thread::Begin(IRunnable* pRunnable, void* pContext, const ThreadParameters* pTP, RunnableClassUserWrapper pUserWrapper)
{
    ThreadId threadId = BeginThreadInternal(mThreadData, reinterpret_cast<void*>((uintptr_t)pRunnable), pContext, pTP, reinterpret_cast<void*>((uintptr_t)pUserWrapper), RunnableObjectInternal);

    if(pTP && pTP->mnProcessor == EA::Thread::kProcessorAny)
        EA::Thread::Thread::SetAffinityMask(pTP->mnAffinityMask);  

    if(pTP && pTP->mpName)
        SetName(pTP->mpName);

    return threadId;
}

EA::Thread::Thread::Status EA::Thread::Thread::WaitForEnd(const ThreadTime& timeoutAbsolute, intptr_t* pThreadReturnValue)
{
    // In order to support timeoutAbsolute, we don't just call pthread_join, as that's an infinitely blocking call.
    // Instead we wait on a Mutex (with a timeout) which the running thread locked, and will unlock as it is exiting.
    // Only after the successful Mutex lock do we call pthread_join, as we know that it won't block for an indeterminate
    // amount of time (barring a thread priority inversion problem). If the user never calls WaitForEnd, then we 
    // will eventually call pthread_detach in the EAThreadDynamicData destructor.

    // The mThreadData memory is shared between threads and when 
    // reading it we must be synchronized.
    EAReadWriteBarrier();

    // A mutex lock around mpData is not needed below because mpData is never allowed to go from non-NULL to NULL. 
    // However, there is an argument that can be made for placing a memory read barrier before reading it.

    if(mThreadData.mpData) // If this is non-zero then we must have created the thread.
    {
        EAT_ASSERT(mThreadData.mpData->mThreadId != kThreadIdInvalid); // WaitForEnd can't be called on a thread that hasn't been started

        // We must not call WaitForEnd from the thread we are waiting to end. 
        // That would result in a deadlock, at least if the timeout was infinite.
        EAT_ASSERT(mThreadData.mpData->mThreadId != EA::Thread::GetThreadId());

        Status currentStatus = GetStatus();

        if(currentStatus == kStatusNone) // If the thread hasn't started yet...
        {
            // The thread has not been started yet. Wait on the semaphore (which is posted when the thread actually starts executing).
            Semaphore::Result result = (Semaphore::Result)mThreadData.mpData->mStartedSemaphore.Wait(timeoutAbsolute);
            EAT_ASSERT(result != Semaphore::kResultError);

            if(result >= 0) // If the Wait succeeded, as opposed to timing out...
            {
                // We know for sure that the thread status is running now.
                currentStatus = kStatusRunning;
                mThreadData.mpData->mStartedSemaphore.Post(); // Re-post the semaphore so that any other callers of WaitForEnd don't block on the Wait above.
            }
        } // fall through.

        if(currentStatus == kStatusRunning) // If the thread has started but not yet exited...
        {
            // Lock on the mutex (which is available when the thread is exiting)
            Mutex::Result result = (Mutex::Result)mThreadData.mpData->mRunMutex.Lock(timeoutAbsolute);
            EAT_ASSERT(result != Mutex::kResultError);

            if(result > 0) // If the Lock succeeded, as opposed to timing out... then the thread has exited or is in the process of exiting.
            {
                // Do a pthread join. This is a blocking call, but we know that it will end very soon, 
                // as the mutex unlock the thread did is done right before the thread returns to the OS.
                // The return value of pthread_join has information that isn't currently useful to us.
                pthread_join(mThreadData.mpData->mThreadId, NULL);
                mThreadData.mpData->mThreadId = kThreadIdInvalid;

                // We know for sure that the thread status is ended now.
                currentStatus = kStatusEnded;
                mThreadData.mpData->mRunMutex.Unlock();
            }
            // Else the Lock timed out, which means that the thread didn't exit before we ran out of time.
            // In this case we need to return to the user that the status is kStatusRunning.
        }
        else
        {
            // Else currentStatus == kStatusEnded.
            pthread_join(mThreadData.mpData->mThreadId, NULL);
            mThreadData.mpData->mThreadId = kThreadIdInvalid;
        }

        if(currentStatus == kStatusEnded)
        {
            // Call GetStatus again to get the thread return value.
            currentStatus = GetStatus(pThreadReturnValue);
        }

        return currentStatus;
    }
    else
    {
        // Else the user hasn't started the thread yet, so we wait until the user starts it.
        // Ideally, what we really want to do here is wait for some kind of signal. 
        // Instead for the time being we do a polling loop. 
        while((!mThreadData.mpData || (mThreadData.mpData->mThreadId == kThreadIdInvalid)) && (GetThreadTime() < timeoutAbsolute))
        {
            ThreadSleep(1);
            EAReadWriteBarrier();
            EACompilerMemoryBarrier();
        }

        if(mThreadData.mpData)
            return WaitForEnd(timeoutAbsolute);
    }

    return kStatusNone; 
}

EA::Thread::Thread::Status EA::Thread::Thread::GetStatus(intptr_t* pThreadReturnValue) const
{
    if(mThreadData.mpData)
    {
        EAReadBarrier();
        Status status = (Status)mThreadData.mpData->mnStatus;

        if(pThreadReturnValue && (status == kStatusEnded))
            *pThreadReturnValue = mThreadData.mpData->mnReturnValue;

        return status;
    }

    return kStatusNone;
}

EA::Thread::ThreadId EA::Thread::Thread::GetId() const
{
    // A mutex lock around mpData is not needed below because 
    // mpData is never allowed to go from non-NULL to NULL. 
    if(mThreadData.mpData)
        return mThreadData.mpData->mThreadId;

    return kThreadIdInvalid;
}

int EA::Thread::Thread::GetPriority() const
{
    // A mutex lock around mpData is not needed below because 
    // mpData is never allowed to go from non-NULL to NULL. 
    if(mThreadData.mpData)
    {
        int         policy;
        sched_param param;

        int result = pthread_getschedparam(mThreadData.mpData->mThreadId, &policy, &param);

        if(result == 0)
            return ConvertFromNativePriority(param, policy);

        return kThreadPriorityDefault;
    }

    return kThreadPriorityUnknown;
}

bool EA::Thread::Thread::SetPriority(int nPriority)
{
    // A mutex lock around mpData is not needed below because 
    // mpData is never allowed to go from non-NULL to NULL. 
    EAT_ASSERT(nPriority != kThreadPriorityUnknown);

    if(mThreadData.mpData)
    {
        int         policy;
        sched_param param;

        int result = pthread_getschedparam(mThreadData.mpData->mThreadId, &policy, &param);

        if(result == 0) // If success...
        {
            ConvertToNativePriority(nPriority, param, policy);

            result = pthread_setschedparam(mThreadData.mpData->mThreadId, policy, &param);
        }

        return (result == 0);
    }

    return false;
}

// To consider: Make it so we return a value.
void EA::Thread::Thread::SetProcessor(int nProcessor)
{
        if(mThreadData.mpData)
        {
            mThreadData.mpData->mStartupProcessor = nProcessor; // Assign this in case the thread hasn't started yet and thus we are leaving it a message to set it when it has started.
            SetPlatformThreadAffinity(mThreadData.mpData);
        }
}

void EA::Thread::Thread::SetAffinityMask(EA::Thread::ThreadAffinityMask nAffinityMask)
{
    if(mThreadData.mpData->mThreadId)
    {
        SetThreadAffinityMask(mThreadData.mpData->mThreadId, nAffinityMask);
    }
}

EA::Thread::ThreadAffinityMask EA::Thread::Thread::GetAffinityMask()
{
    if(mThreadData.mpData->mThreadId)
    {
        return mThreadData.mpData->mnThreadAffinityMask;
    }
    
    return kThreadAffinityMaskAny;
}

void EA::Thread::Thread::Wake()
{
    // Todo: implement this. The solution is to use a signal to wake the sleeping thread via an EINTR.
    // Possibly use the SIGCONT signal. Have to look into this to tell what the best approach is.
}

const char* EA::Thread::Thread::GetName() const
{
    if(mThreadData.mpData)
        return mThreadData.mpData->mName;

    return "";
}

void EA::Thread::Thread::SetName(const char* pName)
{
    if(mThreadData.mpData && pName)
    {
        strncpy(mThreadData.mpData->mName, pName, EATHREAD_NAME_SIZE);
        mThreadData.mpData->mName[EATHREAD_NAME_SIZE - 1] = 0;

        // Under some Unixes you can name only the current thread, so we apply the naming
        // only if the currently executing thread is the one that is associated with
        // this class object.
        if(GetId() == EA::Thread::GetThreadId())
            Internal::SetCurrentThreadName(pName);
    }
}

namespace EA
{
    namespace Thread
    {
        void SetCurrentThreadName(JNIEnv* env, const char* pName);
    }
}

namespace EA
{
	namespace Thread
	{
		extern Allocator* gpAllocator;
	}
}

extern const size_t kMaxThreadDynamicDataCount;
EATHREAD_GLOBALVARS_EXTERN_INSTANCE;

///////////////////////////////////////////////////////////////////////////////
// non-threaded implementation
///////////////////////////////////////////////////////////////////////////////

#if !EA_THREADS_AVAILABLE

	// If mulitithreading support is not available, we can't implement anything
	// here that works. All we do is define a null implementation that links
	// but fails all operations.

	EA::Thread::ThreadParameters::ThreadParameters()
	  : mpStack(NULL),
		mnStackSize(0),
		mnPriority(kThreadPriorityDefault),
		mnProcessor(kProcessorDefault),
		mpName(""),
		mbDisablePriorityBoost(false)
	{
	}

	EA::Thread::Thread::Thread()
	{
		mThreadData.mpData = NULL;
	}

	EA::Thread::Thread::Thread(const Thread& /*t*/)
	{
	}

	EA::Thread::Thread& EA::Thread::Thread::operator=(const Thread& /*t*/)
	{
		return *this;
	}

	EA::Thread::Thread::~Thread()
	{
	}

	EA::Thread::RunnableFunctionUserWrapper  EA::Thread::Thread::sGlobalRunnableFunctionUserWrapper = NULL;
	EA::Thread::RunnableClassUserWrapper     EA::Thread::Thread::sGlobalRunnableClassUserWrapper    = NULL;
	EA::Thread::AtomicInt32                  EA::Thread::Thread::sDefaultProcessor                  = kProcessorAny;
	EA::Thread::AtomicUint64                 EA::Thread::Thread::sDefaultProcessorMask              = UINT64_C(0xffffffffffffffff);

	EA::Thread::RunnableFunctionUserWrapper EA::Thread::Thread::GetGlobalRunnableFunctionUserWrapper()
	{
		return sGlobalRunnableFunctionUserWrapper;
	}

	void EA::Thread::Thread::SetGlobalRunnableFunctionUserWrapper(EA::Thread::RunnableFunctionUserWrapper pUserWrapper)
	{
		if (sGlobalRunnableFunctionUserWrapper != NULL)
		{
			// Can only be set once in entire game. 
			EAT_ASSERT(false);
		}
		else
			sGlobalRunnableFunctionUserWrapper = pUserWrapper;
	}

	EA::Thread::RunnableClassUserWrapper EA::Thread::Thread::GetGlobalRunnableClassUserWrapper()
	{
		return sGlobalRunnableClassUserWrapper;
	}

	void EA::Thread::Thread::SetGlobalRunnableClassUserWrapper(EA::Thread::RunnableClassUserWrapper pUserWrapper)
	{
		if (sGlobalRunnableClassUserWrapper != NULL)
		{
			// Can only be set once in entire game. 
			EAT_ASSERT(false);
		}
		else
			sGlobalRunnableClassUserWrapper = pUserWrapper;
	}

	EA::Thread::ThreadId EA::Thread::Thread::Begin(RunnableFunction /*pFunction*/, void* /*pContext*/, const ThreadParameters* /*pTP*/, RunnableFunctionUserWrapper /*pUserWrapper*/)
	{
		return kThreadIdInvalid;
	}

	EA::Thread::ThreadId EA::Thread::Thread::Begin(IRunnable* /*pRunnable*/, void* /*pContext*/, const ThreadParameters* /*pTP*/, RunnableClassUserWrapper /*pUserWrapper*/)
	{
		return kThreadIdInvalid;
	}

	EA::Thread::Thread::Status EA::Thread::Thread::WaitForEnd(const ThreadTime& /*timeoutAbsolute*/, intptr_t* /*pThreadReturnValue*/)
	{
		return kStatusNone; 
	}

	EA::Thread::Thread::Status EA::Thread::Thread::GetStatus(intptr_t* /*pThreadReturnValue*/) const
	{
		return kStatusNone;
	}

	EA::Thread::ThreadId EA::Thread::Thread::GetId() const
	{
		return (ThreadId)kThreadIdInvalid;
	}

	int EA::Thread::Thread::GetPriority() const
	{
		return kThreadPriorityUnknown;
	}

	bool EA::Thread::Thread::SetPriority(int /*nPriority*/)
	{
		return false;
	}

	void EA::Thread::Thread::SetProcessor(int /*nProcessor*/)
	{
	}

	void EA::Thread::Thread::Wake()
	{
	}

	const char* EA::Thread::Thread::GetName() const
	{
		return "";
	}

 
	void EA::Thread::Thread::SetName(const char* /*pName*/)
	{
	}

#endif // !EA_THREADS_AVAILABLE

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

} // namespace Thread
} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// eathread_mutex_unix.cpp
///////////////////////////////////////////////////////////////////////////////

#include <eathread/eathread_mutex.h>

#if defined(EA_PLATFORM_UNIX) || EA_POSIX_THREADS_AVAILABLE
	#include <errno.h>
	#include <string.h>


	EAMutexData::EAMutexData()
		: mMutex(), mnLockCount(0)
	{
		#if EAT_ASSERT_ENABLED
			mThreadId = EA::Thread::kThreadIdInvalid; 
		#endif

		::memset(&mMutex, 0, sizeof(mMutex));
	}

	void EAMutexData::SimulateLock(bool bLock)
	{
		if(bLock)
		{
			++mnLockCount;

#if EAT_ASSERT_ENABLED 
			mThreadId = EA::Thread::GetThreadId();
#endif
		}
		else
		{
			--mnLockCount;

#if EAT_ASSERT_ENABLED 
			mThreadId = EA::Thread::kThreadIdInvalid;
#endif
		}
	}




	EA::Thread::Mutex::Mutex(const MutexParameters* pMutexParameters, bool bDefaultParameters)
	{
		if(!pMutexParameters && bDefaultParameters)
		{
			MutexParameters parameters;
			Init(&parameters);
		}
		else
			Init(pMutexParameters);
	}


	EA::Thread::Mutex::~Mutex()
	{
		EAT_ASSERT(mMutexData.mnLockCount == 0);
		pthread_mutex_destroy(&mMutexData.mMutex);
	}


	bool EA::Thread::Mutex::Init(const MutexParameters* pMutexParameters)
	{
		if(pMutexParameters)
		{
			mMutexData.mnLockCount = 0;

			pthread_mutexattr_t attr;
			pthread_mutexattr_init(&attr);

			pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);

			#if !defined( EA_PLATFORM_NX ) // NX defines PTHREAD_PROCESS_PRIVATE but doesn't implement pthread_mutexattr_setpshared because they are all private.
				#if defined(PTHREAD_PROCESS_PRIVATE)    // Some pthread implementations don't recognize this.
					#if defined(PTHREAD_PROCESS_SHARED)
						if (pMutexParameters->mbIntraProcess)
							pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_PRIVATE);
						else
							pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
					#else
						pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_PRIVATE);
					#endif
				#endif
			#endif

			const int result = pthread_mutex_init(&mMutexData.mMutex, &attr);
			pthread_mutexattr_destroy(&attr);

			EAT_ASSERT(result != -1);
			return (result != -1);
		}

		return false;
	}


	int EA::Thread::Mutex::Lock(const ThreadTime& timeoutAbsolute)
	{
		int result;

		EAT_ASSERT(mMutexData.mnLockCount < 100000);

		if(timeoutAbsolute == kTimeoutNone)
		{
			result = pthread_mutex_lock(&mMutexData.mMutex);

			if(result != 0)
			{
				EAT_ASSERT(false);
				return kResultError;
			}
		}
		else if(timeoutAbsolute == kTimeoutImmediate)
		{
			result = pthread_mutex_trylock(&mMutexData.mMutex);

			if(result != 0)
			{
				if(result == EBUSY)
					return kResultTimeout;

				EAT_ASSERT(false);
				return kResultError;
			}
		}
		else
		{
			#if (defined(EA_PLATFORM_LINUX) || defined(EA_PLATFORM_WINDOWS)) && !defined(EA_PLATFORM_CYGWIN) && !defined(EA_PLATFORM_ANDROID)
				const timespec* pTimeSpec = &timeoutAbsolute;
				result = pthread_mutex_timedlock(&mMutexData.mMutex, const_cast<timespec*>(pTimeSpec)); // Some pthread implementations use non-const timespec, so cast for them.

				if(result != 0)
				{
					if(result == ETIMEDOUT)
						return kResultTimeout;
					EAT_ASSERT(false);
					return kResultError;
				}
			#else // OSX, BSD
				// Some Posix systems don't have pthread_mutex_timedlock. In these
				// cases we fall back to a polling mechanism. However, polling really
				// isn't proper because the polling thread might be at a greater 
				// priority level than the lock-owning thread and thus this code
				// might not work as well as desired.
				while(((result = pthread_mutex_trylock(&mMutexData.mMutex)) != 0) && (GetThreadTime() < timeoutAbsolute))
					ThreadSleep(1);

				if(result != 0)
				{
					if(result == EBUSY)
						return kResultTimeout;
					EAT_ASSERT(false);
					return kResultError;
				}
			#endif
		}

		EAT_ASSERT(mMutexData.mThreadId = EA::Thread::GetThreadId()); // Intentionally '=' here and not '=='.
		EAT_ASSERT(mMutexData.mnLockCount >= 0);
		return ++mMutexData.mnLockCount; // This is safe to do because we have the lock.
	}


	int EA::Thread::Mutex::Unlock()
	{
		EAT_ASSERT(mMutexData.mThreadId == EA::Thread::GetThreadId());
		EAT_ASSERT(mMutexData.mnLockCount > 0);

		const int nReturnValue(--mMutexData.mnLockCount); // This is safe to do because we have the lock.

		if(pthread_mutex_unlock(&mMutexData.mMutex) != 0)
		{
			EAT_ASSERT(false);
			return nReturnValue + 1;
		}

		return nReturnValue;
	}


	int EA::Thread::Mutex::GetLockCount() const
	{
		return mMutexData.mnLockCount;
	}


	bool EA::Thread::Mutex::HasLock() const
	{
		#if EAT_ASSERT_ENABLED
			return (mMutexData.mnLockCount > 0) && (mMutexData.mThreadId == GetThreadId());
		#else
			return (mMutexData.mnLockCount > 0); // This is the best we can do.
		#endif
	}


#endif // EA_PLATFORM_XXX

///////////////////////////////////////////////////////////////////////////////
// eathread_semaphore_android.cpp
///////////////////////////////////////////////////////////////////////////////

#include <eathread/eathread_semaphore.h>

#if defined(EA_PLATFORM_ANDROID)
	#include <time.h>
	#include <string.h>
	#include <limits.h>
	#include <stdio.h>
	#include <sys/errno.h>

	EASemaphoreData::EASemaphoreData()
		: mnCount(0), mnMaxCount(INT_MAX)
	{
		memset(&mSemaphore, 0, sizeof(mSemaphore)); 
	}




	EA::Thread::Semaphore::Semaphore(const SemaphoreParameters* pSemaphoreParameters, bool bDefaultParameters)
	{
		if(!pSemaphoreParameters && bDefaultParameters)
		{
			SemaphoreParameters parameters;
			Init(&parameters);
		}
		else
			Init(pSemaphoreParameters);
	}


	EA::Thread::Semaphore::Semaphore(int initialCount)
	{
		SemaphoreParameters parameters(initialCount);
		Init(&parameters);
	}


	EA::Thread::Semaphore::~Semaphore()
	{
		sem_destroy(&mSemaphoreData.mSemaphore);   

		// Can't use the following because Android's sem_destroy is broken. http://code.google.com/p/android/issues/detail?id=3106
		//
		// int result = -1;
		// 
		// for(;;)
		// {
		//     result = sem_destroy(&mSemaphoreData.mSemaphore);
		// 
		//     if((result == -1) && (errno == EBUSY)) // If another thread or process is blocked on this semaphore...
		//         ThreadSleep(kTimeoutYield);        // Yield. If we don't yield, it's possible we could block other other threads or processes from running, on some systems.
		//     else
		//         break;
		// }
		// 
		// EAT_ASSERT(result != -1);
	}


	bool EA::Thread::Semaphore::Init(const SemaphoreParameters* pSemaphoreParameters)
	{
		if(pSemaphoreParameters)
		{
			mSemaphoreData.mnCount    = pSemaphoreParameters->mInitialCount;
			mSemaphoreData.mnMaxCount = pSemaphoreParameters->mMaxCount;

			if(mSemaphoreData.mnCount < 0)
				mSemaphoreData.mnCount = 0;

			// TODO intraprocess not supported on Android. Assert? Fail?

			mSemaphoreData.mbIntraProcess = false;
			int result = sem_init(&mSemaphoreData.mSemaphore, 0, (unsigned int)mSemaphoreData.mnCount);
			if(result != 0)
			{
				EAT_ASSERT(false);
				memset(&mSemaphoreData.mSemaphore, 0, sizeof(mSemaphoreData.mSemaphore));
			}

			return (result != -1);
		}

		return false;
	}


	int EA::Thread::Semaphore::Wait(const ThreadTime& timeoutAbsolute)
	{
		int result;

		if(timeoutAbsolute == kTimeoutNone)
		{
			// We retry waits that were interrupted by signals. Should we instead require
			// the user to deal with this and return an error value? Or should we require
			// the user to disable the appropriate signal interruptions?
			while(((result = sem_wait(&mSemaphoreData.mSemaphore)) != 0) && (errno == EINTR))
			{
				continue;
			}
			int val;
			sem_getvalue(&mSemaphoreData.mSemaphore, &val);

			if(result != 0)
			{
				EAT_ASSERT(false); // This is an error condition.
				return kResultError;
			}
		}
		else if(timeoutAbsolute == kTimeoutImmediate)
		{
			// The sem_trywait() and sem_wait() functions shall return zero if the calling process successfully 
			// performed the semaphore lock operation on the semaphore designated by sem. If the call was 
			// unsuccessful, the state of the semaphore shall be unchanged, and the function shall return a 
			// value of -1 and set errno to indicate the error.
			int trywaitResult = sem_trywait(&mSemaphoreData.mSemaphore);

			if(trywaitResult == -1)
			{
				if(errno == EAGAIN) // The sem_* family of functions are different from pthreads because they set errno instead of returning an error value.
					return kResultTimeout;

				return kResultError;
			}

			// Android sem_trywait is broken and in earlier versions returns EAGAIN instead of setting 
			// errno to EAGAIN. http://source-android.frandroid.com/bionic/libc/docs/CHANGES.TXT
			#if defined(EA_PLATFORM_ANDROID) 
				if(trywaitResult == EAGAIN)
					return kResultTimeout;
			#endif
		}
		else
		{
			// Some systems don't have a sem_timedwait. In these cases we 
			// fall back to a polling mechanism. However, polling really
			// isn't proper because the polling thread might be at a greater 
			// priority level than the lock-owning thread and thus this code
			// might not work as well as desired.

			// We retry waits that were interrupted by signals. Should we instead require
			// the user to deal with this and return an error value? Or should we require
			// the user to disable the appropriate signal interruptions?
			while(((result = sem_timedwait(&mSemaphoreData.mSemaphore, &timeoutAbsolute)) != 0) && (errno == EINTR))
			{
				continue;
			}

			if(result != 0)
			{
				if(errno == ETIMEDOUT)
					return kResultTimeout;

				return kResultError;
			}
		}

		EAT_ASSERT(mSemaphoreData.mnCount > 0);
		return (int)mSemaphoreData.mnCount.Decrement(); // AtomicInt32 operation. Note that the value of the semaphore count could change from the returned value by the time the caller reads it. This is fine but the user should understand this.
	}


	int EA::Thread::Semaphore::Post(int count)
	{
		// Some systems have a sem_post_multiple which we could take advantage 
		// of here to atomically post multiple times.
		EAT_ASSERT(mSemaphoreData.mnCount >= 0);

		// It's hard to correctly implement mnMaxCount here, given that it 
		// may be modified by multiple threads during this execution. So if you want
		// to use max-count with an IntraProcess semaphore safely then you need to 
		// post only from a single thread, or at least a single thread at a time.
		
		int currentCount = mSemaphoreData.mnCount;

		// If count would cause an overflow exit early
		if ((mSemaphoreData.mnMaxCount - count) < currentCount)
			return kResultError;

		currentCount += count;

		while(count-- > 0)
		{
			++mSemaphoreData.mnCount;     // AtomicInt32 operation.

			if(sem_post(&mSemaphoreData.mSemaphore) != 0)
			{
				--mSemaphoreData.mnCount; // AtomicInt32 operation.
				EAT_ASSERT(false);
				return kResultError;        
			}
		}

		// If all count posts occurred...
		return currentCount; // It's possible that another thread may have modified this value since we changed it, but that's not important.
	}


	int EA::Thread::Semaphore::GetCount() const
	{
		return (int)mSemaphoreData.mnCount;
	}


#endif // EA_PLATFORM_ANDROID

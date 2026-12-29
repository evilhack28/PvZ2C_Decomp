//
//  IAsyncNetworkTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/AutoCrit.h"
#include "SexyAppFramework/ResumeRequestInfo.h"

namespace Sexy
{

extern int NUM_ASYNC_WRITE_BYTES_TO_FILE_AT_TASK;

// one array in the game: a single __cxa_atexit, and every ctor indexes it from the same base
static std::string sAsyncTaskNames[] =
{
	"AsyncCreateFileOfSizeTask",
	"AsyncWriteBytesToFileAtTask",
	"AsyncFinalizeResumeRequestTask",
	"AsyncResumeRequestErrorTask",
	"AsyncRemakeRequestTask",
	"AsyncDeletePartialFilesTask",
	"AsyncQueueCompletedSuccessfullyTask",
};

/////////////// Lifecycle ///////////////

IAsyncNetworkTask::IAsyncNetworkTask()
{
	mState = State_NotStarted;
	mParentQueue = NULL;
	mTaskName = "";
}

IAsyncNetworkTask::~IAsyncNetworkTask()
{
}

AsyncCreateFileOfSizeTask::AsyncCreateFileOfSizeTask(ResumableRequestInfo* const theRequestInfo, NetworkServiceListener* const theNSL, const void* theContext, const std::string& theFilePath, const unsigned long theDataLen)
	: mResumableRequestInfo(theRequestInfo), mNSL(theNSL), mContext(theContext), mFilePath(theFilePath), mDataLen(theDataLen)
{
	mTaskName = sAsyncTaskNames[0];
}

AsyncWriteBytesToFileAtTask::AsyncWriteBytesToFileAtTask(ResumableRequestInfo* const theRequestInfo, NetworkServiceListener* const theNSL, const void* theContext, const std::string& theFilePath, Buffer* theBuffer)
	: mResumableRequestInfo(theRequestInfo), mNSL(theNSL), mContext(theContext), mFilePath(theFilePath), mBuffer(theBuffer)
{
	mResumableRequestInfo->SetIsBufferWriting(theBuffer, true);
	mTaskName = sAsyncTaskNames[1];
	NUM_ASYNC_WRITE_BYTES_TO_FILE_AT_TASK++;
}

AsyncFinalizeResumeRequestTask::AsyncFinalizeResumeRequestTask(NetworkServiceManager* const theNSM, ResumableRequestInfo* const theRequestInfo, NetworkServiceListener* const theNSL, const void* theContext)
	: mNSM(theNSM), mResumableRequestInfo(theRequestInfo), mNSL(theNSL), mContext(theContext)
{
	mTaskName = sAsyncTaskNames[2];
}

AsyncResumeRequestErrorTask::AsyncResumeRequestErrorTask(ResumableRequestInfo* inResumableRequestInfo, NetworkServiceListener* const theNSL, const void* theContext, const int inErrorNumEnum)
	: mResumableRequestInfo(inResumableRequestInfo), mNSL(theNSL), mContext(theContext), mErrorID(inErrorNumEnum)
{
	mTaskName = sAsyncTaskNames[3];
}

AsyncRemakeRequestTask::AsyncRemakeRequestTask(ResumableRequestInfo* const theRequestInfoToDelete, NetworkServiceListener* const theNSL, const void* theContext)
	: mResumableRequestInfoToDelete(theRequestInfoToDelete), mNSL(theNSL), mContext(theContext)
{
	mTaskName = sAsyncTaskNames[4];
}

AsyncDeletePartialFilesTask::AsyncDeletePartialFilesTask(ResumableRequestInfo* const theRequestInfo)
	: mResumableRequestInfo(theRequestInfo)
{
	mTaskName = sAsyncTaskNames[5];
}

AsyncQueueCompletedSuccessfullyTask::AsyncQueueCompletedSuccessfullyTask(ResumableRequestInfo* theRequestInfoToDelete, NetworkServiceListener* const theNSL, const void* theContext)
	: mNSL(theNSL), mResumableRequestInfoToDelete(theRequestInfoToDelete), mContext(theContext)
{
	mTaskName = sAsyncTaskNames[6];
}

/////////////// Accessors ///////////////

std::string IAsyncNetworkTask::GetName()
{
	return mTaskName;
}

IAsyncNetworkTask::State IAsyncNetworkTask::GetState() const
{
	AutoCrit aCrit(mLock);
	return mState;
}

void IAsyncNetworkTask::SetParentQueue(AsyncTaskQueue* theParentQueue)
{
	AutoCrit aCrit(mLock);
	mParentQueue = theParentQueue;
}

bool IAsyncNetworkTask::IsErrorReportingTask() const
{
	return false;
}

bool IAsyncNetworkTask::IsQueueSuccessTask() const
{
	return false;
}

std::string IAsyncNetworkTask::getParentQueueName() const
{
	AutoCrit aCrit(mLock);
	if (mParentQueue == NULL)
		return "<no parent queue>";
	return mParentQueue->GetName();
}

/////////////// Task ///////////////

void IAsyncNetworkTask::Run()
{
	setState(State_Running);
	RunImpl();
	if (GetState() != State_ErrorComplete)
		setState(State_SuccessComplete);
	if (IsQueueSuccessTask() || IsErrorReportingTask())
		mParentQueue->QueueFinished();
}

void IAsyncNetworkTask::SetPendingRunState()
{
	setState(State_PendingRun);
}

void IAsyncNetworkTask::notifyTaskError(IAsyncNetworkTask* inErrorTask)
{
	setState(State_ErrorComplete);
	if (inErrorTask)
		mParentQueue->AddErrorTask(inErrorTask);
}

void IAsyncNetworkTask::setState(State inNewState)
{
	AutoCrit aCrit(mLock);
	mState = inNewState;
}

void AsyncTaskQueue::NotifyPendingTasksOfError()
{
	while (!mTasks.empty())
	{
		IAsyncNetworkTask* aTask = mTasks.front();
		if (aTask->IsErrorReportingTask())
			break;
		aTask->OnPriorTaskError();
		RemoveTask();
	}
}

}

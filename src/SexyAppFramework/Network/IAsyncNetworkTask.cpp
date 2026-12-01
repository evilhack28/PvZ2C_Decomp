//
//  IAsyncNetworkTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/AutoCrit.h"

namespace Sexy
{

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

}

//
//  AsyncTaskQueue.cpp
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

AsyncTaskQueue::AsyncTaskQueue(const std::string& theQueueName) :
	mHasPendingErrorTask(false)
{
	mTaskName = theQueueName;
	setState(State_Running);
}

AsyncTaskQueue::~AsyncTaskQueue()
{
}

/////////////// Accessors ///////////////

bool AsyncTaskQueue::IsQueueEmpty() const
{
	if (GetState() == State_ErrorComplete || GetState() == State_SuccessComplete)
		return true;
	return mTasks.empty();
}

const std::queue<IAsyncNetworkTask*>& AsyncTaskQueue::GetTasks() const
{
	return mTasks;
}

std::queue<IAsyncNetworkTask*>& AsyncTaskQueue::GetTasks()
{
	return mTasks;
}

bool AsyncTaskQueue::IsMainThreadTask()
{
	return true;
}

bool AsyncTaskQueue::HasPendingErrorTask() const
{
	AutoCrit aCrit(mLock);
	return mHasPendingErrorTask;
}

IAsyncNetworkTask* AsyncTaskQueue::GetPendingErrorTask()
{
	return mTasks.front();
}

/////////////// Tasks ///////////////

void AsyncTaskQueue::RemoveTask()
{
	delete mTasks.front();
	mTasks.pop();
}

void AsyncTaskQueue::RemoveCompletedTasks()
{
	while (!mTasks.empty())
	{
		State aState = mTasks.front()->GetState();
		if (aState != State_SuccessComplete && aState != State_ErrorComplete)
			break;
		RemoveTask();
	}
}

void AsyncTaskQueue::QueueFinished()
{
	setState(HasPendingErrorTask() ? State_ErrorComplete : State_SuccessComplete);
}

void AsyncTaskQueue::Clear()
{
	addPendingTasks();
	while (!mTasks.empty())
		RemoveTask();
}

IAsyncNetworkTask* AsyncTaskQueue::GetNextTask()
{
	if (mTasks.empty() || GetState() == State_ErrorComplete || GetState() == State_SuccessComplete)
		return NULL;

	IAsyncNetworkTask* aTask = mTasks.front();
	if (aTask->GetState() == State_NotStarted)
		return aTask;
	return NULL;
}

void AsyncTaskQueue::RunImpl()
{
}

void AsyncTaskQueue::Update()
{
	addPendingTasks();
}

void AsyncTaskQueue::AddTask(IAsyncNetworkTask* inTask)
{
	inTask->SetParentQueue(this);
	AutoCrit aCrit(mLock);
	mPendingTaskAdds.push(inTask);
}

void AsyncTaskQueue::AddErrorTask(IAsyncNetworkTask* inErrorTask)
{
	inErrorTask->SetParentQueue(this);
	AutoCrit aCrit(mLock);
	mPendingTaskAdds.push(inErrorTask);
	mHasPendingErrorTask = true;
}

void AsyncTaskQueue::addPendingTasks()
{
	AutoCrit aCrit(mLock);
	while (!mPendingTaskAdds.empty())
	{
		mTasks.push(mPendingTaskAdds.front());
		mPendingTaskAdds.pop();
	}
}

}

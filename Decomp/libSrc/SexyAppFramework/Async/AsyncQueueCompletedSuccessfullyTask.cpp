//
//  AsyncQueueCompletedSuccessfullyTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/NetworkServiceManager.h"
#include "SexyAppFramework/ResumeRequestInfo.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

AsyncQueueCompletedSuccessfullyTask::~AsyncQueueCompletedSuccessfullyTask()
{
}

/////////////// Task ///////////////

bool AsyncQueueCompletedSuccessfullyTask::IsQueueSuccessTask() const
{
	return true;
}

void AsyncQueueCompletedSuccessfullyTask::RunImpl()
{
	mNSL->ServiceResumableRequestCompleted(mResumableRequestInfoToDelete->GetTargetFilePath(), mContext);
	delete mResumableRequestInfoToDelete;
	mResumableRequestInfoToDelete = NULL;
}

void AsyncQueueCompletedSuccessfullyTask::OnPriorTaskError()
{
	delete mResumableRequestInfoToDelete;
	mResumableRequestInfoToDelete = NULL;
}

}

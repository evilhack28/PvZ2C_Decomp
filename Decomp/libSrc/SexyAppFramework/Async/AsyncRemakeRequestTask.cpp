//
//  AsyncRemakeRequestTask.cpp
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

AsyncRemakeRequestTask::~AsyncRemakeRequestTask()
{
}

/////////////// Task ///////////////

bool AsyncRemakeRequestTask::IsQueueSuccessTask() const
{
	return true;
}

void AsyncRemakeRequestTask::RunImpl()
{
	NetworkServiceManager* aNSM = NetworkServiceManager::TryDefaultNetworkServiceManager();
	if (aNSM)
		mResumableRequestInfoToDelete->RemakeRequest(aNSM, mNSL, mContext);
	delete mResumableRequestInfoToDelete;
	mResumableRequestInfoToDelete = NULL;
}

void AsyncRemakeRequestTask::OnPriorTaskError()
{
	delete mResumableRequestInfoToDelete;
	mResumableRequestInfoToDelete = NULL;
}

}

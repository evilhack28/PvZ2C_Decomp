//
//  AsyncFinalizeResumeRequestTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/NetworkServiceManager.h"
#include "SexyAppFramework/ResumeRequestInfo.h"
#include "SexyAppFramework/SexyAppBase.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

AsyncFinalizeResumeRequestTask::~AsyncFinalizeResumeRequestTask()
{
}

/////////////// Task ///////////////

void AsyncFinalizeResumeRequestTask::RunImpl()
{
	if (gSexyAppBase->RenameFile(ResumableRequestInfo::GetResumeCachedFolder() + mResumableRequestInfo->GetCachedFileName(), mResumableRequestInfo->GetTargetFilePath()))
		mResumableRequestInfo->DeletePartialFiles();
	else
	{
		AsyncResumeRequestErrorTask* aErrorTask = new AsyncResumeRequestErrorTask(mResumableRequestInfo, mNSL, mContext, NetworkServiceListener::ErrorNum_FailedToCopyFile);
		notifyTaskError(aErrorTask);
	}
}

}

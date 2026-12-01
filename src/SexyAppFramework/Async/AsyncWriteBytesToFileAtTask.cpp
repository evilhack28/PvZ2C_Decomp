//
//  AsyncWriteBytesToFileAtTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/Buffer.h"
#include "SexyAppFramework/NetworkServiceManager.h"
#include "SexyAppFramework/ResumeRequestInfo.h"
#include "SexyAppFramework/SexyAppBase.h"

namespace Sexy
{

extern int NUM_ASYNC_WRITE_BYTES_TO_FILE_AT_TASK;

/////////////// Lifecycle ///////////////

AsyncWriteBytesToFileAtTask::~AsyncWriteBytesToFileAtTask()
{
	NUM_ASYNC_WRITE_BYTES_TO_FILE_AT_TASK--;
}

/////////////// Task ///////////////

void AsyncWriteBytesToFileAtTask::RunImpl()
{
	if (!gSexyAppBase->WriteBytesToFileAt(mFilePath, mBuffer->GetDataPtr(), mBuffer->GetDataLen(), mResumableRequestInfo->GetPos()))
	{
		mResumableRequestInfo->DeletePartialFiles();
		AsyncResumeRequestErrorTask* aErrorTask = new AsyncResumeRequestErrorTask(mResumableRequestInfo, mNSL, mContext, NetworkServiceListener::ErrorNum_CouldNotWriteToFile);
		notifyTaskError(aErrorTask);
	}
	else
	{
		mResumableRequestInfo->IncrPos(mBuffer->GetDataLen());
		mResumableRequestInfo->SaveResumeRequestData();
		mBuffer->Clear();
	}
	mResumableRequestInfo->SetIsBufferWriting(mBuffer, false);
}

}

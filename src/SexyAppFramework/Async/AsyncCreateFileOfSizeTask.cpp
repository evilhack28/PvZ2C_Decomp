//
//  AsyncCreateFileOfSizeTask.cpp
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

static std::string sAsyncCreateFileOfSizeTaskName("AsyncCreateFileOfSizeTask");

/////////////// Lifecycle ///////////////

AsyncCreateFileOfSizeTask::AsyncCreateFileOfSizeTask(ResumableRequestInfo* const theRequestInfo, NetworkServiceListener* const theNSL, const void* theContext, const std::string& theFilePath, const unsigned long theDataLen)
	: mResumableRequestInfo(theRequestInfo), mNSL(theNSL), mContext(theContext), mFilePath(theFilePath), mDataLen(theDataLen)
{
	mTaskName = sAsyncCreateFileOfSizeTaskName;
}

AsyncCreateFileOfSizeTask::~AsyncCreateFileOfSizeTask()
{
}

/////////////// Task ///////////////

void AsyncCreateFileOfSizeTask::RunImpl()
{
	if (!gSexyAppBase->CreateFileOfSize(mFilePath, mDataLen))
	{
		mResumableRequestInfo->DeletePartialFiles();
		AsyncResumeRequestErrorTask* aErrorTask = new AsyncResumeRequestErrorTask(mResumableRequestInfo, mNSL, mContext, NetworkServiceListener::ErrorNum_CouldNotCreateFile);
		notifyTaskError(aErrorTask);
	}
}

}

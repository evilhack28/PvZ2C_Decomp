//
//  AsyncDeletePartialFilesTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/ResumeRequestInfo.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

AsyncDeletePartialFilesTask::~AsyncDeletePartialFilesTask()
{
}

/////////////// Task ///////////////

void AsyncDeletePartialFilesTask::RunImpl()
{
	mResumableRequestInfo->DeletePartialFiles();
}

}

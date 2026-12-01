//
//  AsyncResumeRequestErrorTask.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/NetworkServiceManager.h"
#include "SexyAppFramework/ResumeRequestInfo.h"
#include "SexyAppFramework/StructuredData.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

AsyncResumeRequestErrorTask::~AsyncResumeRequestErrorTask()
{
}

/////////////// Task ///////////////

bool AsyncResumeRequestErrorTask::IsErrorReportingTask() const
{
	return true;
}

void AsyncResumeRequestErrorTask::RunImpl()
{
	std::string aErrorStr = "ResumeRequestError: ";
	StructuredData aData;
	aData.Clear();
	aData.BeginObject();
	aData.AddInteger("errorID", mErrorID);
	aData.AddString("error", mNSL->ToString((NetworkServiceListener::ErrorNum)mErrorID).c_str());
	aData.EndObject();

	delete mResumableRequestInfo->TakeResumableInfoAndMarkForCancellation(false);
	mNSL->ServiceRequestFailed(&aData, mContext);
}

}

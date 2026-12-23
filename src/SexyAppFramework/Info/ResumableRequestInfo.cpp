//
//  ResumableRequestInfo.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/ResumeRequestInfo.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IFileDriver.h"
#include "SexyAppFramework/AsyncTaskManager.h"
#include "SexyAppFramework/NetworkServiceManager.h"
#include "SexyAppFramework/Crypt/md5.h"
#include <sstream>

using namespace Sexy;

/////////////// Paths ///////////////

const std::string ResumableRequestInfo::GetResumeCachedFolder()
{
	std::string folder;
	if (gSexyAppBase->mResumeCachedFolder.size() != 0)
		folder = gSexyAppBase->mResumeCachedFolder + "resumableDownload/cacheArea/";
	else
		folder = gSexyAppBase->mFileDriver->GetDataPath(IFileDriver::PathType_NoBackup) + "resumableDownload/cacheArea/";
	return folder;
}

/////////////// Accessors ///////////////

int ResumableRequestInfo::GetPos()
{
	AutoCrit aCrit(mLock);
	return mPos;
}

void ResumableRequestInfo::IncrPos(int inDelta)
{
	AutoCrit aCrit(mLock);
	mPos += inDelta;
}

void ResumableRequestInfo::ClearPos()
{
	AutoCrit aCrit(mLock);
	mPos = 0;
}

std::string ResumableRequestInfo::GetTargetFilePath() const
{
	AutoCrit aCrit(mLock);
	return mTargetFilePath;
}

std::string ResumableRequestInfo::GetCachedFileName() const
{
	AutoCrit aCrit(mLock);
	return mCachedFileName;
}

std::string ResumableRequestInfo::getQueueName() const
{
	AutoCrit aCrit(mLock);
	return mQueueName;
}

std::string ResumableRequestInfo::getLastModifiedTimeStamp() const
{
	AutoCrit aCrit(mLock);
	return mLastModifiedTimeStamp;
}

void ResumableRequestInfo::setLastModifiedTimeStamp(const std::string& inLastModifiedTimestamp)
{
	AutoCrit aCrit(mLock);
	mLastModifiedTimeStamp = inLastModifiedTimestamp;
}

NetworkServiceRequest* ResumableRequestInfo::getParentRequest() const
{
	AutoCrit aCrit(mLock);
	return mParentRequest;
}

void ResumableRequestInfo::SetParentRequest(NetworkServiceRequest* inParentRequest)
{
	AutoCrit aCrit(mLock);
	mParentRequest = inParentRequest;
	if (inParentRequest)
		mRequestId = inParentRequest->requestId;
}

bool ResumableRequestInfo::IsQueueEmpty() const
{
	return AsyncTaskManager::DefaultAsyncTaskManager()->IsQueueEmpty(getQueueName());
}

/////////////// Buffers ///////////////

bool ResumableRequestInfo::IsBufferWriting(const Buffer* inBuffer)
{
	AutoCrit aCrit(mLock);
	bool isWriting = false;
	if (mBuffer1 == inBuffer)
		isWriting = mIsWritingBuffer1;
	else if (mBuffer2 == inBuffer)
		isWriting = mIsWritingBuffer2;
	return isWriting;
}

void ResumableRequestInfo::SetIsBufferWriting(const Buffer* inBuffer, bool inIsWriting)
{
	AutoCrit aCrit(mLock);
	if (mBuffer1 == inBuffer)
		mIsWritingBuffer1 = inIsWriting;
	else if (mBuffer2 == inBuffer)
		mIsWritingBuffer2 = inIsWriting;
}

bool ResumableRequestInfo::SwapBuffers()
{
	mCurrBuffer = (mCurrBuffer == mBuffer1) ? mBuffer2 : mBuffer1;
	if (IsBufferWriting(mCurrBuffer))
	{
		mCurrBuffer = NULL;
		return false;
	}
	return true;
}

/////////////// Requests ///////////////

bool ResumableRequestInfo::IsValidResumableDownloadHttpStatus(int inHttpStatusCode)
{
	return inHttpStatusCode == 200 || inHttpStatusCode == 203 || inHttpStatusCode == 206;
}

void ResumableRequestInfo::RemakeRequest(NetworkServiceManager* inNetworkManager, NetworkServiceListener* inListener, const void* inContext)
{
	inNetworkManager->MakeRequest(&mRequestParams, mRequestId, inListener, inContext);
}

/////////////// Lifecycle ///////////////

ResumableRequestInfo::ResumableRequestInfo(const StructuredData& inHttpRequestData, uint32 inDiskBufferSize, const std::string& inTargetFilePath, int inResumePosm, bool inUseIfRangeHeader)
	: mRequestParams(inHttpRequestData)
	, mUseIfRangeHeader(inUseIfRangeHeader)
	, mLength(-1)
	, mTotalBytesRecieved(0)
	, mDiskBufferSize(inDiskBufferSize)
	, mBuffer1(NULL)
	, mBuffer2(NULL)
	, mCurrBuffer(NULL)
	, mPos(inResumePosm)
	, mTargetFilePath(inTargetFilePath)
	, mCachedFileName("")
	, mLastModifiedTimeStamp("")
	, mIsWritingBuffer1(false)
	, mIsWritingBuffer2(false)
{
	MkDir(GetResumeCachedFolder());
}

ResumableRequestInfo::~ResumableRequestInfo()
{
	delete mBuffer1;
	delete mBuffer2;
	mBuffer1 = NULL;
	mBuffer2 = NULL;
	mCurrBuffer = NULL;
	mRequestParams.Clear();
}

void ResumableRequestInfo::AllocateBuffers(unsigned long bufferSize)
{
	mBuffer1 = new Buffer();
	mBuffer2 = new Buffer();
	mBuffer1->Reserve(bufferSize);
	mBuffer2->Reserve(bufferSize);
	mCurrBuffer = mBuffer1;
}

void ResumableRequestInfo::MarkQueueForDelete()
{
	AsyncTaskQueue* queue = AsyncTaskManager::DefaultAsyncTaskManager()->GetQueueByName(getQueueName());
	if (queue->GetState() != IAsyncNetworkTask::State_ErrorComplete && queue->GetState() != IAsyncNetworkTask::State_SuccessComplete)
		queue->QueueFinished();
}

ResumableRequestInfo* ResumableRequestInfo::TakeResumableInfoAndMarkForCancellation(bool inShouldNotifyListenerOnCancel)
{
	AutoCrit aCrit(mLock);
	ResumableRequestInfo* info = NULL;
	if (mParentRequest)
		info = mParentRequest->TakeResumableInfoAndMarkForCancellation(inShouldNotifyListenerOnCancel);
	return info;
}

/////////////// Notifications ///////////////

void ResumableRequestInfo::DispatchProgressNotification(NetworkServiceListener* inListener, const void* inContext)
{
	inListener->ServiceProgressUpdate(mTotalBytesRecieved, mLength, inContext);
}

/////////////// Errors ///////////////

void ResumableRequestInfo::ResumeRequestError(NetworkServiceListener* nsl, const void* context, const int inErrorNumEnum)
{
	std::string errorString("ResumeRequestError: ");
	StructuredData errorData;
	errorData.Clear();
	errorData.BeginObject();
	errorData.AddInteger("errorID", inErrorNumEnum);
	errorData.AddString("error", nsl->ToString((NetworkServiceListener::ErrorNum)inErrorNumEnum).c_str());
	errorData.EndObject();
	nsl->ServiceRequestFailed(&errorData, context);
}

/////////////// Resume files ///////////////

bool ResumableRequestInfo::SaveResumeRequestData()
{
	std::string infoFilePath = GetResumeCachedFolder() + GetCachedFileName() + ".txt";
	std::string fixedPath = gSexyAppBase->mFileDriver->FixPath(infoFilePath);
	bool saved = false;
	FILE* fp = fopen(fixedPath.c_str(), "w+b");
	if (fp)
	{
		saved = true;
		fprintf(fp, "%u\n", GetPos());
		fprintf(fp, "%s\n", getLastModifiedTimeStamp().c_str());
		fclose(fp);
	}
	return saved;
}

bool ResumableRequestInfo::ReadResumeFile(const std::string& requestInfoFilename, int& fileResumePos, std::string& fileLastModified)
{
	IFileDriver* fileDriver = gSexyAppBase->mFileDriver;
	std::string fixedPath = fileDriver->FixPath(requestInfoFilename);
	if (!fileDriver->FileExists(fixedPath, NULL))
		return false;
	FILE* fp = fopen(fixedPath.c_str(), "rb");
	if (!fp)
		return false;
	unsigned int resumePos;
	if (fscanf(fp, "%u", &resumePos) != 1)
	{
		fclose(fp);
		return false;
	}
	fgetc(fp);
	char buffer[64];
	if (!fgets(buffer, 64, fp))
	{
		fclose(fp);
		return false;
	}
	fileResumePos = resumePos;
	fileLastModified = buffer;
	fileLastModified.erase(fileLastModified.size() - 1);
	fclose(fp);
	return true;
}

bool ResumableRequestInfo::DeletePartialFiles()
{
	bool success = true;
	success = gSexyAppBase->EraseFile(GetResumeCachedFolder() + GetCachedFileName()) && success;
	success = gSexyAppBase->EraseFile(GetResumeCachedFolder() + GetCachedFileName() + ".txt") && success;
	return success;
}

bool ResumableRequestInfo::FinalizeResumeRequest(NetworkServiceListener* nsl, const void* context)
{
	gSexyAppBase->mFileDriver->DeleteFile(GetTargetFilePath());
	MkDir(GetFileDir(GetTargetFilePath(), false));
	bool renamed = gSexyAppBase->RenameFile(GetResumeCachedFolder() + GetCachedFileName(), GetTargetFilePath());
	if (renamed)
		DeletePartialFiles();
	else
		ResumeRequestError(nsl, context, NetworkServiceListener::ErrorNum_FailedToCopyFile);
	return renamed;
}

/////////////// Http ///////////////

void ResumableRequestInfo::Prepare(NetworkServiceManager* inNetworkManager, const std::string& inUrl)
{
	NetworkServiceRequest* request = getParentRequest();
	std::string fileName = GetFileName(GetTargetFilePath(), true);
	if (GetTargetFilePath().empty() || fileName.empty() || !gSexyAppBase->mFileDriver->IsDataPathValid(GetTargetFilePath()))
	{
		ResumeRequestError(request->listener, request->context, NetworkServiceListener::ErrorNum_BadTargetFilePath);
		request->MarkForCancellation(false);
		return;
	}
	mCachedFileName = "partial_" + fileName + "_" + GetMD5(inUrl);
	AsyncTaskManager* taskManager = AsyncTaskManager::DefaultAsyncTaskManager();
	for (uint i = 0; ; i++)
	{
		std::stringstream queueName;
		queueName << mCachedFileName << "_" << i;
		mQueueName = queueName.str();
		if (!taskManager->GetQueueByName(mQueueName))
		{
			taskManager->CreateQueue(mQueueName);
			break;
		}
	}
	bool resuming = false;
	if (GetPos() != -1)
	{
		std::string cachedFilePath = GetResumeCachedFolder() + GetCachedFileName();
		if (gSexyAppBase->FileExists(cachedFilePath))
		{
			uint64 fileSize = gSexyAppBase->mFileDriver->GetFileSize(cachedFilePath);
			mLength = fileSize;
			std::string requestInfoFilename = cachedFilePath + ".txt";
			int fileResumePos = 0;
			std::string fileLastModified = "";
			bool read = ReadResumeFile(requestInfoFilename, fileResumePos, fileLastModified);
			if (read && fileResumePos > 0 && fileSize >= fileResumePos)
			{
				if (fileSize == fileResumePos)
				{
					taskManager->AddTaskToQueue(new AsyncFinalizeResumeRequestTask(inNetworkManager, this, request->listener, request->context), getQueueName());
					taskManager->AddTaskToQueue(new AsyncQueueCompletedSuccessfullyTask(request->TakeResumableInfoAndMarkForCancellation(false), request->listener, request->context), getQueueName());
				}
				else
				{
					ClearPos();
					IncrPos(fileResumePos);
					setLastModifiedTimeStamp(fileLastModified);
					std::stringstream range;
					range << "bytes=" << GetPos() << "-";
					request->httpTransaction->SetRequestHeader("Range", range.str());
					if (mUseIfRangeHeader)
						request->httpTransaction->SetRequestHeader("If-Range", getLastModifiedTimeStamp());
				}
				resuming = true;
			}
		}
	}
	if (!resuming)
	{
		DeletePartialFiles();
		ClearPos();
	}
}

void ResumableRequestInfo::HandleReceivedResponse(NetworkServiceListener* listener, const void* context, std::string& RH_contentRange, std::string& RH_lastModified, int statusCode, int responseLength)
{
	AllocateBuffers(mDiskBufferSize);
	if (RH_contentRange.empty())
	{
		if (statusCode == 200)
			DeletePartialFiles();
		setLastModifiedTimeStamp(RH_lastModified);
		mLength = responseLength;
		ClearPos();
		mTotalBytesRecieved = 0;
		AsyncCreateFileOfSizeTask* task = new AsyncCreateFileOfSizeTask(this, listener, context, GetResumeCachedFolder() + GetCachedFileName(), mLength);
		AsyncTaskManager::DefaultAsyncTaskManager()->AddTaskToQueue(task, getQueueName());
		mCurrBuffer = mBuffer1;
	}
	else
	{
		mTotalBytesRecieved = GetPos();
	}
}

void ResumableRequestInfo::HandleReceivedData(void* data, size_t dataLength)
{
	NetworkServiceRequest* request = getParentRequest();
	if (request)
	{
		int dataLen = mCurrBuffer->GetDataLen();
		Buffer* buffer = mCurrBuffer;
		if ((int)buffer->mData.capacity() - dataLen < dataLength)
		{
			AsyncWriteBytesToFileAtTask* writeTask = new AsyncWriteBytesToFileAtTask(this, request->listener, request->context, GetResumeCachedFolder() + GetCachedFileName(), mCurrBuffer);
			AsyncTaskManager::DefaultAsyncTaskManager()->AddTaskToQueue(writeTask, getQueueName());
			if (!SwapBuffers())
			{
				AsyncRemakeRequestTask* remakeTask = new AsyncRemakeRequestTask(request->TakeResumableInfoAndMarkForCancellation(false), request->listener, request->context);
				AsyncTaskManager::DefaultAsyncTaskManager()->AddTaskToQueue(remakeTask, getQueueName());
				return;
			}
			buffer = mCurrBuffer;
		}
		mTotalBytesRecieved += dataLength;
		buffer->WriteBytes((const uchar*)data, dataLength);
	}
}

bool ResumableRequestInfo::HandleHttpComplete(NetworkServiceManager* inNetworkManager)
{
	NetworkServiceRequest* request = getParentRequest();
	if (!request)
		return true;
	mCurrBuffer->GetDataLen();
	if (mLength != mTotalBytesRecieved)
		return false;
	if (mCurrBuffer->GetDataLen() > 0)
	{
		AsyncWriteBytesToFileAtTask* writeTask = new AsyncWriteBytesToFileAtTask(this, request->listener, request->context, GetResumeCachedFolder() + GetCachedFileName(), mCurrBuffer);
		AsyncTaskManager::DefaultAsyncTaskManager()->AddTaskToQueue(writeTask, getQueueName());
	}
	AsyncFinalizeResumeRequestTask* finalizeTask = new AsyncFinalizeResumeRequestTask(inNetworkManager, this, request->listener, request->context);
	AsyncTaskManager::DefaultAsyncTaskManager()->AddTaskToQueue(finalizeTask, getQueueName());
	AsyncQueueCompletedSuccessfullyTask* completedTask = new AsyncQueueCompletedSuccessfullyTask(request->TakeResumableInfoAndMarkForCancellation(false), request->listener, request->context);
	AsyncTaskManager::DefaultAsyncTaskManager()->AddTaskToQueue(completedTask, getQueueName());
	return true;
}

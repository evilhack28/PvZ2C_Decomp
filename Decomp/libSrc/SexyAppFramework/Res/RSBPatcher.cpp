//
//  RSBPatcher.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-05.
//
#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/ResStreamsManager.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IFileDriver.h"
#include "SexyAppFramework/SexyThread.h"
#include "SexyAppFramework/AlignUtils.h"
#include "SexyAppFramework/Endian.h"
#include "open_vcdiff/google/vcdecoder.h"

using namespace Sexy;

void calcBufferContentsMd5Digest(uint8* inData, uint32 inByteCount, uint8* outDigest);
bool IsGpuDataCompressed(const uint8* inData, bool inDoSwap);
uint8* DecompressResGroupGpuData(uint8* inData, bool inDoSwap, uint32& ioByteCount);
uint8* CompressResGroupGpuData(uint8* inData, bool inDoSwap, uint32& ioByteCount);


// Buffered sequential reader over an IFile opened with CreateFileDirect.
class FileWrapper
{
public:
    FileWrapper(SexyAppBase* inApp, std::string inFilePath, uint32 inBufferSize);
    virtual ~FileWrapper();

    uint32 Read(uint8* outData, uint64 inByteCount);

    IFile* mFile;
    uint64 mFileSize;
    uint64 mFilePos;
    uint8* mBuffer;
    uint8* mAlignedBuffer;
    uint64 mBufferSize;
    uint64 mBufferedByteCount;
};


/////////////// Lifecycle ///////////////

RSBPatcher::RSBPatcher(SexyAppBase* inApp, IRSBPatcherListener* inListener, void* inListenerContext)
{
    Init(inApp, inListener, inListenerContext);
}

RSBPatcher::RSBPatcher(SexyAppBase* inApp)
{
    Init(inApp, NULL, NULL);
}

void RSBPatcher::Init(SexyAppBase* inApp, IRSBPatcherListener* inListener, void* inListenerContext)
{
    mApp = inApp;
    mListener = inListener;
    mListenerContext = inListenerContext;
    mStatus = Status_Invalid;
    mHaveProcessedFirstUpdateSinceStart = false;
    mIsPatchRunning = false;
    mTargetRsbBytesProcessed = 0;
    mTotalTargetRsbByteCount = 100000;
}


/////////////// Status ///////////////

RSBPatcher::Status RSBPatcher::GetStatus() const
{
    AutoCrit aCrit(mCritSect);
    return mStatus;
}

void RSBPatcher::SetStatus(Status inStatus)
{
    AutoCrit aCrit(mCritSect);
    mStatus = inStatus;
}

RSBPatcher::ErrorReason RSBPatcher::GetErrorReason() const
{
    AutoCrit aCrit(mCritSect);
    return mErrorReason;
}

void RSBPatcher::SetErrorReason(ErrorReason inReason)
{
    AutoCrit aCrit(mCritSect);
    mErrorReason = inReason;
}

bool RSBPatcher::IsCancelRequested()
{
    return GetStatus() == Status_Canceling;
}

void RSBPatcher::Cancel()
{
    SetStatus(Status_Canceling);
}

bool RSBPatcher::IsFinished() const
{
    return !mIsPatchRunning;
}

float RSBPatcher::GetProgress() const
{
    AutoCrit aCrit(mCritSect);
    return (float)((double)mTargetRsbBytesProcessed / (double)mTotalTargetRsbByteCount);
}

void RSBPatcher::IncrementTargetRsbBytesProcessed(uint64 inDeltaByteCount)
{
    AutoCrit aCrit(mCritSect);
    mTargetRsbBytesProcessed += inDeltaByteCount;
    if (mTargetRsbBytesProcessed > mTotalTargetRsbByteCount)
        mTargetRsbBytesProcessed = mTotalTargetRsbByteCount;
}


/////////////// Patching ///////////////

void RSBPatcher::Start(const std::string& inBaseRsbFilePath, const std::string& inRsbPatchFilePath, const std::string& inPatchedRsbFilePath)
{
    mBaseRsbFilePath = inBaseRsbFilePath;
    mRsbPatchFilePath = inRsbPatchFilePath;
    mPatchedRsbFilePath = inPatchedRsbFilePath;
    SetStatus(Status_Patching);
    mHaveProcessedFirstUpdateSinceStart = false;
    mTargetRsbBytesProcessed = 0;
    mIsPatchRunning = true;
    mTotalTargetRsbByteCount = 100000;
    LaunchThread(SynchroniousRSBPatchThreadProc, this, STP_NORMAL);
}

void RSBPatcher::Update()
{
    if (!mIsPatchRunning)
        return;

    Status aStatus = GetStatus();
    if (!mHaveProcessedFirstUpdateSinceStart)
    {
        mHaveProcessedFirstUpdateSinceStart = true;
        if (aStatus != Status_Error)
            mListener->PatchStarted(this, mListenerContext);
    }

    switch (aStatus)
    {
    case Status_Error:
        mIsPatchRunning = false;
        mListener->PatchError(this, mListenerContext);
        break;
    case Status_Canceled:
        mIsPatchRunning = false;
        mListener->PatchCanceled(this, mListenerContext);
        break;
    case Status_Complete:
        mIsPatchRunning = false;
        mListener->PatchComplete(this, mListenerContext);
        break;
    }
}

void RSBPatcher::SynchroniousRSBPatchThreadProc(void* inContext)
{
    ((RSBPatcher*)inContext)->SynchroniousRSBPatch();
}

void RSBPatcher::SynchroniousRSBPatch()
{
    bool aSucceeded = ApplyPatch(mBaseRsbFilePath, mRsbPatchFilePath, mPatchedRsbFilePath);
    if (IsCancelRequested())
        SetStatus(Status_Canceled);
    else if (!aSucceeded)
        SetStatus(Status_Error);
    else
        SetStatus(Status_Complete);
}

bool RSBPatcher::ApplyPatch(const std::string& inBaseRsbFilePath, const std::string& inRsbPatchFilePath, const std::string& inPatchedRsbFilePath)
{
    bool aSucceeded = ApplyPatchHelper(inBaseRsbFilePath, inRsbPatchFilePath, inPatchedRsbFilePath);
    if (!aSucceeded && mApp->mFileDriver->FileExists(inPatchedRsbFilePath))
        mApp->mFileDriver->DeleteFile(inPatchedRsbFilePath);
    return aSucceeded;
}


bool RSBPatcher::ApplyPatchHelper(const std::string& inBaseRsbFilePath, const std::string& inRsbPatchFilePath, const std::string& inPatchedRsbFilePath)
{
    SetErrorReason(ErrorReason_NoError);
    ResStreamsUnpacker aBaseRsb(mApp);
    if (!aBaseRsb.Init(inBaseRsbFilePath))
    {
        SetErrorReason(ErrorReason_BaseRsbReadFailure);
        return false;
    }
    if (IsCancelRequested())
        return false;

    FileWrapper aPatchFile(mApp, inRsbPatchFilePath, 0x10000);
    RSBPatchHeader aHeader;
    if (aPatchFile.Read((uint8*)&aHeader, sizeof(aHeader)) == -1)
    {
        SetErrorReason(ErrorReason_PatchReadFailure);
        return false;
    }
    if (IsCancelRequested())
        return false;

    bool aDoSwap = aBaseRsb.RsbHasSwappedBytes();
    aHeader.magic = ByteSwapUINT32(aHeader.magic, aDoSwap);
    aHeader.major_version = ByteSwapUINT32(aHeader.major_version, aDoSwap);
    aHeader.minor_version = ByteSwapUINT32(aHeader.minor_version, aDoSwap);
    aHeader.target_rsb_size = ByteSwapUINT64(aHeader.target_rsb_size, aDoSwap);
    aHeader.common_diff_size = ByteSwapUINT32(aHeader.common_diff_size, aDoSwap);
    aHeader.group_count = ByteSwapUINT32(aHeader.group_count, aDoSwap);
    aHeader.common_patch_type = ByteSwapUINT32(aHeader.common_patch_type, aDoSwap);
    if (aHeader.magic != 'RSBP')
    {
        SetErrorReason(ErrorReason_BadPatchRsbHeader);
        return false;
    }
    if (aHeader.major_version != 1 || aHeader.minor_version != 2)
    {
        SetErrorReason(ErrorReason_PatchRsbVersionMismatch);
        return false;
    }
    {
        AutoCrit aCrit(mCritSect);
        mTotalTargetRsbByteCount = aHeader.target_rsb_size;
    }

    FileWriter aWriter(inPatchedRsbFilePath);
    bool aHasError = aWriter.HasError();
    if (aHasError)
    {
        SetErrorReason(ErrorReason_TargetRsbWriteFailure);
        return false;
    }
    if (IsCancelRequested())
        return false;

    uint32 aCommonDataByteCount = 0;
    uint8* aCommonData = aBaseRsb.GetCommonData(aCommonDataByteCount);
    if (aCommonData == NULL)
    {
        SetErrorReason(ErrorReason_BaseRsbReadFailure);
        return false;
    }
    if (IsCancelRequested())
        return false;

    switch (aHeader.common_patch_type)
    {
    case 0:
    {
        uint64 aByteCount = aCommonDataByteCount;
        if (!aWriter.Write(aCommonData, aByteCount))
        {
            SetErrorReason(ErrorReason_TargetRsbWriteFailure);
            return false;
        }
        IncrementTargetRsbBytesProcessed(aByteCount);
        break;
    }
    case 1:
    {
        uint8* aDiffData = new uint8[aHeader.common_diff_size];
        AutoDeleteArray<uint8> aDiffDataDeleter(aDiffData);
        if (aPatchFile.Read(aDiffData, aHeader.common_diff_size) == -1)
        {
            SetErrorReason(ErrorReason_PatchReadFailure);
            return false;
        }
        if (IsCancelRequested())
            return false;

        uint8 aDigest[16];
        calcBufferContentsMd5Digest(aCommonData, aCommonDataByteCount, aDigest);
        if (memcmp(aDigest, aHeader.common_md5, sizeof(aDigest)) != 0)
        {
            SetErrorReason(ErrorReason_FailedSignatureCheck);
            return false;
        }
        if (IsCancelRequested())
            return false;

        std::string aTargetData;
        if (!ApplyDiff(aCommonData, aCommonDataByteCount, aDiffData, aHeader.common_diff_size, aTargetData))
        {
            SetErrorReason(ErrorReason_DiffDecodeError);
            return false;
        }
        uint64 aTargetDataByteCount = aTargetData.size();
        if (!aWriter.Write((const uint8*)aTargetData.data(), aTargetDataByteCount))
        {
            SetErrorReason(ErrorReason_TargetRsbWriteFailure);
            return false;
        }
        IncrementTargetRsbBytesProcessed((uint32)aTargetDataByteCount);
        break;
    }
    }
    if (IsCancelRequested())
        return false;

    for (uint32 i = 0; i < aHeader.group_count; i++)
    {
        uint32 aWrittenByteCount = 0;
        RSBPatchGroupHeader aGroupHeader;
        if (!aPatchFile.Read((uint8*)&aGroupHeader, sizeof(aGroupHeader)))
        {
            SetErrorReason(ErrorReason_PatchReadFailure);
            return false;
        }
        if (IsCancelRequested())
            return false;

        uint32 aGroupDataByteCount = 0;
        uint8* aGroupData = aBaseRsb.AllocResGroupData(aGroupHeader.group_name, aGroupDataByteCount);
        AutoDeleteArray<uint8> aGroupDataDeleter(aGroupData);
        if (IsCancelRequested())
            return false;

        aGroupHeader.diff_size = ByteSwapUINT32(aGroupHeader.diff_size, aDoSwap);
        aGroupHeader.patch_type = ByteSwapUINT32(aGroupHeader.patch_type, aDoSwap);
        switch (aGroupHeader.patch_type)
        {
        case 0:
            aWrittenByteCount = aGroupDataByteCount;
            if (!aWriter.Write(aGroupData, aGroupDataByteCount))
            {
                SetErrorReason(ErrorReason_TargetRsbWriteFailure);
                return false;
            }
            if (IsCancelRequested())
                return false;
            break;
        case 1:
        {
            uint8* aDiffData = new uint8[aGroupHeader.diff_size];
            AutoDeleteArray<uint8> aDiffDataDeleter(aDiffData);
            if (!aPatchFile.Read(aDiffData, aGroupHeader.diff_size))
            {
                SetErrorReason(ErrorReason_PatchReadFailure);
                return false;
            }
            if (IsCancelRequested())
                return false;

            if (aGroupData != NULL && IsGpuDataCompressed(aGroupData, aDoSwap))
            {
                aGroupData = DecompressResGroupGpuData(aGroupData, aDoSwap, aGroupDataByteCount);
                aGroupDataDeleter.DeleteArrayNow();
                aGroupDataDeleter.RegisterNewArray(aGroupData);
            }

            std::string aTargetData;
            if (!ApplyDiff(aGroupData, aGroupDataByteCount, aDiffData, aGroupHeader.diff_size, aTargetData))
            {
                SetErrorReason(ErrorReason_DiffDecodeError);
                return false;
            }
            aWrittenByteCount = aTargetData.size();
            uint8* aTargetBytes = (uint8*)aTargetData.data();
            AutoDeleteArray<uint8> aCompressedDataDeleter(NULL);
            if (IsGpuDataCompressed(aTargetBytes, aDoSwap))
            {
                aTargetBytes = CompressResGroupGpuData(aTargetBytes, aDoSwap, aWrittenByteCount);
                aCompressedDataDeleter.RegisterNewArray(aTargetBytes);
            }
            if (!aWriter.Write(aTargetBytes, aWrittenByteCount))
            {
                SetErrorReason(ErrorReason_TargetRsbWriteFailure);
                return false;
            }
            if (IsCancelRequested())
                return false;

            uint8 aDigest[16];
            calcBufferContentsMd5Digest(aGroupData, aGroupDataByteCount, aDigest);
            if (memcmp(aDigest, aGroupHeader.base_md5, sizeof(aDigest)) != 0)
            {
                SetErrorReason(ErrorReason_FailedSignatureCheck);
                return false;
            }
            if (IsCancelRequested())
                return false;
            break;
        }
        }
        IncrementTargetRsbBytesProcessed(aWrittenByteCount);
    }

    {
        uint32 aPadByteCount = 0;
        if (!aWriter.PadTo(0x800, &aPadByteCount))
        {
            SetErrorReason(ErrorReason_TargetRsbWriteFailure);
            return false;
        }
        IncrementTargetRsbBytesProcessed(aPadByteCount);
    }
    if (IsCancelRequested())
        return false;

    {
        AutoCrit aCrit(mCritSect);
        if (mTargetRsbBytesProcessed != mTotalTargetRsbByteCount)
            mTargetRsbBytesProcessed = mTotalTargetRsbByteCount;
    }
    return true;
}

/////////////// Diff ///////////////

bool RSBPatcher::ApplyDiff(uint8* inBaseData, uint64 inBaseDataByteCount, uint8* inPatchData, uint64 inPatchDataByteCount, std::string& outTargetData)
{
    std::string aPatchData((const char*)inPatchData, inPatchDataByteCount);
    open_vcdiff::VCDiffStreamingDecoder aDecoder;
    open_vcdiff::OutputString<std::string> aOutput(&outTargetData);
    aOutput.clear();
    if (inBaseDataByteCount > 0x4000000)
    {
        aDecoder.SetMaximumTargetWindowSize(inBaseDataByteCount);
        aDecoder.SetMaximumTargetFileSize(inBaseDataByteCount);
    }
    aDecoder.StartDecoding((const char*)inBaseData, inBaseDataByteCount);
    bool aResult = aDecoder.DecodeChunkToInterface(aPatchData.data(), aPatchData.size(), &aOutput);
    if (aResult)
        aResult = aDecoder.FinishDecoding();
    return aResult;
}


/////////////// FileWrapper ///////////////

FileWrapper::FileWrapper(SexyAppBase* inApp, std::string inFilePath, uint32 inBufferSize)
{
    mFile = inApp->mFileDriver->CreateFileDirect(inFilePath);
    mFileSize = inApp->mFileDriver->GetFileSize(inFilePath);
    mFilePos = 0;
    uint32 aBufferSize = GetAlignUp(inBufferSize, 0x800);
    mBuffer = new uint8[aBufferSize + 8];
    mAlignedBuffer = GetAlignUp64(mBuffer);
    mBufferSize = aBufferSize;
    mBufferedByteCount = 0;
}

FileWrapper::~FileWrapper()
{
    delete mFile;
    if (mBuffer)
        delete[] mBuffer;
}

uint32 FileWrapper::Read(uint8* outData, uint64 inByteCount)
{
    if (mFile == NULL || (mFileSize & 0x7ff) != 0)
        return -1;

    uint64 aByteCount = inByteCount;
    while (aByteCount != 0)
    {
        if (aByteCount <= mBufferedByteCount)
        {
            memcpy(outData, mAlignedBuffer, aByteCount);
            mBufferedByteCount -= aByteCount;
            if (mBufferedByteCount != 0)
                memcpy(mAlignedBuffer, mAlignedBuffer + aByteCount, mBufferedByteCount);
            aByteCount = 0;
        }
        else
        {
            if (mBufferedByteCount != 0)
            {
                memcpy(outData, mAlignedBuffer, mBufferedByteCount);
                aByteCount -= mBufferedByteCount;
                outData += mBufferedByteCount;
                mBufferedByteCount = 0;
            }
            uint64 aReadByteCount = std::min(mBufferSize, mFileSize - mFilePos);
            if (!mFile->DirectRead(mAlignedBuffer, aReadByteCount))
                return -1;
            while (mFile->DirectReadStatus() == IFile::READ_PENDING)
                ;
            if (mFile->DirectReadStatus() == IFile::READ_ERROR)
                return -1;
            mBufferedByteCount = aReadByteCount;
            mFilePos += aReadByteCount;
        }
    }
    return inByteCount;
}

//
//  RSBPatchGenerator.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-05.
//
#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/ResStreamsManager.h"
#include "SexyAppFramework/AlignUtils.h"
#include "open_vcdiff/google/vcencoder.h"

using namespace Sexy;


/////////////// Lifecycle ///////////////

RSBPatchGenerator::RSBPatchGenerator(SexyAppBase* inApp)
{
    mApp = inApp;
}


/////////////// FileWriter ///////////////

FileWriter::FileWriter(const std::string& inFilePath)
{
    mFile = fopen(inFilePath.c_str(), "w");
}

FileWriter::~FileWriter()
{
    Close();
}

bool FileWriter::HasError()
{
    return mFile == NULL;
}

bool FileWriter::Write(const uint8* inData, uint64 inByteCount)
{
    if (HasError())
        return false;
    return fwrite(inData, 1, inByteCount, mFile) == inByteCount;
}

bool FileWriter::PadTo(uint32 inAlignment, uint32* outPadByteCount)
{
    if (HasError())
        return false;
    uint32 aCurrentPos = ftell(mFile);
    uint32 aPadByteCount = GetAlignUp(aCurrentPos, inAlignment) - aCurrentPos;
    if (outPadByteCount)
        *outPadByteCount = aPadByteCount;
    if (aPadByteCount > 0)
    {
        uint8* aPadData = new uint8[aPadByteCount];
        memset(aPadData, 0, aPadByteCount);
        bool aResult = Write(aPadData, aPadByteCount);
        delete[] aPadData;
        return aResult;
    }
    return true;
}

void FileWriter::Close()
{
    if (!HasError())
    {
        fclose(mFile);
        mFile = NULL;
    }
}


/////////////// Patch ///////////////

uint8* RSBPatchGenerator::CreateBinaryDiffData(uint8* inBaseData, uint32 inBaseDataByteCount, uint8* inTargetData, uint32 inTargetDataByteCount, uint32& outBinaryDiffDataByteCount)
{
	uint32 aBaseDataByteCount = inBaseData ? inBaseDataByteCount : 0;
	outBinaryDiffDataByteCount = 0;
	std::string aDiffData;
	open_vcdiff::VCDiffEncoder aEncoder((const char*)inBaseData, aBaseDataByteCount);
	aEncoder.SetFormatFlags(open_vcdiff::VCD_FORMAT_INTERLEAVED);
	aEncoder.Encode((const char*)inTargetData, inTargetDataByteCount, &aDiffData);
	if (aDiffData.empty())
		return NULL;

	outBinaryDiffDataByteCount = aDiffData.size();
	uint8* aData = new uint8[outBinaryDiffDataByteCount];
	memcpy(aData, aDiffData.data(), outBinaryDiffDataByteCount);
	return aData;
}

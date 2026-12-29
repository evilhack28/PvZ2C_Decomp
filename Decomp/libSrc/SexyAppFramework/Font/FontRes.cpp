//
//  FontRes.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-02.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/ResourceManager.h"
#include "SexyAppFramework/ImageFont.h"
#include "SexyAppFramework/SysFont.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "ReflectionBuilder.h"

using namespace Sexy;
using namespace Sexy::ResourceInfoTypes;

/////////////// Load ///////////////

bool FontRes::DoLoad()
{
	AutoCrit aCrit(mManager->mLoadCrit);
	mInstanceRtId = RtId();
	std::string aPath = mPath;
	Font* aFont;
	if (mSysFont)
	{
		bool aBold = mBold;
		SysFont* aSysFont = new SysFont(aPath, mSize, aBold, mItalic, mUnderline);
		aSysFont->mDrawShadow = mShadow;
		aSysFont->mSimulateBold = false;
		aFont = aSysFont;
	}
	else if (strncmp(aPath.c_str(), "!ref:", 5) == 0)
	{
		std::string aRefName = aPath.substr(5);
		FontRes* aRefRes = mManager->GetResInfoForStringIdT<Font>(aRefName);
		Font* aRefFont = NULL;
		if (aRefRes != NULL)
			aRefFont = aRefRes->GetInstancePtr()->Cast<Font>();
		if (aRefFont == NULL)
			return mManager->Fail("Ref Font not found: " + aRefName);
		aFont = aRefFont->Duplicate();
		mSrcRefResInfo = aRefRes->mRtId;
	}
	else
	{
		aFont = new ImageFont(mManager->mApp, aPath);
	}

	ImageFont* aImageFont = aFont->AsImageFont();
	if (aImageFont != NULL)
	{
		if (aImageFont->mFontData == NULL || !aImageFont->mFontData->mInitialized)
		{
			delete aFont;
			return mManager->Fail(StrFormat("Failed to load font: %s", aPath.c_str()));
		}
		aImageFont->mTagVector.clear();
		aImageFont->mActiveListValid = false;
		if (!mTags.empty())
		{
			char aBuf[1024];
			strcpy(aBuf, mTags.c_str());
			const char* aDelims = ", \r\n\t";
			char* aTok = strtok(aBuf, aDelims);
			while (aTok != NULL)
			{
				aImageFont->AddTag(aTok);
				aTok = strtok(NULL, aDelims);
			}
			aImageFont->Prepare();
		}
	}
	mInstanceRtId = mManager->RegisterResourceInternal(NULL, aFont, GetRtId(), BaseResource::RRT_Normal);
	ApplyConfig();
	return true;
}

bool FontRes::ParseRton()
{
	mTags = mManager->mRtonReader->ReadString(RtSerialRtonKey("tags"), "");
	if (strncmp(mPath, "!sys:", 5) == 0)
	{
		mSysFont = true;
		std::string aPath = mPath;
		mPathStorage = aPath.substr(5);
		mPath = mPathStorage.c_str();
		mSize = mManager->mRtonReader->ReadInt32(RtSerialRtonKey("size"), 0);
		if (mSize <= 0)
			return mManager->Fail("SysFont needs point size");
		mBold = mManager->mRtonReader->ReadBool(RtSerialRtonKey("bold"), false);
		mItalic = mManager->mRtonReader->ReadBool(RtSerialRtonKey("italic"), false);
		mShadow = mManager->mRtonReader->ReadBool(RtSerialRtonKey("shadow"), false);
		mUnderline = mManager->mRtonReader->ReadBool(RtSerialRtonKey("underline"), false);
	}
	else
	{
		mSysFont = false;
	}
	return true;
}

void FontRes::ApplyConfig()
{
	if (!mInstanceRtId || mSysFont)
		return;
	ImageFont* aImageFont = GetFont()->Cast<ImageFont>();
	if (aImageFont == NULL || mTags.empty())
		return;
	char aBuf[1024];
	strcpy(aBuf, mTags.c_str());
	const char* aDelims = ", \r\n\t";
	char* aTok = strtok(aBuf, aDelims);
	while (aTok != NULL)
	{
		aImageFont->AddTag(aTok);
		aTok = strtok(NULL, aDelims);
	}
	aImageFont->Prepare();
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ResourceInfoTypes::FontRes);

void FontRes::StaticClassInit()
{
	StaticGetClass()->SetInstanceClass(Font::StaticGetClass());
	StaticGetClass()->SetManifestTypeName(RtName(L"F"));
}

//
//  ImageFont.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"

#include "ImageFont.h"
#include "SexyCache.h"
#include "SexyAppBase.h"
#include "AutoCrit.h"
#include "ResourceManager.h"
#include "DeviceImage.h"
#include "Buffer.h"
#include "ResStreamsManager.h"
#include "Crypt/md5.h"
#include "Endian.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ImageFont);

/////////////// Lifecycle ///////////////

ImageFont::ImageFont()
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mImageFontSet.insert(this);
	}
	mWantAlphaCorrection = false;
	mScale = 1.0;
	mFontData = new FontData();
	mFontData->Ref();
}

ImageFont::ImageFont(Image* theFontImage)
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mImageFontSet.insert(this);
	}
	mWantAlphaCorrection = false;
	mScale = 1.0;
	mFontData = new FontData();
	mFontData->Ref();
	mFontData->mInitialized = true;
	mPointSize = mFontData->mDefaultPointSize;
	mActiveListValid = false;
	mForceScaledImagesWhite = false;
	mActivateAllLayers = false;

	mFontData->mFontLayerList.push_back(FontLayer(mFontData));
	FontLayer* aFontLayer = &mFontData->mFontLayerList.back();

	mFontData->mFontLayerMap.insert(FontLayerMap::value_type("", aFontLayer));
	gSexyAppBase->mResourceManager->RegisterResource(mFontImage, theFontImage);
	aFontLayer->mImage.SetId(mFontImage.GetId(), false);
	aFontLayer->mDefaultHeight = aFontLayer->mImage->GetHeight();
	aFontLayer->mAscent = aFontLayer->mImage->GetHeight();
}

ImageFont::ImageFont(const ImageFont& theImageFont) :
	Font(theImageFont),
	mFontData(theImageFont.mFontData),
	mPointSize(theImageFont.mPointSize),
	mTagVector(theImageFont.mTagVector),
	mActivateAllLayers(theImageFont.mActivateAllLayers),
	mActiveListValid(theImageFont.mActiveListValid),
	mScale(theImageFont.mScale),
	mForceScaledImagesWhite(theImageFont.mForceScaledImagesWhite),
	mWantAlphaCorrection(theImageFont.mWantAlphaCorrection),
	mFontImage(theImageFont.mFontImage)
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mImageFontSet.insert(this);
	}
	mFontData->Ref();

	if (mActiveListValid)
		mActiveLayerList = theImageFont.mActiveLayerList;
}

ImageFont::~ImageFont()
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mImageFontSet.erase(gSexyAppBase->mImageFontSet.find(this));
	}
	mFontData->DeRef();
	mFontImage.SetId(RtId(), false);
}

/////////////// Accessors ///////////////

SexyChar ImageFont::GetMappedChar(SexyChar theChar)
{
	SexyCharToSexyCharMap::iterator aCharItr = mFontData->mCharMap.find(theChar);
	if (aCharItr != mFontData->mCharMap.end())
		theChar = aCharItr->second;
	return theChar;
}

int ImageFont::StringWidth(const SexyString& theString)
{
	int aWidth = 0;
	SexyChar aPrevChar = 0;
	for (int i = 0; i < (int)theString.length(); i++)
	{
		SexyChar aChar = theString[i];
		aWidth += CharWidthKern(aChar, aPrevChar);
		aPrevChar = aChar;
	}

	return aWidth;
}

int ImageFont::CharWidthKern(SexyChar theChar, SexyChar thePrevChar)
{
	Prepare();

	int aMaxXPos = 0;
	double aPointSize = mPointSize * mScale;

	theChar = GetMappedChar(theChar);
	if (thePrevChar != 0)
		thePrevChar = GetMappedChar(thePrevChar);

	ActiveFontLayerList::iterator anItr = mActiveLayerList.begin();
	while (anItr != mActiveLayerList.end())
	{
		ActiveFontLayer* anActiveFontLayer = &*anItr;

		int aCharWidth;
		int aSpacing;

		int aLayerPointSize = anActiveFontLayer->mBaseFontLayer->mPointSize;

		if (aLayerPointSize == 0)
		{
			if (anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)->mWidth * mScale >= 0)
				aCharWidth = int(anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)->mWidth * mScale + 0.501);
			else
				aCharWidth = int(anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)->mWidth * mScale - 0.501);

			aSpacing = 0;
			if (thePrevChar != 0)
			{
				aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;
				CharData* aPrevCharData = anActiveFontLayer->mBaseFontLayer->GetCharData(thePrevChar);
				int aKernCount = aPrevCharData->mKerningCount;
				if (aKernCount != 0)
				{
					FontLayer::KerningValue* aKernData = (FontLayer::KerningValue*)&anActiveFontLayer->mBaseFontLayer->mKerningData[aPrevCharData->mKerningFirst];
					for (int i = 0; i < aKernCount; i++)
					{
						if (aKernData->mChar == theChar)
							aSpacing += int(aKernData->mOffset * mScale);
						aKernData++;
					}
				}
			}
		}
		else
		{
			if (aPointSize * anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)->mWidth / (float)aLayerPointSize >= 0)
				aCharWidth = int(aPointSize * anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)->mWidth / (float)aLayerPointSize + 0.501);
			else
				aCharWidth = int(aPointSize * anActiveFontLayer->mBaseFontLayer->GetCharData(theChar)->mWidth / (float)aLayerPointSize - 0.501);

			aSpacing = 0;
			if (thePrevChar != 0)
			{
				aSpacing = anActiveFontLayer->mBaseFontLayer->mSpacing;
				CharData* aPrevCharData = anActiveFontLayer->mBaseFontLayer->GetCharData(thePrevChar);
				int aKernCount = aPrevCharData->mKerningCount;
				if (aKernCount != 0)
				{
					FontLayer::KerningValue* aKernData = (FontLayer::KerningValue*)&anActiveFontLayer->mBaseFontLayer->mKerningData[aPrevCharData->mKerningFirst];
					for (int i = 0; i < aKernCount; i++)
					{
						if (aKernData->mChar == theChar)
							aSpacing += int(aKernData->mOffset * aPointSize / aLayerPointSize);
						aKernData++;
					}
				}
			}
		}

		int aLayerXPos = aCharWidth + aSpacing;
		if (aLayerXPos > aMaxXPos)
			aMaxXPos = aLayerXPos;

		++anItr;
	}

	return aMaxXPos;
}

int ImageFont::CharWidth(SexyChar theChar)
{
	return CharWidthKern(theChar, 0);
}

void ImageFont::DrawString(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect& theClipRect)
{
	DrawStringEx(g, theX, theY, theString, theColor, &theClipRect, NULL, NULL);
}

Font* ImageFont::Duplicate()
{
	return new ImageFont(*this);
}

void ImageFont::SetPointSize(int thePointSize)
{
	mPointSize = thePointSize;
	mActiveListValid = false;
}

void ImageFont::SetScale(double theScale)
{
	mScale = theScale;
	mActiveListValid = false;
}

int ImageFont::GetPointSize()
{
	return mPointSize;
}

int ImageFont::GetDefaultPointSize()
{
	return mFontData->mDefaultPointSize;
}

bool ImageFont::AddTag(const std::string& theTagName)
{
	if (HasTag(theTagName))
		return false;

	std::string aTagName = StringToUpper(theTagName);
	mTagVector.push_back(aTagName);
	mActiveListValid = false;
	return true;
}

bool ImageFont::RemoveTag(const std::string& theTagName)
{
	std::string aTagName = StringToUpper(theTagName);

	StringVector::iterator anItr = std::find(mTagVector.begin(), mTagVector.end(), aTagName);
	if (anItr == mTagVector.end())
		return false;

	mTagVector.erase(anItr);
	mActiveListValid = false;
	return true;
}

bool ImageFont::HasTag(const std::string& theTagName)
{
	StringVector::iterator anItr = std::find(mTagVector.begin(), mTagVector.end(), theTagName);
	return anItr != mTagVector.end();
}

SexyString ImageFont::GetDefine(const SexyString& theName)
{
	DataElement* aDataElement = mFontData->Dereference(theName);

	if (aDataElement == NULL)
		return _S("");

	return mFontData->DataElementToString(aDataElement, true);
}

void ImageFont::Prepare()
{
	if (!mActiveListValid)
	{
		GenerateActiveFontLayers();
		mActiveListValid = true;
	}
}

/////////////// Cache ///////////////

bool ImageFont::CheckCache(const std::string& theSrcFile, const std::string& theAltData)
{
	return gSexyCache.CheckData(theSrcFile, theAltData == "*" ? theAltData : "ImageFontWide2:" + theAltData);
}

bool ImageFont::SetCacheUpToDate(const std::string& theSrcFile, const std::string& theAltData)
{
	return gSexyCache.SetUpToDate(theSrcFile, theAltData == "*" ? theAltData : "ImageFontWide2:" + theAltData);
}

ImageFont* ImageFont::ReadFromCache(const std::string& theSrcFile, const std::string& theAltData)
{
	void* thePtr;
	int theSize;
	if (!gSexyCache.GetData(theSrcFile, "ImageFontWide2:" + theAltData, &thePtr, &theSize))
		return NULL;
	ImageFont* anImageFont = new ImageFont();
	bool aResult = anImageFont->SerializeRead(thePtr, theSize);
	gSexyCache.FreeGetData(thePtr);
	if (aResult)
		return anImageFont;
	delete anImageFont;
	return NULL;
}

void ImageFont::WriteToCache(const std::string& theSrcFile, const std::string& theAltData)
{
	if (!gSexyCache.Connected())
		return;

	int aSize = SerializeWrite(NULL, 0);
	std::string aCacheName = "ImageFontWide2:" + theAltData;
	void* thePtr = gSexyCache.AllocSetData(theSrcFile, aCacheName, aSize);
	if (thePtr == NULL)
		return;

	SerializeWrite(thePtr, aSize);

	gSexyCache.SetData(thePtr);
	gSexyCache.FreeSetData(thePtr);
	gSexyCache.SetFileDeps(theSrcFile, aCacheName, theSrcFile);
}

/////////////// Serialization ///////////////

bool ImageFont::SerializeRead(void* thePtr, int theSize)
{
	if (thePtr == NULL)
		return false;

	bool failed = false;
	void* p = thePtr;
	SMemR(&p, &mAscent, 4);
	SMemR(&p, &mAscentPadding, 4);
	SMemR(&p, &mHeight, 4);
	SMemR(&p, &mLineSpacingOffset, 4);
	mFontData->mApp = gSexyAppBase;
	SMemR(&p, &mFontData->mInitialized, 1);
	SMemR(&p, &mFontData->mDefaultPointSize, 4);
	int aCharMapSize;
	SMemR(&p, &aCharMapSize, 4);
	for (int i = 0; i < aCharMapSize; i++)
	{
		ushort aCharFrom;
		ushort aCharTo;
		SMemR(&p, &aCharFrom, 2);
		SMemR(&p, &aCharTo, 2);
		mFontData->mCharMap.insert(SexyCharToSexyCharMap::value_type((SexyChar)aCharFrom, (SexyChar)aCharTo));
	}

	int aNumFontLayers;
	SMemR(&p, &aNumFontLayers, 4);
	for (int aLayerIdx = 0; aLayerIdx < aNumFontLayers; aLayerIdx++)
	{
		mFontData->mFontLayerList.push_back(FontLayer(mFontData));
		FontLayer* aFontLayer = &mFontData->mFontLayerList.back();
		SMemRStr(&p, &aFontLayer->mLayerName);
		mFontData->mFontLayerMap.insert(FontLayerMap::value_type(aFontLayer->mLayerName, aFontLayer));

		int aNumTags;
		SMemR(&p, &aNumTags, 4);
		for (int i = 0; i < aNumTags; i++)
		{
			std::string aStr;
			SMemRStr(&p, &aStr);
			aFontLayer->mRequiredTags.push_back(aStr);
		}
		SMemR(&p, &aNumTags, 4);
		for (int i = 0; i < aNumTags; i++)
		{
			std::string aStr;
			SMemRStr(&p, &aStr);
			aFontLayer->mExcludedTags.push_back(aStr);
		}

		int aKerningDataSize;
		SMemR(&p, &aKerningDataSize, 4);
		if (aKerningDataSize != 0)
		{
			aFontLayer->mKerningData.resize(aKerningDataSize);
			SMemR(&p, &aFontLayer->mKerningData[0], aKerningDataSize * sizeof(int));
		}

		int aCharDataSize;
		SMemR(&p, &aCharDataSize, 4);
		for (int i = 0; i < aCharDataSize; i++)
		{
			ushort aChar;
			SMemR(&p, &aChar, 2);
			CharData* aCharData = aFontLayer->mCharDataHashTable.GetCharData(aChar, true);
			SMemR(&p, &aCharData->mImageRect, 16);
			SMemR(&p, &aCharData->mOffset, 8);
			SMemR(&p, &aCharData->mKerningFirst, 2);
			SMemR(&p, &aCharData->mKerningCount, 2);
			SMemR(&p, &aCharData->mWidth, 4);
			SMemR(&p, &aCharData->mOrder, 4);
		}

		SMemR(&p, &aFontLayer->mColorMult, 16);
		SMemR(&p, &aFontLayer->mColorAdd, 16);
		SMemRStr(&p, &aFontLayer->mImageFileName);

		ResourceInfoTypes::ImageRes* anImageRes = NULL;
		if (mFontData->mImagePathPrefix.empty())
			anImageRes = gSexyAppBase->mResourceManager->GetResInfoForPathT<Image>(aFontLayer->mImageFileName);
		if (anImageRes != NULL)
			aFontLayer->mImage = anImageRes->GetImage();
		if (anImageRes == NULL || (Image*)aFontLayer->mImage == NULL)
			gSexyAppBase->mResourceManager->GetImage(aFontLayer->mImage, mFontData->mImagePathPrefix + aFontLayer->mImageFileName);

		DeviceImage* aDeviceImage = aFontLayer->mImage->Cast<DeviceImage>();
		if (aDeviceImage != NULL)
			aDeviceImage->mPurgeBits = true;
		else
			failed = true;

		SMemR(&p, &aFontLayer->mDrawMode, 4);
		SMemR(&p, &aFontLayer->mOffset, 8);
		SMemR(&p, &aFontLayer->mSpacing, 4);
		SMemR(&p, &aFontLayer->mMinPointSize, 4);
		SMemR(&p, &aFontLayer->mMaxPointSize, 4);
		SMemR(&p, &aFontLayer->mPointSize, 4);
		SMemR(&p, &aFontLayer->mAscent, 4);
		SMemR(&p, &aFontLayer->mAscentPadding, 4);
		SMemR(&p, &aFontLayer->mHeight, 4);
		SMemR(&p, &aFontLayer->mDefaultHeight, 4);
		SMemR(&p, &aFontLayer->mLineSpacingOffset, 4);
		SMemR(&p, &aFontLayer->mBaseOrder, 4);
	}

	SMemRStr(&p, &mFontData->mSourceFile);
	std::string aFontErrorHeader;
	SMemRStr(&p, &aFontErrorHeader);
	mFontData->mFontErrorHeader = ToSexyString(aFontErrorHeader);
	SMemR(&p, &mPointSize, 4);
	int aNumTags;
	SMemR(&p, &aNumTags, 4);
	for (int i = 0; i < aNumTags; i++)
	{
		std::string aStr;
		SMemRStr(&p, &aStr);
		mTagVector.push_back(aStr);
	}
	SMemR(&p, &mScale, 8);
	SMemR(&p, &mForceScaledImagesWhite, 1);
	SMemR(&p, &mActivateAllLayers, 1);
	mActiveListValid = false;
	return !failed;
}

static void SMemRStrEndian(void** theDest, std::string* theStr)
{
	int aLen;
	SMemR(theDest, &aLen, 4);
	aLen = EndianInt(aLen);
	theStr->resize(aLen);
	SMemR(theDest, (void*)theStr->c_str(), aLen);
}

bool ImageFont::SerializeReadEndian(void* thePtr, int theSize)
{
	if (thePtr == NULL)
		return false;

	bool failed = false;
	void* p = thePtr;
	SMemR(&p, &mAscent, 4);
	mAscent = EndianInt(mAscent);
	SMemR(&p, &mAscentPadding, 4);
	mAscentPadding = EndianInt(mAscentPadding);
	SMemR(&p, &mHeight, 4);
	mHeight = EndianInt(mHeight);
	SMemR(&p, &mLineSpacingOffset, 4);
	mLineSpacingOffset = EndianInt(mLineSpacingOffset);
	mFontData->mApp = gSexyAppBase;
	SMemR(&p, &mFontData->mInitialized, 1);
	SMemR(&p, &mFontData->mDefaultPointSize, 4);
	mFontData->mDefaultPointSize = EndianInt(mFontData->mDefaultPointSize);
	int aCharMapSize;
	SMemR(&p, &aCharMapSize, 4);
	aCharMapSize = EndianInt(aCharMapSize);
	for (int i = 0; i < aCharMapSize; i++)
	{
		ushort aCharFrom;
		ushort aCharTo;
		SMemR(&p, &aCharFrom, 2);
		aCharFrom = EndianWORD(aCharFrom);
		SMemR(&p, &aCharTo, 2);
		aCharTo = EndianWORD(aCharTo);
		mFontData->mCharMap.insert(SexyCharToSexyCharMap::value_type((SexyChar)aCharFrom, (SexyChar)aCharTo));
	}

	int aNumFontLayers;
	SMemR(&p, &aNumFontLayers, 4);
	aNumFontLayers = EndianInt(aNumFontLayers);
	for (int aLayerIdx = 0; aLayerIdx < aNumFontLayers; aLayerIdx++)
	{
		mFontData->mFontLayerList.push_back(FontLayer(mFontData));
		FontLayer* aFontLayer = &mFontData->mFontLayerList.back();
		SMemRStrEndian(&p, &aFontLayer->mLayerName);
		mFontData->mFontLayerMap.insert(FontLayerMap::value_type(aFontLayer->mLayerName, aFontLayer));

		int aNumTags;
		SMemR(&p, &aNumTags, 4);
		aNumTags = EndianInt(aNumTags);
		for (int i = 0; i < aNumTags; i++)
		{
			std::string aStr;
			SMemRStrEndian(&p, &aStr);
			aFontLayer->mRequiredTags.push_back(aStr);
		}
		SMemR(&p, &aNumTags, 4);
		aNumTags = EndianInt(aNumTags);
		for (int i = 0; i < aNumTags; i++)
		{
			std::string aStr;
			SMemRStrEndian(&p, &aStr);
			aFontLayer->mExcludedTags.push_back(aStr);
		}

		int aKerningDataSize;
		SMemR(&p, &aKerningDataSize, 4);
		aKerningDataSize = EndianInt(aKerningDataSize);
		if (aKerningDataSize != 0)
		{
			aFontLayer->mKerningData.resize(aKerningDataSize);
			SMemR(&p, &aFontLayer->mKerningData[0], aKerningDataSize * sizeof(int));
			for (int i = 0; i < aKerningDataSize; i++)
				aFontLayer->mKerningData[i] = EndianInt(aFontLayer->mKerningData[i]);
		}

		int aCharDataSize;
		SMemR(&p, &aCharDataSize, 4);
		aCharDataSize = EndianInt(aCharDataSize);
		for (int i = 0; i < aCharDataSize; i++)
		{
			ushort aChar;
			SMemR(&p, &aChar, 2);
			aChar = EndianWORD(aChar);
			CharData* aCharData = aFontLayer->mCharDataHashTable.GetCharData(aChar, true);
			SMemR(&p, &aCharData->mImageRect, 16);
			aCharData->mImageRect.mX = EndianInt(aCharData->mImageRect.mX);
			aCharData->mImageRect.mY = EndianInt(aCharData->mImageRect.mY);
			aCharData->mImageRect.mWidth = EndianInt(aCharData->mImageRect.mWidth);
			aCharData->mImageRect.mHeight = EndianInt(aCharData->mImageRect.mHeight);
			SMemR(&p, &aCharData->mOffset, 8);
			aCharData->mOffset.mX = EndianInt(aCharData->mOffset.mX);
			aCharData->mOffset.mY = EndianInt(aCharData->mOffset.mY);
			SMemR(&p, &aCharData->mKerningFirst, 2);
			aCharData->mKerningFirst = EndianWORD(aCharData->mKerningFirst);
			SMemR(&p, &aCharData->mKerningCount, 2);
			aCharData->mKerningCount = EndianWORD(aCharData->mKerningCount);
			SMemR(&p, &aCharData->mWidth, 4);
			aCharData->mWidth = EndianInt(aCharData->mWidth);
			SMemR(&p, &aCharData->mOrder, 4);
			aCharData->mOrder = EndianInt(aCharData->mOrder);
		}

		SMemR(&p, &aFontLayer->mColorMult, 16);
		aFontLayer->mColorMult.mRed = EndianInt(aFontLayer->mColorMult.mRed);
		aFontLayer->mColorMult.mGreen = EndianInt(aFontLayer->mColorMult.mGreen);
		aFontLayer->mColorMult.mBlue = EndianInt(aFontLayer->mColorMult.mBlue);
		aFontLayer->mColorMult.mAlpha = EndianInt(aFontLayer->mColorMult.mAlpha);
		SMemR(&p, &aFontLayer->mColorAdd, 16);
		aFontLayer->mColorAdd.mRed = EndianInt(aFontLayer->mColorAdd.mRed);
		aFontLayer->mColorAdd.mGreen = EndianInt(aFontLayer->mColorAdd.mGreen);
		aFontLayer->mColorAdd.mBlue = EndianInt(aFontLayer->mColorAdd.mBlue);
		aFontLayer->mColorAdd.mAlpha = EndianInt(aFontLayer->mColorAdd.mAlpha);
		SMemRStrEndian(&p, &aFontLayer->mImageFileName);

		ResourceInfoTypes::ImageRes* anImageRes = NULL;
		if (mFontData->mImagePathPrefix.empty())
			anImageRes = gSexyAppBase->mResourceManager->GetResInfoForPathT<Image>(aFontLayer->mImageFileName);
		if (anImageRes != NULL)
			aFontLayer->mImage = anImageRes->GetImage();
		if (anImageRes == NULL || (Image*)aFontLayer->mImage == NULL)
			gSexyAppBase->mResourceManager->GetImage(aFontLayer->mImage, mFontData->mImagePathPrefix + aFontLayer->mImageFileName);

		DeviceImage* aDeviceImage = aFontLayer->mImage->Cast<DeviceImage>();
		if (aDeviceImage != NULL)
			aDeviceImage->mPurgeBits = true;
		else
			failed = true;

		SMemR(&p, &aFontLayer->mDrawMode, 4);
		aFontLayer->mDrawMode = EndianInt(aFontLayer->mDrawMode);
		SMemR(&p, &aFontLayer->mOffset, 8);
		aFontLayer->mOffset.mX = EndianInt(aFontLayer->mOffset.mX);
		aFontLayer->mOffset.mY = EndianInt(aFontLayer->mOffset.mY);
		SMemR(&p, &aFontLayer->mSpacing, 4);
		aFontLayer->mSpacing = EndianInt(aFontLayer->mSpacing);
		SMemR(&p, &aFontLayer->mMinPointSize, 4);
		aFontLayer->mMinPointSize = EndianInt(aFontLayer->mMinPointSize);
		SMemR(&p, &aFontLayer->mMaxPointSize, 4);
		aFontLayer->mMaxPointSize = EndianInt(aFontLayer->mMaxPointSize);
		SMemR(&p, &aFontLayer->mPointSize, 4);
		aFontLayer->mPointSize = EndianInt(aFontLayer->mPointSize);
		SMemR(&p, &aFontLayer->mAscent, 4);
		aFontLayer->mAscent = EndianInt(aFontLayer->mAscent);
		SMemR(&p, &aFontLayer->mAscentPadding, 4);
		aFontLayer->mAscentPadding = EndianInt(aFontLayer->mAscentPadding);
		SMemR(&p, &aFontLayer->mHeight, 4);
		aFontLayer->mHeight = EndianInt(aFontLayer->mHeight);
		SMemR(&p, &aFontLayer->mDefaultHeight, 4);
		aFontLayer->mDefaultHeight = EndianInt(aFontLayer->mDefaultHeight);
		SMemR(&p, &aFontLayer->mLineSpacingOffset, 4);
		aFontLayer->mLineSpacingOffset = EndianInt(aFontLayer->mLineSpacingOffset);
		SMemR(&p, &aFontLayer->mBaseOrder, 4);
		aFontLayer->mBaseOrder = EndianInt(aFontLayer->mBaseOrder);
	}

	SMemRStrEndian(&p, &mFontData->mSourceFile);
	std::string aFontErrorHeader;
	SMemRStrEndian(&p, &aFontErrorHeader);
	mFontData->mFontErrorHeader = ToSexyString(aFontErrorHeader);
	SMemR(&p, &mPointSize, 4);
	mPointSize = EndianInt(mPointSize);
	int aNumTags;
	SMemR(&p, &aNumTags, 4);
	aNumTags = EndianInt(aNumTags);
	for (int i = 0; i < aNumTags; i++)
	{
		std::string aStr;
		SMemRStrEndian(&p, &aStr);
		mTagVector.push_back(aStr);
	}
	SMemR(&p, &mScale, 8);
	mScale = EndianDouble(mScale);
	SMemR(&p, &mForceScaledImagesWhite, 1);
	SMemR(&p, &mActivateAllLayers, 1);
	mActiveListValid = false;
	return !failed;
}

/////////////// Layers ///////////////

int ImageFont::GetLayerCount()
{
	FontLayerList::iterator anItr = mFontData->mFontLayerList.begin();
	int aLayerIndex = 0;
	while (anItr != mFontData->mFontLayerList.end())
	{
		FontLayer* aFontLayer = &*anItr;
		if (aFontLayer->mLayerName.length() < 6 || aFontLayer->mLayerName.substr(aFontLayer->mLayerName.length() - 5) != "__MOD")
			aLayerIndex++;
		++anItr;
	}
	return aLayerIndex;
}

void ImageFont::PushLayerColor(const std::string& theLayerName, const Color& theColor)
{
	Prepare();
	std::string aModName = theLayerName + "__MOD";
	ActiveFontLayerList::iterator anItr = mActiveLayerList.begin();
	while (anItr != mActiveLayerList.end())
	{
		ActiveFontLayer* aFontLayer = &*anItr;
		const char* aLayerName = aFontLayer->mBaseFontLayer->mLayerName.c_str();
		if (!stricmp(aLayerName, theLayerName.c_str()) || !stricmp(aLayerName, aModName.c_str()))
			aFontLayer->PushColor(theColor);
		++anItr;
	}
}

void ImageFont::PushLayerColor(int theLayer, const Color& theColor)
{
	Prepare();
	FontLayerList::iterator anItr = mFontData->mFontLayerList.begin();
	int aLayerIndex = 0;
	while (anItr != mFontData->mFontLayerList.end())
	{
		FontLayer* aFontLayer = &*anItr;
		if (aFontLayer->mLayerName.length() < 6 || aFontLayer->mLayerName.substr(aFontLayer->mLayerName.length() - 5) != "__MOD")
		{
			if (aLayerIndex == theLayer)
			{
				PushLayerColor(aFontLayer->mLayerName, theColor);
				break;
			}
			aLayerIndex++;
		}
		++anItr;
	}
}

void ImageFont::PopLayerColor(const std::string& theLayerName)
{
	std::string aModName = theLayerName + "__MOD";
	ActiveFontLayerList::iterator anItr = mActiveLayerList.begin();
	while (anItr != mActiveLayerList.end())
	{
		ActiveFontLayer* aFontLayer = &*anItr;
		const char* aLayerName = aFontLayer->mBaseFontLayer->mLayerName.c_str();
		if (!stricmp(aLayerName, theLayerName.c_str()) || !stricmp(aLayerName, aModName.c_str()))
			aFontLayer->PopColor();
		++anItr;
	}
}

void ImageFont::PopLayerColor(int theLayer)
{
	FontLayerList::iterator anItr = mFontData->mFontLayerList.begin();
	int aLayerIndex = 0;
	while (anItr != mFontData->mFontLayerList.end())
	{
		FontLayer* aFontLayer = &*anItr;
		if (aFontLayer->mLayerName.length() < 6 || aFontLayer->mLayerName.substr(aFontLayer->mLayerName.length() - 5) != "__MOD")
		{
			if (aLayerIndex == theLayer)
			{
				PopLayerColor(aFontLayer->mLayerName);
				break;
			}
			aLayerIndex++;
		}
		++anItr;
	}
}

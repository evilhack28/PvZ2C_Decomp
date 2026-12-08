//
//  FontData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"

#include "ImageFont.h"
#include "SexyAppBase.h"

using namespace Sexy;

/////////////// Kerning ///////////////

SortedKern::SortedKern(SexyChar inKey, SexyChar inValue, int inOffset) :
	mKey(inKey),
	mValue(inValue),
	mOffset(inOffset)
{
}

int SortedKern::Compare(const void* a, const void* b)
{
	SortedKern* left = (SortedKern*)a;
	SortedKern* right = (SortedKern*)b;
	if (left->mKey < right->mKey)
		return -1;
	if (left->mKey > right->mKey)
		return 1;
	if (left->mValue < right->mValue)
		return -1;
	if (left->mValue > right->mValue)
		return 1;
	return 0;
}

/////////////// Lifecycle ///////////////

FontData::FontData()
{
	mInitialized = false;

	mApp = NULL;
	mRefCount = 0;
	mDefaultPointSize = 0;
}

FontData::~FontData()
{
	DataElementMap::iterator anItr = mDefineMap.begin();
	while (anItr != mDefineMap.end())
	{
		std::wstring aDefineName = anItr->first;
		DataElement* aDataElement = anItr->second;

		delete aDataElement;
		++anItr;
	}
}

void FontData::Ref()
{
	mRefCount++;
}

void FontData::DeRef()
{
	if (--mRefCount == 0)
	{
		delete this;
	}
}

/////////////// Parsing ///////////////

bool FontData::Error(const SexyString& theError)
{
	SexyString anErrorString = mFontErrorHeader + theError;

	if (mCurrentLine.length() > 0)
	{
		anErrorString += L" on Line " + StrFormat(L"%d:\r\n\r\n", mCurrentLineNum) + mCurrentLine;
	}

	mApp->Popup(anErrorString);

	return false;
}

bool FontData::DataToLayer(DataElement* theSource, FontLayer** theFontLayer)
{
	*theFontLayer = NULL;

	if (theSource->mIsList)
		return false;

	std::string aLayerName = WStringToString(StringToUpper(((SingleDataElement*)theSource)->mString), false);

	FontLayerMap::iterator anItr = mFontLayerMap.find(aLayerName);
	if (anItr == mFontLayerMap.end())
	{
		Error(L"Undefined Layer");
		return false;
	}

	*theFontLayer = anItr->second;

	return true;
}

bool FontData::GetColorFromDataElement(DataElement* theElement, Color& theColor)
{
	if (theElement->mIsList)
	{
		DoubleVector aFactorVector;
		if (!DataToDoubleVector(theElement, &aFactorVector) && (aFactorVector.size() == 4))
			return false;

		theColor = Color(
			(int)(aFactorVector[0] * 255),
			(int)(aFactorVector[1] * 255),
			(int)(aFactorVector[2] * 255),
			(int)(aFactorVector[3] * 255));

		return true;
	}

	int aColor = 0;
	if (!StringToInt(((SingleDataElement*)theElement)->mString, &aColor))
		return false;

	theColor = aColor;
	return true;
}

bool FontData::Load(SexyAppBase* theSexyApp, const std::string& theFontDescFileName)
{
	if (mInitialized)
		return false;

	bool hasErrors = false;

	mApp = theSexyApp;
	mCurrentLine = L"";

	mFontErrorHeader = L"Font Descriptor Error in " + UTF8StringToWString(theFontDescFileName) + L"\r\n";

	mSourceFile = theFontDescFileName;

	mInitialized = LoadDescriptor(theFontDescFileName);

	return !hasErrors;
}

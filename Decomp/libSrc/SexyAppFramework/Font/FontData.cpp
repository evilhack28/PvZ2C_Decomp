//
//  FontData.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"

#include "ImageFont.h"
#include "MemoryImage.h"
#include "ResourceManager.h"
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

bool FontData::HandleCommand(const ListDataElement& theParams)
{
	std::wstring aCmd = ((SingleDataElement*)theParams.mElementVector[0])->mString;

	bool invalidNumParams = false;
	bool invalidParamFormat = false;
	bool literalError = false;
	bool sizeMismatch = false;

	if (sexystricmp(aCmd.c_str(), _S("Define")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			if (!theParams.mElementVector[1]->mIsList)
			{
				std::wstring aDefineName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				if (!IsImmediate(aDefineName))
				{
					DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
					if (anItr != mDefineMap.end())
					{
						delete anItr->second;
						mDefineMap.erase(anItr);
					}

					if (theParams.mElementVector[2]->mIsList)
					{
						ListDataElement* aValues = new ListDataElement();
						if (!GetValues(((ListDataElement*)theParams.mElementVector[2]), aValues))
						{
							delete aValues;
							return false;
						}

						mDefineMap.insert(DataElementMap::value_type(aDefineName, aValues));
					}
					else
					{
						SingleDataElement* aDefParam = (SingleDataElement*)theParams.mElementVector[2];

						DataElement* aDerefVal = Dereference(aDefParam->mString);

						if (aDerefVal)
							mDefineMap.insert(DataElementMap::value_type(aDefineName, aDerefVal->Duplicate()));
						else
							mDefineMap.insert(DataElementMap::value_type(aDefineName, aDefParam->Duplicate()));
					}
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("CreateHorzSpanRectList")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			IntVector aRectIntVector;
			IntVector aWidthsVector;

			if ((!theParams.mElementVector[1]->mIsList) &&
				(DataToIntVector(theParams.mElementVector[2], &aRectIntVector)) &&
				(aRectIntVector.size() == 4) &&
				(DataToIntVector(theParams.mElementVector[3], &aWidthsVector)))
			{
				std::wstring aDefineName = StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString);

				int aXPos = 0;

				ListDataElement* aRectList = new ListDataElement();

				for (uint32 aWidthNum = 0; aWidthNum < aWidthsVector.size(); aWidthNum++)
				{
					ListDataElement* aRectElement = new ListDataElement();
					aRectList->mElementVector.push_back(aRectElement);

					SexyString aStr;

					aStr = StrFormat(_S("%d"), aRectIntVector[0] + aXPos);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat(_S("%d"), aRectIntVector[1]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat(_S("%d"), aWidthsVector[aWidthNum]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aStr = StrFormat(_S("%d"), aRectIntVector[3]);
					aRectElement->mElementVector.push_back(new SingleDataElement(aStr));

					aXPos += aWidthsVector[aWidthNum];
				}

				DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
				if (anItr != mDefineMap.end())
				{
					delete anItr->second;
					mDefineMap.erase(anItr);
				}

				mDefineMap.insert(DataElementMap::value_type(aDefineName, aRectList));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("SetDefaultPointSize")) == 0)
	{
		if (theParams.mElementVector.size() == 2)
		{
			int aPointSize;

			if ((!theParams.mElementVector[1]->mIsList) &&
				(StringToInt(((SingleDataElement*)theParams.mElementVector[1])->mString, &aPointSize)))
			{
				mDefaultPointSize = aPointSize;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("SetCharMap")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			SexyStringVector aFromVector;
			SexyStringVector aToVector;

			if ((DataToStringVector(theParams.mElementVector[1], &aFromVector)) &&
				(DataToStringVector(theParams.mElementVector[2], &aToVector)))
			{
				if (aFromVector.size() == aToVector.size())
				{
					for (uint32 aMapIdx = 0; aMapIdx < aFromVector.size(); aMapIdx++)
					{
						if ((aFromVector[aMapIdx].length() == 1) && (aToVector[aMapIdx].length() == 1))
						{
							mCharMap.insert(SexyCharToSexyCharMap::value_type(aFromVector[aMapIdx][0], aToVector[aMapIdx][0]));
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("CreateLayer")) == 0)
	{
		if (theParams.mElementVector.size() == 2)
		{
			if (!theParams.mElementVector[1]->mIsList)
			{
				std::string aLayerName = WStringToString(StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString), false);

				mFontLayerList.push_back(FontLayer(this));
				FontLayer* aFontLayer = &mFontLayerList.back();
				aFontLayer->mLayerName = aLayerName;
				aFontLayer->mBaseOrder = mFontLayerList.size() - 1;

				if (!mFontLayerMap.insert(FontLayerMap::value_type(aLayerName, aFontLayer)).second)
				{
					Error(L"Layer Already Exists");
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("CreateLayerFrom")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aSourceLayer;

			if ((!theParams.mElementVector[1]->mIsList) && (DataToLayer(theParams.mElementVector[2], &aSourceLayer)))
			{
				std::string aLayerName = WStringToString(StringToUpper(((SingleDataElement*)theParams.mElementVector[1])->mString), false);

				mFontLayerList.push_back(FontLayer(*aSourceLayer));
				FontLayer* aFontLayer = &mFontLayerList.back();
				aFontLayer->mLayerName = aLayerName;
				aFontLayer->mBaseOrder = mFontLayerList.size() - 1;

				if (!mFontLayerMap.insert(FontLayerMap::value_type(aLayerName, aFontLayer)).second)
				{
					Error(L"Layer Already Exists");
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerRequireTags")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			SexyStringVector aStringVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aStringVector)))
			{
				for (uint32 i = 0; i < aStringVector.size(); i++)
					aLayer->mRequiredTags.push_back(WStringToString(StringToUpper(aStringVector[i]), false));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerExcludeTags")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			SexyStringVector aStringVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aStringVector)))
			{
				for (uint32 i = 0; i < aStringVector.size(); i++)
					aLayer->mExcludedTags.push_back(WStringToString(StringToUpper(aStringVector[i]), false));
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerPointRange")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList) &&
				(!theParams.mElementVector[3]->mIsList))
			{
				int aMinPointSize;
				int aMaxPointSize;

				if ((StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aMinPointSize)) &&
					(StringToInt(((SingleDataElement*)theParams.mElementVector[3])->mString, &aMaxPointSize)))
				{
					aLayer->mMinPointSize = aMinPointSize;
					aLayer->mMaxPointSize = aMaxPointSize;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetPointSize")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aPointSize;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aPointSize))
				{
					aLayer->mPointSize = aPointSize;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetHeight")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aHeight;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aHeight))
				{
					aLayer->mHeight = aHeight;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetImage")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			std::wstring aFileNameString;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToString(theParams.mElementVector[2], &aFileNameString)))
			{
				std::string aFileName = GetPathFrom(ToString(aFileNameString), GetFileDir(mSourceFile));

				bool old = gSexyAppBase->mWriteToSexyCache;
				gSexyAppBase->mWriteToSexyCache = false;
				bool isNew = false;

				RtMixedPtr<Image> anImage;
				bool aFound = false;
				if (mImagePathPrefix.empty())
				{
					ResourceInfoTypes::ImageRes* aRes = gSexyAppBase->mResourceManager->GetResInfoForPathT<Image>(aFileName);
					if (aRes != NULL)
					{
						anImage = aRes->GetImage();
						aFound = anImage != NULL;
					}
				}

				if (!aFound)
				{
					ResourceManager::GetImageOptions anOptions;
					anOptions.mAllowTriReps = false;
					gSexyAppBase->mResourceManager->GetImage(anImage, mImagePathPrefix + aFileName, &anOptions, &isNew);
				}

				aLayer->mImageFileName = aFileName;
				gSexyAppBase->mWriteToSexyCache = old;

				if (anImage != NULL)
				{
					MemoryImage* aMemoryImage = anImage->Cast<MemoryImage>();
					if (!isNew && aMemoryImage->mColorTable != NULL)
					{
						aLayer->mImageIsWhite = true;
						for (int i = 0; i < 256; i++)
						{
							if ((aMemoryImage->mColorTable[i] & 0xFFFFFF) != 0xFFFFFF && aMemoryImage->mColorTable[i] != 0)
							{
								aLayer->mImageIsWhite = false;
								break;
							}
						}
					}
					aLayer->mImage = anImage;
				}
				else
				{
					Error(L"Failed to Load Image");
					return false;
				}
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetDrawMode")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) && (!theParams.mElementVector[2]->mIsList))
			{
				int anDrawMode;
				if ((StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anDrawMode)) &&
					(anDrawMode >= 0) && (anDrawMode <= 1))
				{
					aLayer->mDrawMode = anDrawMode;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetColorMult")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if (DataToLayer(theParams.mElementVector[1], &aLayer))
			{
				if (!GetColorFromDataElement(theParams.mElementVector[2], aLayer->mColorMult))
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetColorAdd")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if (DataToLayer(theParams.mElementVector[1], &aLayer))
			{
				if (!GetColorFromDataElement(theParams.mElementVector[2], aLayer->mColorAdd))
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetAscent")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mAscent = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetAscentPadding")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mAscentPadding = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetLineSpacingOffset")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int anAscent;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &anAscent))
				{
					aLayer->mLineSpacingOffset = anAscent;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetOffset")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			IntVector anOffset;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) && (DataToIntVector(theParams.mElementVector[2], &anOffset)) && (anOffset.size() == 2))
			{
				aLayer->mOffset.mX = anOffset[0];
				aLayer->mOffset.mY = anOffset[1];
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetCharWidths")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			SexyStringVector aCharsVector;
			IntVector aCharWidthsVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &aCharWidthsVector)))
			{
				if (aCharsVector.size() == aCharWidthsVector.size())
				{
					for (uint32 i = 0; i < aCharsVector.size(); i++)
					{
						if (aCharsVector[i].length() == 1)
						{
							aLayer->GetCharData(aCharsVector[i][0])->mWidth =
								aCharWidthsVector[i];
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetSpacing")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			IntVector anOffset;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aSpacing;

				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aSpacing))
				{
					aLayer->mSpacing = aSpacing;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetImageMap")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			SexyStringVector aCharsVector;
			ListDataElement aRectList;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToList(theParams.mElementVector[3], &aRectList)))
			{
				if (aCharsVector.size() == aRectList.mElementVector.size())
				{
					if ((Image*)aLayer->mImage != NULL)
					{
						int anImageWidth = aLayer->mImage->GetWidth();
						int anImageHeight = aLayer->mImage->GetHeight();

						for (uint32 i = 0; i < aCharsVector.size(); i++)
						{
							IntVector aRectElement;

							if ((aCharsVector[i].length() == 1) &&
								(DataToIntVector(aRectList.mElementVector[i], &aRectElement)) &&
								(aRectElement.size() == 4))

							{
								Rect aRect = Rect(aRectElement[0], aRectElement[1], aRectElement[2], aRectElement[3]);

								if ((aRect.mWidth > 0) && ((aRect.mX < 0) || (aRect.mY < 0) ||
									(aRect.mX + aRect.mWidth > anImageWidth) || (aRect.mY + aRect.mHeight > anImageHeight)))
								{
									Error(L"Image rectangle out of bounds");
									return false;
								}

								aLayer->GetCharData(aCharsVector[i][0])->mImageRect = aRect;
							}
							else
								invalidParamFormat = true;
						}

						aLayer->mDefaultHeight = 0;
						int aCharDataCount = aLayer->mCharDataHashTable.mCharData.size();
						CharData* aCharData = &aLayer->mCharDataHashTable.mCharData.front();
						for (int iCharData = 0; iCharData < aCharDataCount; iCharData++, aCharData++)
						{
							if (aCharData->mImageRect.mHeight + aCharData->mOffset.mY > aLayer->mDefaultHeight)
								aLayer->mDefaultHeight = aCharData->mImageRect.mHeight + aCharData->mOffset.mY;
						}
					}
					else
					{
						Error(L"Layer image not set");
						return false;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetCharOffsets")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			SexyStringVector aCharsVector;
			ListDataElement aRectList;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToList(theParams.mElementVector[3], &aRectList)))
			{
				if (aCharsVector.size() == aRectList.mElementVector.size())
				{
					for (uint32 i = 0; i < aCharsVector.size(); i++)
					{
						IntVector aRectElement;

						if ((aCharsVector[i].length() == 1) &&
							(DataToIntVector(aRectList.mElementVector[i], &aRectElement)) &&
							(aRectElement.size() == 2))
						{
							aLayer->GetCharData(aCharsVector[i][0])->mOffset =
								Point(aRectElement[0], aRectElement[1]);
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetKerningPairs")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			SexyStringVector aPairsVector;
			IntVector anOffsetsVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aPairsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &anOffsetsVector)))
			{
				if (aPairsVector.size() == anOffsetsVector.size())
				{
					std::vector<SortedKern> aSortedKern;
					for (uint32 i = 0; i < aPairsVector.size(); i++)
					{
						if (aPairsVector[i].length() == 2)
						{
							aSortedKern.push_back(SortedKern(aPairsVector[i][0],
								aPairsVector[i][1], anOffsetsVector[i]));
						}
						else
							invalidParamFormat = true;
					}
					if (!aSortedKern.empty())
						qsort(&aSortedKern[0], aSortedKern.size(), sizeof(SortedKern), SortedKern::Compare);
					DBG_ASSERTE(aLayer->mKerningData.empty());
					aLayer->mKerningData.resize(aSortedKern.size());
					for (uint32 i = 0; i < aSortedKern.size(); i++)
					{
						SortedKern* sk = &aSortedKern[i];
						FontLayer::KerningValue* kv = (FontLayer::KerningValue*)&aLayer->mKerningData[i];
						kv->mChar = sk->mValue;
						kv->mOffset = sk->mOffset;
						CharData* aCharData = aLayer->GetCharData(sk->mKey);
						if (!aCharData->mKerningCount)
							aCharData->mKerningFirst = i;
						aCharData->mKerningCount++;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetBaseOrder")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(!theParams.mElementVector[2]->mIsList))
			{
				int aBaseOrder;
				if (StringToInt(((SingleDataElement*)theParams.mElementVector[2])->mString, &aBaseOrder))
				{
					aLayer->mBaseOrder = aBaseOrder;
				}
				else
					invalidParamFormat = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetCharOrders")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			SexyStringVector aCharsVector;
			IntVector aCharOrdersVector;

			if ((DataToLayer(theParams.mElementVector[1], &aLayer)) &&
				(DataToStringVector(theParams.mElementVector[2], &aCharsVector)) &&
				(DataToIntVector(theParams.mElementVector[3], &aCharOrdersVector)))
			{
				if (aCharsVector.size() == aCharOrdersVector.size())
				{
					for (uint32 i = 0; i < aCharsVector.size(); i++)
					{
						if (aCharsVector[i].length() == 1)
						{
							aLayer->GetCharData(aCharsVector[i][0])->mOrder =
								aCharOrdersVector[i];
						}
						else
							invalidParamFormat = true;
					}
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetExInfo")) == 0)
	{
		if (theParams.mElementVector.size() == 4)
		{
			FontLayer* aLayer;
			SexyStringVector aKeys;
			SexyStringVector aValues;
			if (DataToLayer(theParams.mElementVector[1], &aLayer) && DataToStringVector(theParams.mElementVector[2], &aKeys) && DataToStringVector(theParams.mElementVector[3], &aValues))
			{
				if (aKeys.size() == aValues.size())
				{
					for (ulong i = 0; i < aKeys.size(); i++)
						aLayer->mExtendedInfo.insert(FontLayer::ExInfoMap::value_type(aKeys[i], aValues[i]));
				}
				else
					sizeMismatch = true;
			}
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else if (sexystricmp(aCmd.c_str(), _S("LayerSetAlphaCorrection")) == 0)
	{
		if (theParams.mElementVector.size() == 3)
		{
			FontLayer* aLayer;
			int aUseAlphaCorrection = 0;
			if (DataToLayer(theParams.mElementVector[1], &aLayer) && DataToInt(theParams.mElementVector[2], &aUseAlphaCorrection))
				aLayer->mUseAlphaCorrection = aUseAlphaCorrection != 0;
			else
				invalidParamFormat = true;
		}
		else
			invalidNumParams = true;
	}
	else
	{
		Error(L"Unknown Command");
		return false;
	}

	if (invalidNumParams)
	{
		Error(L"Invalid Number of Parameters");
		return false;
	}

	if (invalidParamFormat)
	{
		Error(L"Invalid Paramater Type");
		return false;
	}

	if (literalError)
	{
		Error(L"Undefined Value");
		return false;
	}

	if (sizeMismatch)
	{
		Error(L"List Size Mismatch");
		return false;
	}

	return true;
}

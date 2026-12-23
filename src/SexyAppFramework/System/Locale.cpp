//
//  Locale.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"

namespace Sexy
{
namespace Locale
{

extern std::string gLocaleString;
extern const std::ctype<char>* gCharCtype;
extern const std::ctype<wchar_t>* gWCharCtype;
extern SexyString gGrouping;
extern SexyString gThousandSep;

/////////////// Settings ///////////////

void SetSeperators(const SexyString& theGrouping, const SexyString& theSeperator)
{
	gGrouping = theGrouping;
	gThousandSep = theSeperator;
}

void SetLocale(const SexyString& theLocale)
{
	gLocaleString = WStringToString(theLocale);
	gGrouping = _S("3");
	gThousandSep = _S(',');
}

/////////////// Case conversion ///////////////

std::string StringToUpper(const std::string& theString)
{
	std::string outStr;
	outStr.reserve(theString.length());
	for (size_t i = 0; i < theString.length(); i++)
		outStr.push_back(gCharCtype->toupper(theString[i]));
	return outStr;
}

std::wstring StringToUpper(const std::wstring& theString)
{
	std::wstring outStr;
	outStr.reserve(theString.length());
	for (size_t i = 0; i < theString.length(); i++)
		outStr.push_back(gWCharCtype->toupper(theString[i]));
	return outStr;
}

std::string StringToLower(const std::string& theString)
{
	std::string outStr;
	outStr.reserve(theString.length());
	for (size_t i = 0; i < theString.length(); i++)
		outStr.push_back(gCharCtype->tolower(theString[i]));
	return outStr;
}

std::wstring StringToLower(const std::wstring& theString)
{
	std::wstring outStr;
	outStr.reserve(theString.length());
	for (size_t i = 0; i < theString.length(); i++)
		outStr.push_back(gWCharCtype->tolower(theString[i]));
	return outStr;
}

bool isalnum(const char theChar)
{
	return gCharCtype->is(std::ctype_base::alnum, theChar);
}

bool isalnum(const wchar_t theChar)
{
	return gWCharCtype->is(std::ctype_base::alnum, theChar);
}

/////////////// Number formatting ///////////////

SexyString UCommaSeparate(unsigned int theValue)
{
	if (theValue == 0)
		return _S("0");

	std::string aGrouping = SexyStringToString(gGrouping);
	unsigned char aGroupChar = aGrouping.c_str()[0];
	unsigned char aGroupSize = aGroupChar > '0' ? aGroupChar - '0' : 0;

	wchar_t aBuffer[64];
	wchar_t* anEnd = aBuffer + 64;
	wchar_t* aPtr = anEnd;
	if (aGroupSize)
	{
		wchar_t aSeparator = gThousandSep[0];
		if (aSeparator == 0)
			aSeparator = 0xA0;
		unsigned char aCount = 0;
		do
		{
			*--aPtr = theValue % 10 + L'0';
			theValue /= 10;
			if (theValue && ++aCount == aGroupSize)
			{
				*--aPtr = aSeparator;
				aCount = 0;
			}
		} while (theValue);
	}
	else
	{
		do
		{
			*--aPtr = theValue % 10 + L'0';
			theValue /= 10;
		} while (theValue);
	}
	return SexyString(aPtr, anEnd - aPtr);
}

SexyString UCommaSeparate64(uint64 theValue)
{
	if (theValue == 0)
		return _S("0");

	std::string aGrouping = SexyStringToString(gGrouping);
	const unsigned char* aGroupingStr = (const unsigned char*)aGrouping.c_str();

	wchar_t aBuffer[128];
	wchar_t* anEnd = aBuffer + 128;
	wchar_t* aPtr = anEnd;
	if ((unsigned char)(*aGroupingStr - 1) < 0xFE)
	{
		wchar_t aSeparator = gThousandSep[0];
		unsigned int aCount = 0;
		do
		{
			*--aPtr = theValue % 10 + L'0';
			theValue /= 10;
			if (theValue && ++aCount == *aGroupingStr)
			{
				*--aPtr = aSeparator;
				aCount = 0;
				aGroupingStr += aGroupingStr[1] != 0;
			}
		} while (theValue);
	}
	else
	{
		do
		{
			*--aPtr = theValue % 10 + L'0';
			theValue /= 10;
		} while (theValue);
	}
	return SexyString(aPtr, anEnd - aPtr);
}

SexyString CommaSeparate(int theValue)
{
	if (theValue < 0)
		return _S("-") + UCommaSeparate(-theValue);
	return UCommaSeparate(theValue);
}

SexyString CommaSeparate64(int64 theValue)
{
	if (theValue < 0)
		return _S("-") + UCommaSeparate64(-theValue);
	return UCommaSeparate64(theValue);
}

} // namespace Locale
} // namespace Sexy

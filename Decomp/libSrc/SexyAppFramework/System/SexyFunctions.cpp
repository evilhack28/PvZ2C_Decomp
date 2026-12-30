//
//  SexyFunctions.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/MTRand.h"
#include "SexyAppFramework/IFileDriver.h"
#include "SexyAppFramework/PakLib/PakInterface.h"
#include "SexyAppFramework/SexyThread.h"

#include <EASTL/algorithm.h>

#include <pthread.h>
#include <sched.h>

bool isws(wchar_t theChar);
std::string char2hex(char theChar);

/////////////// Paths ///////////////

template<typename CharType>
const CharType* GetFileName_(const CharType* inPath);

namespace Sexy
{

template<typename CharType>
static std::basic_string<CharType> GetFileNameString_(const std::basic_string<CharType>& thePath, bool noExtension)
{
	const CharType* aName = GetFileName_(thePath.c_str());
	if (aName == NULL)
		return std::basic_string<CharType>();

	if (noExtension)
	{
		const CharType* aDot = StringReverseFindAnyOfWithCase(aName, CharConv<CharType>::Str(".").c_str());
		if (aDot != NULL)
			return std::basic_string<CharType>(aName, aDot - aName);
	}
	return aName;
}

std::string GetFileName(const std::string& thePath, bool noExtension)
{
	return GetFileNameString_(thePath, noExtension);
}

std::wstring GetFileName(const std::wstring& thePath, bool noExtension)
{
	return GetFileNameString_(thePath, noExtension);
}

template<typename StringType, typename ConvFunc>
static StringType GetFileExt_(const StringType& inPath, bool withPeriod)
{
	size_t aDotPos = inPath.rfind(ConvFunc::Char('.'));
	if (aDotPos == StringType::npos)
		return ConvFunc::Str("");

	if (!withPeriod)
		aDotPos++;
	return inPath.substr(aDotPos);
}

std::string GetFileExt(std::string& inPath, bool withPeriod)
{
	return GetFileExt_<std::string, CharToCharFunc>(inPath, withPeriod);
}

std::wstring GetFileExt(std::wstring& inPath, bool withPeriod)
{
	return GetFileExt_<std::wstring, CharToWCharFunc>(inPath, withPeriod);
}

const SexyString GetFileExt(const SexyString& theFileName, bool withPeriod)
{
	int aDotPos = theFileName.rfind(_S('.'));
	if (aDotPos == -1)
		return _S("");

	if (!withPeriod)
		aDotPos++;
	return theFileName.substr(aDotPos);
}

const char* GetFileName(const char* inPath)
{
	return GetFileName_(inPath);
}

const wchar_t* GetFileName(const wchar_t* inPath)
{
	return GetFileName_(inPath);
}

template<typename CharType>
static const CharType* GetFileNameSafe_(const CharType* inPath)
{
	const CharType* aName = GetFileName_(inPath);
	if (aName == NULL)
		return GetEmptyString<CharType>();
	return aName;
}

const char* GetFileNameSafe(const char* inPath)
{
	return GetFileNameSafe_(inPath);
}

const wchar_t* GetFileNameSafe(const wchar_t* inPath)
{
	return GetFileNameSafe_(inPath);
}

template<typename StringType, typename ConvFunc>
static StringType GetFileDirString_(const StringType& thePath, bool withSlash)
{
	int aLastBackslash = thePath.rfind(ConvFunc::Char('\\'));
	int aLastSlash = thePath.rfind(ConvFunc::Char('/'));
	int aLastDirPos = eastl::max_alt(aLastBackslash, aLastSlash);
	if (aLastDirPos == -1)
		return ConvFunc::Str("");

	if (withSlash)
		aLastDirPos++;
	return thePath.substr(0, aLastDirPos);
}

std::string GetFileDir(const std::string& thePath, bool withSlash)
{
	return GetFileDirString_<std::string, CharToCharFunc>(thePath, withSlash);
}

std::wstring GetFileDir(const std::wstring& thePath, bool withSlash)
{
	return GetFileDirString_<std::wstring, CharToWCharFunc>(thePath, withSlash);
}

void MkDir(const std::string& theDir)
{
	gFileDriver->MakeFolders(theDir);
}

void MkDir(const std::wstring& theDir)
{
	gFileDriver->MakeFolders(theDir);
}

std::string GetAppDataFolder()
{
	return gFileDriver->GetSaveDataPath();
}

void SetAppDataFolder(const std::string& thePath)
{
}

std::string GetCurDir()
{
	return gFileDriver->GetCurPath();
}

bool Deltree(const std::string& thePath)
{
	return gFileDriver->DeleteTree(thePath);
}

bool FileExists(const std::string& theFileName, bool* isFolder)
{
	return gFileDriver->FileExists(theFileName, isFolder);
}

bool FileExists(const std::wstring& theFileName, bool* isFolder)
{
	return gFileDriver->FileExists(theFileName, isFolder);
}

FileTime GetFileDate(const std::string& theFileName)
{
	return gFileDriver->GetFileTime(theFileName);
}

FileTime GetFileDate(const std::wstring& theFileName)
{
	return gFileDriver->GetFileTime(theFileName);
}

std::string RemoveTrailingSlash(const std::string& theDirectory)
{
	int aLen = theDirectory.length();

	if ((aLen > 0) && ((theDirectory[aLen - 1] == '\\') || (theDirectory[aLen - 1] == '/')))
		return theDirectory.substr(0, aLen - 1);
	else
		return theDirectory;
}

std::wstring RemoveTrailingSlash(const std::wstring& theDirectory)
{
	int aLen = theDirectory.length();

	if ((aLen > 0) && ((theDirectory[aLen - 1] == L'\\') || (theDirectory[aLen - 1] == L'/')))
		return theDirectory.substr(0, aLen - 1);
	else
		return theDirectory;
}

std::string AddTrailingSlash(const std::string& theDirectory, bool backSlash)
{
	if (!theDirectory.empty())
	{
		char aChar = theDirectory[theDirectory.length() - 1];
		if (aChar != '\\' && aChar != '/')
			return theDirectory + (backSlash ? '\\' : '/');
		else
			return theDirectory;
	}
	else
		return "";
}

std::wstring AddTrailingSlash(const std::wstring& theDirectory, bool backSlash)
{
	if (!theDirectory.empty())
	{
		wchar_t aChar = theDirectory[theDirectory.length() - 1];
		if (aChar != L'\\' && aChar != L'/')
			return theDirectory + (backSlash ? L'\\' : L'/');
		else
			return theDirectory;
	}
	else
		return L"";
}

template<typename StringType, typename ConvFunc>
static StringType GetPathFrom_(const StringType& theRelPath, const StringType& theDir)
{
	StringType aDriveString;
	StringType aNewPath = theDir;

	if (theRelPath.length() >= 2 && theRelPath[1] == ConvFunc::Char(':'))
		return theRelPath;

	typename StringType::value_type aSlashChar = ConvFunc::Char('/');

	if (theRelPath.find(ConvFunc::Char('\\')) != StringType::npos || theDir.find(ConvFunc::Char('\\')) != StringType::npos)
		aSlashChar = ConvFunc::Char('\\');

	if (aNewPath.length() >= 2 && aNewPath[1] == ':')
	{
		aDriveString = aNewPath.substr(0, 2);
		aNewPath.erase(aNewPath.begin(), aNewPath.begin() + 2);
	}

	if (aNewPath.length() > 0 && aNewPath[aNewPath.length() - 1] != ConvFunc::Char('\\') && aNewPath[aNewPath.length() - 1] != ConvFunc::Char('/'))
		aNewPath += aSlashChar;

	StringType aTempRelPath = theRelPath;
	StringType aSlashes = ConvFunc::Str("\\/");
	StringType aDotDot = ConvFunc::Str("..");

	for (;;)
	{
		if (aNewPath.length() == 0)
			break;

		size_t aFirstSlash = aTempRelPath.find_first_of(aSlashes);
		if (aFirstSlash == StringType::npos)
			break;

		StringType aChDir = aTempRelPath.substr(0, aFirstSlash);
		aTempRelPath.erase(aTempRelPath.begin(), aTempRelPath.begin() + aFirstSlash + 1);

		if (aChDir.compare(ConvFunc::Str("..")) == 0)
		{
			size_t aLastDirStart = aNewPath.find_last_of(aSlashes, aNewPath.length() ? aNewPath.length() - 2 : StringType::npos);
			aLastDirStart = (aLastDirStart == StringType::npos) ? 0 : aLastDirStart + 1;

			StringType aLastDir = aNewPath.substr(aLastDirStart, aNewPath.length() - aLastDirStart - 1);
			if (aLastDir.compare(aDotDot) == 0)
			{
				aNewPath += aDotDot;
				aNewPath += aSlashChar;
			}
			else
			{
				aNewPath.erase(aNewPath.begin() + aLastDirStart, aNewPath.end());
			}
		}
		else if (aChDir.compare(ConvFunc::Str("")) == 0)
		{
			aNewPath = aSlashChar;
			break;
		}
		else if (aChDir.compare(ConvFunc::Str(".")) != 0)
		{
			aNewPath += aChDir + aSlashChar;
			break;
		}
	}

	aNewPath = aDriveString + aNewPath + aTempRelPath;

	if (aSlashChar == ConvFunc::Char('/'))
	{
		for (;;)
		{
			int aSlashPos = aNewPath.find(ConvFunc::Char('\\'));
			if (aSlashPos == -1)
				break;
			aNewPath[aSlashPos] = ConvFunc::Char('/');
		}
	}
	else
	{
		for (;;)
		{
			int aSlashPos = aNewPath.find(ConvFunc::Char('/'));
			if (aSlashPos == -1)
				break;
			aNewPath[aSlashPos] = ConvFunc::Char('\\');
		}
	}

	return aNewPath;
}

std::string GetPathFrom(const std::string& theRelPath, const std::string& theDir)
{
	return GetPathFrom_<std::string, CharToCharFunc>(theRelPath, theDir);
}

std::wstring GetPathFrom(const std::wstring& theRelPath, const std::wstring& theDir)
{
	return GetPathFrom_<std::wstring, CharToWCharFunc>(theRelPath, theDir);
}

std::string GetFullPath(const std::string& theRelPath)
{
	return GetPathFrom(theRelPath, GetCurDir());
}

std::string GetAppFullPath(const std::string& theAppRelPath)
{
	return GetPathFrom(theAppRelPath, gFileDriver->GetLoadDataPath());
}

/////////////// String conversion ///////////////

SexyString StringToSexyString(const std::string& theString)
{
	return StringToWString(theString);
}

SexyString ToSexyString(const std::string& theString)
{
	return StringToSexyString(theString);
}

SexyString ToSexyString(const std::wstring& theString)
{
	return WStringToSexyString(theString);
}

SexyString WStringToSexyString(const std::wstring& theString)
{
	return theString;
}

std::string SexyStringToString(const SexyString& theString)
{
	return WStringToString(theString);
}

std::string WStringToUTF8String(const std::wstring& theString)
{
	std::string aTemp;
	for (size_t i = 0; i < theString.length(); ++i)
	{
		const unsigned int c = (unsigned int)theString[i];
		if (c < 0x80)
		{
			aTemp.push_back((unsigned char)c);
		}
		else if (c < 0x800)
		{
			aTemp.push_back((unsigned char)(0xC0 | (c >> 6)));
			aTemp.push_back((unsigned char)(0x80 | (c & 0x3F)));
		}
		else if (c < 0x10000)
		{
			aTemp.push_back((unsigned char)(0xE0 | c >> 12));
			aTemp.push_back((unsigned char)(0x80 | ((c >> 6) & 0x3F)));
			aTemp.push_back((unsigned char)(0x80 | (c & 0x3F)));
		}
		else if (c < 0x110000)
		{
			aTemp.push_back((unsigned char)(0xF0 | (c >> 18)));
			aTemp.push_back((unsigned char)(0x80 | ((c >> 12) & 0x3F)));
			aTemp.push_back((unsigned char)(0x80 | ((c >> 6) & 0x3F)));
			aTemp.push_back((unsigned char)(0x80 | (c & 0x3F)));
		}
	}
	return aTemp;
}

std::string WStringToString(const std::wstring& theString, bool* isValid)
{
	std::string aString;
	if (isValid)
	{
		*isValid = true;
		aString.reserve(theString.length());
		for (int i = 0; i < (int)theString.length(); i++)
		{
			wchar_t c = theString[i];
			if (*isValid)
				*isValid = c <= 0xFF;
			aString += (char)c;
		}
	}
	else
	{
		aString.reserve(theString.length());
		size_t i = 0;
		while ((int)i < (int)theString.length())
		{
			wchar_t c = theString[i];
			i++;
			aString += (char)c;
		}
	}
	return aString;
}

std::wstring SexyStringToWString(const SexyString& theString)
{
	return theString;
}

std::string ToString(const std::string& theString)
{
	return theString;
}

std::string ToString(const std::wstring& theString)
{
	return WStringToString(theString);
}

std::wstring ToWString(const std::string& theString)
{
	return StringToWString(theString);
}

std::wstring ToWString(const std::wstring& theString)
{
	return theString;
}

template<typename CharType>
static bool StringToInt64_(const CharType* inStrToParse, int64* outInt64Val)
{
	static const CharType sMinus = CharConv<CharType>::Char('-');
	static const CharType s0 = CharConv<CharType>::Char('0');
	static const CharType s9 = CharConv<CharType>::Char('9');
	static const CharType sA = CharConv<CharType>::Char('A');
	static const CharType sF = CharConv<CharType>::Char('F');
	static const CharType sa = CharConv<CharType>::Char('a');
	static const CharType sf = CharConv<CharType>::Char('f');
	static const CharType sX = CharConv<CharType>::Char('X');
	static const CharType sx = CharConv<CharType>::Char('x');

	*outInt64Val = 0;

	if (*inStrToParse == GetStringTerminator<CharType>())
		return false;

	bool isNeg = false;
	int aRadix = 10;

	int i = 0;
	if (*inStrToParse == sMinus)
	{
		isNeg = true;
		i++;
		inStrToParse++;
	}

	for (; *inStrToParse != GetStringTerminator<CharType>(); inStrToParse++, i++)
	{
		CharType aChar = *inStrToParse;

		if ((aRadix == 10) && (aChar >= s0) && (aChar <= s9))
			*outInt64Val = (*outInt64Val * 10) + (aChar - s0);
		else if ((aRadix == 0x10) &&
			(((aChar >= s0) && (aChar <= s9)) ||
			 ((aChar >= sA) && (aChar <= sF)) ||
			 ((aChar >= sa) && (aChar <= sf))))
		{
			if (aChar <= s9)
				*outInt64Val = (*outInt64Val * 0x10) + (aChar - s0);
			else if (aChar <= sF)
				*outInt64Val = (*outInt64Val * 0x10) + (aChar - sA) + 0x0A;
			else
				*outInt64Val = (*outInt64Val * 0x10) + (aChar - sa) + 0x0A;
		}
		else if (((aChar == sx) || (aChar == sX)) && (i == 1) && (*outInt64Val == 0))
		{
			aRadix = 0x10;
		}
		else
		{
			*outInt64Val = 0;
			return false;
		}
	}

	if (isNeg)
		*outInt64Val = -*outInt64Val;

	return true;
}

template<typename CharType>
static bool StringToInt_(const CharType* inStrToParse, int32* outIntVal)
{
	int64 aVal = 0;
	bool aResult = StringToInt64_(inStrToParse, &aVal);
	if (aResult)
		*outIntVal = (int32)aVal;
	return aResult;
}

template<typename CharType>
static bool StringToDouble_(const CharType* inStrToParse, double* outDoubleVal)
{
	static const CharType sMinus = CharConv<CharType>::Char('-');
	static const CharType s0 = CharConv<CharType>::Char('0');
	static const CharType s9 = CharConv<CharType>::Char('9');
	static const CharType sDot = CharConv<CharType>::Char('.');
	static const CharType sf = CharConv<CharType>::Char('f');

	*outDoubleVal = 0.0;

	if (*inStrToParse == GetStringTerminator<CharType>())
		return false;

	bool isNeg = false;

	if (*inStrToParse == sMinus)
	{
		isNeg = true;
		inStrToParse++;
	}

	for (; *inStrToParse != GetStringTerminator<CharType>(); inStrToParse++)
	{
		if ((*inStrToParse >= s0) && (*inStrToParse <= s9))
			*outDoubleVal = (*outDoubleVal * 10) + (*inStrToParse - s0);
		else if (*inStrToParse == sDot)
		{
			inStrToParse++;
			break;
		}
		else if ((*inStrToParse == sf) && (inStrToParse[1] == GetStringTerminator<CharType>()))
		{
			inStrToParse++;
			break;
		}
		else
		{
			*outDoubleVal = 0.0;
			return false;
		}
	}

	double aMult = 0.1;
	for (; *inStrToParse != GetStringTerminator<CharType>(); inStrToParse++)
	{
		if ((*inStrToParse >= s0) && (*inStrToParse <= s9))
		{
			*outDoubleVal += (*inStrToParse - s0) * aMult;
			aMult /= 10.0;
		}
		else if ((*inStrToParse == sf) && (inStrToParse[1] == GetStringTerminator<CharType>()))
			break;
		else
		{
			*outDoubleVal = 0.0;
			return false;
		}
	}

	if (isNeg)
		*outDoubleVal = -*outDoubleVal;

	return true;
}

template<typename CharType>
static bool StringToBool_(const CharType* inStrToParse, bool* outBoolVal)
{
	static const typename CharConv<CharType>::StringType sTrue = CharConv<CharType>::Str("true");
	static const typename CharConv<CharType>::StringType sFalse = CharConv<CharType>::Str("false");

	if (StringEqualNoCase(inStrToParse, sTrue.c_str()))
	{
		*outBoolVal = true;
		return true;
	}

	if (StringEqualNoCase(inStrToParse, sFalse.c_str()))
	{
		*outBoolVal = false;
		return true;
	}

	return false;
}

bool StringToBool(const char* inStrToParse, bool* outBoolVal)
{
	return StringToBool_(inStrToParse, outBoolVal);
}

bool StringToBool(const wchar_t* inStrToParse, bool* outBoolVal)
{
	return StringToBool_(inStrToParse, outBoolVal);
}

bool StringToInt(const char* inStrToParse, int32* outIntVal)
{
	return StringToInt_(inStrToParse, outIntVal);
}

bool StringToInt(const wchar_t* inStrToParse, int32* outIntVal)
{
	return StringToInt_(inStrToParse, outIntVal);
}

bool StringToInt64(const char* inStrToParse, int64* outInt64Val)
{
	return StringToInt64_(inStrToParse, outInt64Val);
}

bool StringToInt64(const wchar_t* inStrToParse, int64* outInt64Val)
{
	return StringToInt64_(inStrToParse, outInt64Val);
}

bool StringToDouble(const char* inStrToParse, double* outDoubleVal)
{
	return StringToDouble_(inStrToParse, outDoubleVal);
}

bool StringToDouble(const wchar_t* inStrToParse, double* outDoubleVal)
{
	return StringToDouble_(inStrToParse, outDoubleVal);
}

/////////////// Case conversion ///////////////

std::string Upper(const std::string& theData)
{
	std::string aString = theData;
	std::transform(aString.begin(), aString.end(), aString.begin(), toupper);
	return aString;
}

std::string Lower(const std::string& theData)
{
	std::string aString = theData;
	std::transform(aString.begin(), aString.end(), aString.begin(), tolower);
	return aString;
}

std::wstring Lower(const std::wstring& theData)
{
	std::wstring aString = theData;
	std::transform(aString.begin(), aString.end(), aString.begin(), (int (*)(int))towlower);
	return aString;
}

std::wstring Upper(const std::wstring& theData)
{
	std::wstring aString = theData;
	std::transform(aString.begin(), aString.end(), aString.begin(), (int (*)(int))towupper);
	return aString;
}

std::string StringToUpper(const std::string& theString)
{
	std::string aString;
	aString.reserve(theString.length());
	for (unsigned int i = 0; i < theString.length(); i++)
		aString += toupper((unsigned char)theString[i]);
	return aString;
}

std::wstring StringToUpper(const std::wstring& theString)
{
	std::wstring aString;
	aString.reserve(theString.length());
	for (unsigned int i = 0; i < theString.length(); i++)
		aString += towupper(theString[i]);
	return aString;
}

std::string StringToLower(const std::string& theString)
{
	std::string aString;
	aString.reserve(theString.length());
	for (unsigned int i = 0; i < theString.length(); i++)
		aString += tolower((unsigned char)theString[i]);
	return aString;
}

std::wstring StringToLower(const std::wstring& theString)
{
	std::wstring aString;
	aString.reserve(theString.length());
	for (unsigned int i = 0; i < theString.length(); i++)
		aString += towlower(theString[i]);
	return aString;
}

int StrFindNoCase(const char* theStr, const char* theFind)
{
	int p1, p2;
	int cp = 0;
	const int len1 = (int)strlen(theStr);
	const int len2 = (int)strlen(theFind);
	while (cp < len1)
	{
		p1 = cp;
		p2 = 0;
		while (p1 < len1 && p2 < len2)
		{
			if (tolower(theStr[p1]) != tolower(theFind[p2]))
				break;

			p1++;
			p2++;
		}
		if (p2 == len2)
			return p1 - len2;

		cp++;
	}

	return -1;
}

bool StrPrefixNoCase(const char* theStr, const char* thePrefix, int maxLength)
{
	int i;
	char c1 = 0, c2 = 0;
	for (i = 0; i < maxLength; i++)
	{
		c1 = tolower(*theStr++);
		c2 = tolower(*thePrefix++);

		if (c1 == 0 || c2 == 0)
			break;

		if (c1 != c2)
			return false;
	}

	return c2 == 0 || i == maxLength;
}

std::wstring StringToWString(const std::string& theString)
{
	std::wstring aString;
	aString.reserve(theString.length());
	for (size_t i = 0; i < theString.length(); i++)
		aString += (unsigned char)theString[i];
	return aString;
}

/////////////// Trimming ///////////////

std::string Trim(const std::string& theString)
{
	int aStartPos = 0;
	while (aStartPos < (int)theString.length() && isspace((unsigned char)theString[aStartPos]))
		aStartPos++;

	int anEndPos = theString.length() - 1;
	while (anEndPos >= 0 && isspace((unsigned char)theString[anEndPos]))
		anEndPos--;

	return theString.substr(aStartPos, anEndPos - aStartPos + 1);
}

std::wstring Trim(const std::wstring& theString)
{
	int aStartPos = 0;
	while (aStartPos < (int)theString.length() && isws(theString[aStartPos]))
		aStartPos++;

	int anEndPos = theString.length() - 1;
	while (anEndPos >= 0 && isws(theString[anEndPos]))
		anEndPos--;

	return theString.substr(aStartPos, anEndPos - aStartPos + 1);
}

/////////////// String search ///////////////

template<typename CharType>
static const CharType* StringFindAnyOfWithCase_(const CharType* inStrToTest, const CharType* inCharsToLookFor)
{
	for (; *inStrToTest != GetStringTerminator<CharType>(); inStrToTest++)
	{
		for (const CharType* aChar = inCharsToLookFor; *aChar != GetStringTerminator<CharType>(); aChar++)
		{
			if (*inStrToTest == *aChar)
				return inStrToTest;
		}
	}
	return NULL;
}

template<typename CharType>
static const CharType* StringReverseFindAnyOfWithCase_(const CharType* inStrToTest, const CharType* inCharsToLookFor)
{
	const CharType* aStr = inStrToTest + StringLength(inStrToTest) - 1;
	for (; aStr >= inStrToTest; aStr--)
	{
		for (const CharType* aChar = inCharsToLookFor; *aChar != GetStringTerminator<CharType>(); aChar++)
		{
			if (*aStr == *aChar)
				return aStr;
		}
	}
	return NULL;
}

const char* StringFindAnyOfWithCase(const char* inStrToTest, const char* inCharsToLookFor)
{
	return StringFindAnyOfWithCase_(inStrToTest, inCharsToLookFor);
}

const char* StringFindAnyOfWithCase(const char* inStrToTest, const std::string& inCharsToLookFor)
{
	return StringFindAnyOfWithCase_(inStrToTest, inCharsToLookFor.c_str());
}

const std::string StringFindAnyOfWithCase(const std::string& inStrToTest, const std::string& inCharsToLookFor)
{
	return StringFindAnyOfWithCase_(inStrToTest.c_str(), inCharsToLookFor.c_str());
}

const wchar_t* StringFindAnyOfWithCase(const wchar_t* inStrToTest, const wchar_t* inCharsToLookFor)
{
	return StringFindAnyOfWithCase_(inStrToTest, inCharsToLookFor);
}

const wchar_t* StringFindAnyOfWithCase(const wchar_t* inStrToTest, const std::wstring& inCharsToLookFor)
{
	return StringFindAnyOfWithCase_(inStrToTest, inCharsToLookFor.c_str());
}

const std::wstring StringFindAnyOfWithCase(const std::wstring& inStrToTest, const std::wstring& inCharsToLookFor)
{
	return StringFindAnyOfWithCase_(inStrToTest.c_str(), inCharsToLookFor.c_str());
}

const char* StringReverseFindAnyOfWithCase(const char* inStrToTest, const char* inCharsToLookFor)
{
	return StringReverseFindAnyOfWithCase_(inStrToTest, inCharsToLookFor);
}

const wchar_t* StringReverseFindAnyOfWithCase(const wchar_t* inStrToTest, const wchar_t* inCharsToLookFor)
{
	return StringReverseFindAnyOfWithCase_(inStrToTest, inCharsToLookFor);
}

char* StringCopy(char* outDest, size_t inDestSizeChars, const char* inSrc, int32 inNumCharsToCopy)
{
	if (inDestSizeChars == 0)
		return outDest;

	if (inSrc == NULL)
	{
		*outDest = 0;
		return outDest;
	}

	size_t aNumChars = inNumCharsToCopy == SEXY_STR_DETECT_LEN ? strlen(inSrc) : inNumCharsToCopy;
	aNumChars = eastl::min_alt(aNumChars, inDestSizeChars - 1);
	memcpy(outDest, inSrc, aNumChars * sizeof(char));
	outDest[aNumChars] = 0;
	return outDest;
}

wchar_t* StringCopy(wchar_t* outDest, size_t inDestSizeChars, const wchar_t* inSrc, int32 inNumCharsToCopy)
{
	if (inDestSizeChars == 0)
		return outDest;

	if (inSrc == NULL)
	{
		*outDest = 0;
		return outDest;
	}

	size_t aNumChars = inNumCharsToCopy == SEXY_STR_DETECT_LEN ? wcslen(inSrc) : inNumCharsToCopy;
	aNumChars = eastl::min_alt(aNumChars, inDestSizeChars - 2);
	memcpy(outDest, inSrc, aNumChars * sizeof(wchar_t));
	outDest[aNumChars] = 0;
	return outDest;
}

/////////////// Time ///////////////

time_t GetTimegm(struct tm* tm)
{
	if (tm == NULL)
		return -1;
	return mktime(tm) + GetBJTimeOffset();
}

time_t GetBJTimeOffset()
{
	return 28800;
}

/////////////// String vectors ///////////////

std::vector<std::string> SplitStringToVector(const std::string& inStr, const char inDelim)
{
	std::string aToken;
	std::stringstream aStream(inStr);
	std::vector<std::string> aResult;
	while (std::getline(aStream, aToken, inDelim))
		aResult.push_back(aToken);
	return aResult;
}

std::string JoinStringVector(const std::vector<std::string>& inStrVec, const std::string& inSep)
{
	std::stringstream aStream;
	size_t aSize = inStrVec.size();
	for (size_t i = 0; i < aSize; i++)
	{
		aStream << inStrVec[i];
		if (i < aSize - 1)
			aStream << inSep;
	}
	return aStream.str();
}

void TrimStringVector(std::vector<std::string>& ioStrVec)
{
	std::vector<std::string>::iterator anItr = ioStrVec.begin();
	std::vector<std::string>::iterator anEnd = ioStrVec.end();
	for (; anItr != anEnd; ++anItr)
	{
		std::string& aStr = *anItr;
		aStr = Trim(aStr);
	}
}

std::vector<std::string> StringArrayToStringVector(const char* inNullTerminatedStrArray[])
{
	std::vector<std::string> aResult;
	for (; *inNullTerminatedStrArray != NULL; inNullTerminatedStrArray++)
		aResult.push_back(*inNullTerminatedStrArray);
	return aResult;
}

std::vector<std::string> StringVectorIntersection(const std::vector<std::string>& inVecA, const std::vector<std::string>& inVecB)
{
	std::vector<std::string> aResult;
	std::map<std::string, bool> aMap;
	for (std::vector<std::string>::const_iterator anItr = inVecA.begin(); anItr != inVecA.end(); ++anItr)
		aMap[*anItr] = true;
	for (std::vector<std::string>::const_iterator anItr = inVecB.begin(); anItr != inVecB.end(); ++anItr)
	{
		if (aMap.find(*anItr) != aMap.end())
			aResult.push_back(*anItr);
	}
	return aResult;
}

/////////////// Formatting ///////////////

std::string vformat(const char* fmt, va_list argPtr)
{
	const int bufSize = 161;
	char stackBuffer[bufSize];
	int attemptedSize = bufSize - 1;

	va_list argPtr2;
	va_copy(argPtr2, argPtr);
	int numChars = vsnprintf(stackBuffer, attemptedSize, fmt, argPtr2);
	if (numChars >= 0 && numChars < attemptedSize)
	{
		stackBuffer[numChars] = '\0';
		return stackBuffer;
	}

	attemptedSize = numChars + 1;
	std::vector<char> heapBuffer(attemptedSize);
	va_copy(argPtr2, argPtr);
	vsnprintf(&heapBuffer[0], attemptedSize, fmt, argPtr2);
	return &heapBuffer[0];
}

std::wstring vformat(const wchar_t* fmt, va_list argPtr)
{
	const int bufSize = 161;
	wchar_t stackBuffer[bufSize];
	int attemptedSize = bufSize - 1;

	va_list argPtr2;
	va_copy(argPtr2, argPtr);
	int numChars = vswprintf(stackBuffer, attemptedSize, fmt, argPtr2);
	if (numChars >= 0 && numChars <= attemptedSize)
	{
		stackBuffer[numChars] = L'\0';
		return stackBuffer;
	}

	std::vector<wchar_t> heapBuffer;
	attemptedSize = 512;
	do
	{
		attemptedSize *= 2;
		heapBuffer.resize(attemptedSize);
		va_copy(argPtr2, argPtr);
		numChars = vswprintf(&heapBuffer[0], attemptedSize, fmt, argPtr2);
	} while (numChars < 0);
	return &heapBuffer[0];
}

std::string StrFormat(const char* fmt ...)
{
	va_list argList;
	va_start(argList, fmt);
	std::string result = vformat(fmt, argList);
	va_end(argList);

	return result;
}

std::wstring StrFormat(const wchar_t* fmt ...)
{
	va_list argList;
	va_start(argList, fmt);
	std::wstring result = vformat(fmt, argList);
	va_end(argList);

	return result;
}

void OutputDebugStrF(const char* fmt ...)
{
}

void OutputDebugStrF(const wchar_t* fmt ...)
{
}

SexyString CommaSeparate(int theValue)
{
	return Locale::CommaSeparate(theValue);
}

SexyString UCommaSeparate(unsigned int theValue)
{
	return Locale::UCommaSeparate(theValue);
}

SexyString CommaSeparate64(int64 theValue)
{
	return Locale::CommaSeparate64(theValue);
}

SexyString UCommaSeparate64(uint64 theValue)
{
	return Locale::UCommaSeparate(theValue);
}

SexyString UTF8StringToSexyString(const std::string& theString)
{
	return UTF8StringToWString(theString);
}

std::string SexyStringToUTF8String(const SexyString& theString)
{
	return WStringToUTF8String(theString);
}

std::wstring UTF8StringToWString(const std::string& theString)
{
	std::wstring aString;
	int aLen = theString.length();
	const char* aPtr = theString.c_str();
	const char* anEndPtr = aPtr + aLen;
	wchar_t aChar;

	while (aPtr < anEndPtr && aLen > 0)
	{
		int aNumChars = GetNextUTF8CharFromStream(&aPtr, aLen, &aChar);
		if (aNumChars == 0)
			break;

		aLen -= aNumChars;
		aString += aChar;
	}

	return aString;
}

/////////////// Encoding ///////////////

std::string Evaluate(const std::string& theString, const DefinesMap& theDefinesMap)
{
	std::string anEvaluatedString = theString;

	for (;;)
	{
		int aPercentPos = anEvaluatedString.find('%');

		if (aPercentPos == std::string::npos)
			break;

		int aSecondPercentPos = anEvaluatedString.find('%', aPercentPos + 1);
		if (aSecondPercentPos == std::string::npos)
			break;

		std::string aName = anEvaluatedString.substr(aPercentPos + 1, aSecondPercentPos - aPercentPos - 1);

		std::string aValue;
		DefinesMap::const_iterator anItr = theDefinesMap.find(aName);
		if (anItr != theDefinesMap.end())
			aValue = anItr->second;
		else
			aValue = "";

		anEvaluatedString.erase(anEvaluatedString.begin() + aPercentPos, anEvaluatedString.begin() + aSecondPercentPos + 1);
		anEvaluatedString.insert(anEvaluatedString.begin() + aPercentPos, aValue.begin(), aValue.begin() + aValue.length());
	}

	return anEvaluatedString;
}

bool WriteUTF8XMLFile(FILE* fp, const std::wstring& theData, bool includePreamble)
{
	uchar aByte = 0xEF;
	if (fwrite(&aByte, 1, 1, fp) != 1)
		return false;
	aByte = 0xBB;
	if (fwrite(&aByte, 1, 1, fp) != 1)
		return false;
	aByte = 0xBF;
	if (fwrite(&aByte, 1, 1, fp) != 1)
		return false;

	if (includePreamble)
	{
		std::string aPreamble = "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n";
		if (fwrite(aPreamble.c_str(), 1, aPreamble.length(), fp) != aPreamble.length())
			return false;
	}

	for (int i = 0; i < (int)theData.length(); i++)
	{
		uint c = theData[i];
		if (c < 0x80)
		{
			uchar b1 = c;
			if (fwrite(&b1, 1, 1, fp) != 1)
				return false;
		}
		else if (c < 0x800)
		{
			uchar b1 = (c >> 6) | 0xC0;
			uchar b2 = (c & 0x3F) | 0x80;
			if (fwrite(&b1, 1, 1, fp) != 1)
				return false;
			if (fwrite(&b2, 1, 1, fp) != 1)
				return false;
		}
		else if (c < 0x10000)
		{
			uchar b1 = (c >> 12) | 0xE0;
			uchar b2 = ((c >> 6) & 0x3F) | 0x80;
			uchar b3 = (c & 0x3F) | 0x80;
			if (fwrite(&b1, 1, 1, fp) != 1)
				return false;
			if (fwrite(&b2, 1, 1, fp) != 1)
				return false;
			if (fwrite(&b3, 1, 1, fp) != 1)
				return false;
		}
		else if (c < 0x110000)
		{
			uchar b1 = (c >> 18) | 0xF0;
			uchar b2 = ((c >> 12) & 0x3F) | 0x80;
			uchar b3 = ((c >> 6) & 0x3F) | 0x80;
			uchar b4 = (c & 0x3F) | 0x80;
			if (fwrite(&b1, 1, 1, fp) != 1)
				return false;
			if (fwrite(&b2, 1, 1, fp) != 1)
				return false;
			if (fwrite(&b3, 1, 1, fp) != 1)
				return false;
			if (fwrite(&b4, 1, 1, fp) != 1)
				return false;
		}
	}

	fflush(fp);
	return true;
}

std::string URLEncode(const std::string& theString)
{
	std::string anEscaped = "";
	size_t aLen = theString.length();
	for (size_t i = 0; i < aLen; i++)
	{
		if (isalnum(theString[i]) || theString[i] == '~' || theString[i] == '!' || theString[i] == '*' ||
			theString[i] == '(' || theString[i] == ')' || theString[i] == '\'')
		{
			anEscaped.append(&theString[i], 1);
		}
		else
		{
			anEscaped.append("%");
			anEscaped.append(char2hex(theString[i]));
		}
	}
	return anEscaped;
}

std::string XMLEncodeString(const std::string& theString)
{
	std::string aNewString;

	bool hasSpace = false;

	for (unsigned long i = 0; i < theString.length(); i++)
	{
		char c = theString[i];

		if (c == ' ')
		{
			if (hasSpace)
			{
				aNewString += "&nbsp;";
				continue;
			}

			hasSpace = true;
		}
		else
			hasSpace = false;

		switch (c)
		{
		case '<':
			aNewString += "&lt;";
			break;
		case '&':
			aNewString += "&amp;";
			break;
		case '>':
			aNewString += "&gt;";
			break;
		case '"':
			aNewString += "&quot;";
			break;
		case '\'':
			aNewString += "&apos;";
			break;
		case '\n':
			aNewString += "&cr;";
			break;
		default:
			aNewString += c;
			break;
		}
	}

	return aNewString;
}

std::wstring XMLEncodeString(const std::wstring& theString)
{
	std::wstring aNewString;

	bool hasSpace = false;

	for (unsigned long i = 0; i < theString.length(); i++)
	{
		wchar_t c = theString[i];

		if (c == L' ')
		{
			if (hasSpace)
			{
				aNewString += L"&nbsp;";
				continue;
			}

			hasSpace = true;
		}
		else
			hasSpace = false;

		switch (c)
		{
		case L'<':
			aNewString += L"&lt;";
			break;
		case L'&':
			aNewString += L"&amp;";
			break;
		case L'>':
			aNewString += L"&gt;";
			break;
		case L'"':
			aNewString += L"&quot;";
			break;
		case L'\'':
			aNewString += L"&apos;";
			break;
		case L'\n':
			aNewString += L"&cr;";
			break;
		default:
			aNewString += c;
			break;
		}
	}

	return aNewString;
}

std::string XMLDecodeString(const std::string& theString)
{
	std::string aNewString;

	for (unsigned long i = 0; i < theString.length(); i++)
	{
		char c = theString[i];

		if (c == '&')
		{
			int aSemiPos = theString.find(';', i);

			if (aSemiPos != -1)
			{
				std::string anEntName = theString.substr(i + 1, aSemiPos - i - 1);
				i = aSemiPos;

				if (anEntName == "lt")
					c = '<';
				else if (anEntName == "amp")
					c = '&';
				else if (anEntName == "gt")
					c = '>';
				else if (anEntName == "quot")
					c = '"';
				else if (anEntName == "apos")
					c = '\'';
				else if (anEntName == "nbsp")
					c = ' ';
				else if (anEntName == "cr")
					c = '\n';
				else if (anEntName[0] == '#' && anEntName.length() > 1)
				{
					int aCode = c;
					if (anEntName[1] == 'x')
						StringToInt("0x" + anEntName.substr(2), &aCode);
					else
						StringToInt(anEntName.substr(1), &aCode);
					c = aCode;
				}
			}
		}

		aNewString += c;
	}

	return aNewString;
}

std::wstring XMLDecodeString(const std::wstring& theString)
{
	std::wstring aNewString;

	for (unsigned long i = 0; i < theString.length(); i++)
	{
		wchar_t c = theString[i];

		if (c == L'&')
		{
			int aSemiPos = theString.find(L';', i);

			if (aSemiPos != -1)
			{
				std::wstring anEntName = theString.substr(i + 1, aSemiPos - i - 1);
				i = aSemiPos;

				if (anEntName == L"lt")
					c = L'<';
				else if (anEntName == L"amp")
					c = L'&';
				else if (anEntName == L"gt")
					c = L'>';
				else if (anEntName == L"quot")
					c = L'"';
				else if (anEntName == L"apos")
					c = L'\'';
				else if (anEntName == L"nbsp")
					c = L' ';
				else if (anEntName == L"cr")
					c = L'\n';
				else if (anEntName[0] == L'#' && anEntName.length() > 1)
				{
					int aCode = c;
					if (anEntName[1] == L'x')
						StringToInt(L"0x" + anEntName.substr(2), &aCode);
					else
						StringToInt(anEntName.substr(1), &aCode);
					c = (unsigned char)aCode;
				}
			}
		}

		aNewString += c;
	}

	return aNewString;
}

/////////////// Random ///////////////

extern RandEngineType gMTRand;

RandEngineType& GetRandEngine()
{
	return gMTRand;
}

int Rand()
{
	return gCommonMTRand.Next();
}

int Rand(int range)
{
	return gCommonMTRand.Next((ulong)range);
}

float Rand(float range)
{
	return gCommonMTRand.Next(range);
}

void SRand(ulong theSeed)
{
	gCommonMTRand.SRand(theSeed);
}

bool IsNear(float a, float b, float tolerance)
{
	return fabsf(a - b) < tolerance;
}

int GetNextUTF8CharFromStream(const char** theBuffer, int theLen, wchar_t* theChar)
{
	static const unsigned short aMaskData[] = {
		0xC0,
		0xE0,
		0xF0,
		0xF8,
		0xFC
	};
	if (theLen == 0)
		return 0;

	const char* aBuffer = *theBuffer;

	int aTempChar = int((unsigned char)*aBuffer++);
	if ((aTempChar & 0x80) != 0)
	{
		if ((aTempChar & 0xC0) != 0xC0)
			return 0;

		int aBytesRead[6];
		int* aBytesReadPtr = &aBytesRead[0];

		*aBytesReadPtr++ = aTempChar;

		int aLen;
		for (aLen = 0; aLen < (int)(sizeof(aMaskData) / sizeof(*aMaskData)); ++aLen)
		{
			if ((aTempChar & aMaskData[aLen]) == ((aMaskData[aLen] << 1) & aMaskData[aLen]))
				break;
		}
		if (aLen >= (int)(sizeof(aMaskData) / sizeof(*aMaskData)))
			return 0;

		aTempChar &= ~aMaskData[aLen];
		int aTotalLen = aLen + 1;

		if (aTotalLen < 2 || aTotalLen > 6)
			return 0;

		int anExtraChar = 0;
		while (aLen > 0 && (aBuffer - *theBuffer) < theLen)
		{
			anExtraChar = int((unsigned char)*aBuffer++);
			if ((anExtraChar & 0xC0) != 0x80)
				return 0;

			*aBytesReadPtr++ = anExtraChar;

			aTempChar = (aTempChar << 6) | (anExtraChar & 0x3F);
			--aLen;
		}
		if (aLen > 0)
			return 0;

		bool valid = true;
		switch (aTotalLen)
		{
		case 2:
			valid = !((aBytesRead[0] & 0x3E) == 0);
			break;
		case 3:
			valid = !((aBytesRead[0] & 0x1F) == 0 && (aBytesRead[1] & 0x20) == 0);
			break;
		case 4:
			valid = !((aBytesRead[0] & 0x0F) == 0 && (aBytesRead[1] & 0x30) == 0);
			break;
		case 5:
			valid = !((aBytesRead[0] & 0x07) == 0 && (aBytesRead[1] & 0x38) == 0);
			break;
		case 6:
			valid = !((aBytesRead[0] & 0x03) == 0 && (aBytesRead[1] & 0x3C) == 0);
			break;
		}

		if (!valid)
			return 0;
	}

	int aConsumedCount = aBuffer - *theBuffer;

	if ((aTempChar >= 0xD800 && aTempChar <= 0xDFFF) || (aTempChar >= 0xFFFE && aTempChar <= 0xFFFF))
		return 0;

	*theChar = (wchar_t)aTempChar;

	*theBuffer = aBuffer;
	return aConsumedCount;
}

/////////////// Threads ///////////////

struct SexyThreadArgs
{
	SexyThreadProc mProc;
	void* mParam;
};

static void* SexyThreadStart(void* theArg)
{
	SexyThreadArgs* anArgs = (SexyThreadArgs*)theArg;
	anArgs->mProc(anArgs->mParam);
	delete anArgs;
	pthread_exit(NULL);
}

void LaunchThread(SexyThreadProc proc, void* param, SexyThreadPriority pri)
{
	SexyThreadArgs* anArgs = new SexyThreadArgs;
	anArgs->mProc = proc;
	anArgs->mParam = param;

	pthread_attr_t anAttr;
	pthread_attr_init(&anAttr);
	pthread_attr_setstacksize(&anAttr, 0x10000);
	pthread_attr_setdetachstate(&anAttr, PTHREAD_CREATE_DETACHED);
	pthread_t aThread;
	pthread_create(&aThread, &anAttr, SexyThreadStart, anArgs);
	pthread_attr_destroy(&anAttr);

	float aPriority;
	switch (pri)
	{
	case STP_LOWEST:
		aPriority = 0.0f;
		break;
	case STP_LOW:
		aPriority = 0.25f;
		break;
	case STP_HIGH:
		aPriority = 0.75f;
		break;
	case STP_HIGHEST:
		aPriority = 1.0f;
		break;
	default:
		aPriority = 0.5f;
		break;
	}
	int aMin = sched_get_priority_min(SCHED_OTHER);
	int aMax = sched_get_priority_max(SCHED_OTHER);
	sched_param aParam;
	aParam.sched_priority = (int)(aMin + aPriority * (aMax - aMin));
	pthread_setschedparam(aThread, SCHED_OTHER, &aParam);
}

SexyThreadId GetCurrentRunningThread()
{
	return pthread_self();
}

} // namespace Sexy

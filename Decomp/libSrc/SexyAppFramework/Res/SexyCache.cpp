//
//  SexyCache.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-24.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/SexyCache.h"

using namespace Sexy;

/////////////// Memory streams ///////////////

void Sexy::SMemW(void** theDest, const void* theSrc, int theSize)
{
	memcpy(*theDest, theSrc, theSize);
	*theDest = (char*)*theDest + theSize;
}

void Sexy::SMemWStr(void** theDest, const std::string& theStr)
{
	int aLen = theStr.length();
	SMemW(theDest, &aLen, 4);
	SMemW(theDest, theStr.c_str(), aLen);
}

void Sexy::SMemR(void** theSrc, void* theDest, int theSize)
{
	memcpy(theDest, *theSrc, theSize);
	*theSrc = (char*)*theSrc + theSize;
}

void Sexy::SMemRStr(void** theDest, std::string* theStr)
{
	int aLen;
	SMemR(theDest, &aLen, 4);
	theStr->resize(aLen);
	SMemR(theDest, (void*)theStr->c_str(), aLen);
}

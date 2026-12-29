//
//  StdC.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include <EAStdC/EACType.h>
#include <EAStdC/EAHashString.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EAProcess.h>
#include <EAStdC/EAStdC.h>
#include <EAStdC/EAMathHelp.h>
#include EA_ASSERT_HEADER
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <errno.h>


namespace EA
{
namespace StdC
{

/////////////// Hashing ///////////////

uint64_t FNV64_String8(const char8_t* pData, uint64_t nInitialValue, CharCase charCase)
{
	uint64_t nHash = nInitialValue;
	uint8_t c;
	switch (charCase)
	{
	case kCharCaseAny:
		{
			uint64_t n;
			while ((n = (uint8_t)*pData++) != 0)
				nHash = (nHash * UINT64_C(1099511628211)) ^ n;
		}
		break;
	case kCharCaseLower:
		while ((c = (uint8_t)*pData++) != 0)
			nHash = (nHash * UINT64_C(1099511628211)) ^ (uint8_t)Tolower((char)c);
		break;
	case kCharCaseUpper:
		while ((c = (uint8_t)*pData++) != 0)
			nHash = (nHash * UINT64_C(1099511628211)) ^ (uint8_t)Toupper((char)c);
		break;
	}
	return nHash;
}

char* Strcpy(char* pDestination, const char* pSource)
{
	size_t i = 0;
	char c;
	do
	{
		c = pSource[i];
		pDestination[i] = c;
		++i;
	} while (c);
	return pDestination;
}

char16_t* Strcpy(char16_t* pDestination, const char16_t* pSource)
{
	const char16_t* s = pSource;
	char16_t* d = pDestination;
	while ((*d++ = *s++) != 0)
		;
	return pDestination;
}

char32_t* Strcpy(char32_t* pDestination, const char32_t* pSource)
{
	const char32_t* s = pSource;
	char32_t* d = pDestination;
	while ((*d++ = *s++) != 0)
		;
	return pDestination;
}

size_t Strlcpy(char* pDestination, const char* pSource, size_t nDestCapacity)
{
	const char* s = pSource;
	size_t n = nDestCapacity;
	if (n && --n)
	{
		do
		{
			if ((*pDestination++ = *s++) == 0)
				break;
		} while (--n);
	}
	if (!n)
	{
		if (nDestCapacity)
			*pDestination = 0;
		while (*s++)
			;
	}
	return (size_t)(s - pSource - 1);
}

size_t Strlcpy(char16_t* pDestination, const char16_t* pSource, size_t nDestCapacity)
{
	const char16_t* s = pSource;
	size_t n = nDestCapacity;
	if (n && --n)
	{
		do
		{
			if ((*pDestination++ = *s++) == 0)
				break;
		} while (--n);
	}
	if (!n)
	{
		if (nDestCapacity)
			*pDestination = 0;
		while (*s++)
			;
	}
	return (size_t)(s - pSource - 1);
}

size_t Strlcpy(char32_t* pDestination, const char32_t* pSource, size_t nDestCapacity)
{
	const char32_t* s = pSource;
	size_t n = nDestCapacity;
	if (n && --n)
	{
		do
		{
			if ((*pDestination++ = *s++) == 0)
				break;
		} while (--n);
	}
	if (!n)
	{
		if (nDestCapacity)
			*pDestination = 0;
		while (*s++)
			;
	}
	return (size_t)(s - pSource - 1);
}

int Strlcpy(char16_t* pDest, const char32_t* pSource, size_t nDestCapacity, size_t nSourceLength)
{
	size_t destCount = 0;

	while (nSourceLength-- > 0)
	{
		const uint32_t c = (uint32_t)*pSource++;

		if (c == 0)
			break;

		if (pDest && ((destCount + 1) < nDestCapacity))
			*pDest++ = static_cast<char16_t>(c);

		destCount++;
	}

	if (pDest && nDestCapacity)
		*pDest = 0;

	return (int)destCount;
}

EASTDC_API size_t Strlen(const char8_t* pString)
{
	// Instead of casting between types, we just create a union.
	union PointerUnion
	{
		const char8_t* mp8;
		const uint64_t* mpW;
		uintptr_t mU;
	} pu;

	// Leading unaligned bytes
	for (pu.mp8 = pString; pu.mU & (sizeof(uint64_t) - 1); pu.mp8++)
	{
		if (*pu.mp8 == 0)
			return (size_t)(pu.mp8 - pString);
	}

	// Quit if there are any zero char8_ts.
	const uint64_t kOneBytes = ((uint64_t)-1 / 0xff); // 0x0101010101010101
	const uint64_t kHighBytes = (kOneBytes * 0x80); // 0x8080808080808080
	uint64_t u;

	do
	{
		u = *pu.mpW++;
	} while (!((u - kOneBytes) & ~u & kHighBytes));

	pu.mpW--;

	// Trailing unaligned bytes
	while (*pu.mp8)
		++pu.mp8;

	return (size_t)(pu.mp8 - pString);
}

EASTDC_API size_t Strlen(const char16_t* pString)
{
	// Instead of casting between types, we just create a union.
	union PointerUnion
	{
		const char16_t* mp16;
		const uint64_t* mpW;
		uintptr_t mU;
	} pu;

	// Leading unaligned bytes
	for (pu.mp16 = pString; pu.mU & (sizeof(uint64_t) - 1); pu.mp16++)
	{
		if (*pu.mp16 == 0)
			return (size_t)(pu.mp16 - pString);
	}

	// Quit if there are any zero char16_ts.
	const uint64_t kOneBytes = ((uint64_t)-1 / 0xffff); // 0x0001000100010001
	const uint64_t kHighBytes = (kOneBytes * 0x8000); // 0x8000800080008000
	uint64_t u;

	do
	{
		u = *pu.mpW++;
	} while (!((u - kOneBytes) & ~u & kHighBytes));

	pu.mpW--;

	// Trailing unaligned bytes
	while (*pu.mp16)
		++pu.mp16;

	return (size_t)(pu.mp16 - pString);
}

EASTDC_API size_t Strlen(const char32_t* pString)
{
	size_t nLength = (size_t)-1;

	do{
		++nLength;
	}while(*pString++);

	return nLength;
}

EASTDC_API char* Strend(const char* pString)
{
	while (*pString)
		++pString;

	return (char*)pString;
}

EASTDC_API char16_t* Strend(const char16_t* pString)
{
	while (*pString)
		++pString;

	return (char16_t*)pString;
}

EASTDC_API char32_t* Strend(const char32_t* pString)
{
	while(*pString)
		++pString;

	return (char32_t*)pString;
}

EASTDC_API void Strdel(char* pString)
{
	EASTDC_DELETE[] pString;
}

EASTDC_API void Strdel(char16_t* pString)
{
	EASTDC_DELETE[] pString;
}

EASTDC_API void Strdel(char32_t* pString)
{
	EASTDC_DELETE[] pString;
}

EASTDC_API char* Strchr(const char* pString, int c)
{
	do
	{
		if (*pString == c)
			return (char*)pString;
	} while (*pString++);

	return NULL;
}

EASTDC_API char16_t* Strchr(const char16_t* pString, char16_t c)
{
	do
	{
		if (*pString == c)
			return (char16_t*)pString;
	} while (*pString++);

	return NULL;
}

EASTDC_API char32_t* Strchr(const char32_t* pString, char32_t c)
{
	do
	{
		if (*pString == c)
			return (char32_t*)pString;
	} while (*pString++);

	return NULL;
}

EASTDC_API char* Strset(char* pString, int c)
{
	char* pStringTemp = pString;

	while(*pStringTemp)
		*pStringTemp++ = (char)c;

	return pString;
}

EASTDC_API char16_t* Strset(char16_t* pString, char16_t c)
{
	char16_t* pStringTemp = pString;

	while(*pStringTemp)
		*pStringTemp++ = c;

	return pString;
}

EASTDC_API char32_t* Strset(char32_t* pString, char32_t c)
{
	char32_t* pStringTemp = pString;

	while(*pStringTemp)
		*pStringTemp++ = c;

	return pString;
}

EASTDC_API int Strcoll(const char* pString1, const char* pString2)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strcmp(pString1, pString2);
}

EASTDC_API int Strcoll(const char16_t* pString1, const char16_t* pString2)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strcmp(pString1, pString2);
}

EASTDC_API int Strcoll(const char32_t* pString1, const char32_t* pString2)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strcmp(pString1, pString2);
}

EASTDC_API int Strncoll(const char* pString1, const char* pString2, size_t n)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strncmp(pString1, pString2, n);
}

EASTDC_API int Strncoll(const char16_t* pString1, const char16_t* pString2, size_t n)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strncmp(pString1, pString2, n);
}

EASTDC_API int Strncoll(const char32_t* pString1, const char32_t* pString2, size_t n)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strncmp(pString1, pString2, n);
}

EASTDC_API int Stricoll(const char* pString1, const char* pString2)
{
	// The user needs to use a localization package to get proper localized collation.
	return Stricmp(pString1, pString2);
}

EASTDC_API int Stricoll(const char16_t* pString1, const char16_t* pString2)
{
	// The user needs to use a localization package to get proper localized collation.
	return Stricmp(pString1, pString2);
}

EASTDC_API int Stricoll(const char32_t* pString1, const char32_t* pString2)
{
	// The user needs to use a localization package to get proper localized collation.
	return Stricmp(pString1, pString2);
}

EASTDC_API int Strnicoll(const char* pString1, const char* pString2, size_t n)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strnicmp(pString1, pString2, n);
}

EASTDC_API int Strnicoll(const char16_t* pString1, const char16_t* pString2, size_t n)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strnicmp(pString1, pString2, n);
}

EASTDC_API int Strnicoll(const char32_t* pString1, const char32_t* pString2, size_t n)
{
	// The user needs to use a localization package to get proper localized collation.
	return Strnicmp(pString1, pString2, n);
}

EASTDC_API char* Strncpy(char* pDestination, const char* pSource, size_t n)
{
	const char* s = pSource;
	char*       d = pDestination;

	n++;
	while(--n)
	{
		if((*d++ = *s++) == 0)
		{
			while(--n)
				*d++ = 0;
			break;
		}
	}
	
	return pDestination;
}

EASTDC_API char16_t* Strncpy(char16_t* pDestination, const char16_t* pSource, size_t n)
{
	const char16_t* s = pSource;
	char16_t*       d = pDestination;

	n++;
	while(--n)
	{
		if((*d++ = *s++) == 0)
		{
			while(--n)
				*d++ = 0;
			break;
		}
	}
	
	return pDestination;
}

EASTDC_API char32_t* Strncpy(char32_t* pDestination, const char32_t* pSource, size_t n)
{
	const char32_t* s = pSource;
	char32_t*       d = pDestination;

	n++;
	while(--n)
	{
		if((*d++ = *s++) == 0)
		{
			while(--n)
				*d++ = 0;
			break;
		}
	}
	
	return pDestination;
}

EASTDC_API char* StringnCopy(char* pDestination, const char* pSource, size_t n)
{
	char* pOriginalDest = pDestination;

	if(n)
	{
		while(n-- && *pSource)
			*pDestination++ = *pSource++;

		if(n != static_cast<size_t>(-1)) // Is this portable?
			*pDestination = 0;
	}

	return pOriginalDest;
}

EASTDC_API char16_t* StringnCopy(char16_t* pDestination, const char16_t* pSource, size_t n)
{
	char16_t* pOriginalDest = pDestination;

	if(n)
	{
		while(n-- && *pSource)
			*pDestination++ = *pSource++;

		if(n != static_cast<size_t>(-1))
			*pDestination = 0;
	}

	return pOriginalDest;
}

EASTDC_API char32_t* StringnCopy(char32_t* pDestination, const char32_t* pSource, size_t n)
{
	char32_t* pOriginalDest = pDestination;

	if(n)
	{
		while(n-- && *pSource)
			*pDestination++ = *pSource++;

		if(n != static_cast<size_t>(-1))
			*pDestination = 0;
	}

	return pOriginalDest;
}

EASTDC_API int Strlcpy(char* pDest, const char16_t* pSource, size_t nDestCapacity, size_t nSourceLength)
{
	size_t destCount = 0;

	while(nSourceLength-- > 0)
	{
		uint32_t c = (uint16_t)*pSource++;   // Deal with surrogate characters

		// Encode as UTF-8
		if (c < 0x00000080u)
		{
			if(c == 0) // Break on NULL char, even if explicit length was set
				break;

			if(pDest && ((destCount + 1) < nDestCapacity))
				*pDest++ = static_cast<char>(c);

			destCount += 1;
		}
		else if(c < 0x00000800u)
		{
			if(pDest && ((destCount + 2) < nDestCapacity))
			{
				*pDest++ = static_cast<char>((c >> 6) | 0xc0);
				*pDest++ = static_cast<char>((c | 0x80) & 0xbf);
			}

			destCount += 2;
		}
		else if(c < 0x00010000u)
		{
			if(pDest && ((destCount + 3) < nDestCapacity))
			{
				*pDest++ = static_cast<char>((c >> 12) | 0xe0);
				*pDest++ = static_cast<char>(((c >>  6) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>((c | 0x80) & 0xbf);
			}

			destCount += 3;
		}
		else if(c < 0x00200000u)
		{
			if(pDest && ((destCount + 4) < nDestCapacity))
			{
				*pDest++ = static_cast<char>((c >> 18) | 0xf0);
				*pDest++ = static_cast<char>(((c >> 12) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>(((c >>  6) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>((c | 0x80) & 0xbf);
			}

			destCount += 4;
		}
		else
		{
			const uint32_t kIllegalUnicodeChar = 0x0000fffd;

			if(pDest && ((destCount + 3) < nDestCapacity))
			{
				*pDest++ = static_cast<char>( (kIllegalUnicodeChar >> 12) | 0xe0);
				*pDest++ = static_cast<char>(((kIllegalUnicodeChar >>  6) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>(((kIllegalUnicodeChar >>  0) | 0x80) & 0xbf);
			}

			destCount += 3;
		}
	}

	if(pDest && nDestCapacity != 0)
		*pDest = 0;

	return (int)(unsigned)destCount;
}

EASTDC_API int Strlcpy(char* pDest, const char32_t* pSource, size_t nDestCapacity, size_t nSourceLength)
{
	size_t destCount = 0;

	while(nSourceLength-- > 0)
	{
		uint32_t c = (uint32_t)*pSource++;   // Deal with surrogate characters

		// Encode as UTF-8
		if (c < 0x00000080u)
		{
			if(c == 0) // Break on NULL char, even if explicit length was set
				break;

			if(pDest && ((destCount + 1) < nDestCapacity))
				*pDest++ = static_cast<char>(c);

			destCount += 1;
		}
		else if(c < 0x00000800u)
		{
			if(pDest && ((destCount + 2) < nDestCapacity))
			{
				*pDest++ = static_cast<char>((c >> 6) | 0xc0);
				*pDest++ = static_cast<char>((c | 0x80) & 0xbf);
			}

			destCount += 2;
		}
		else if(c < 0x00010000u)
		{
			if(pDest && ((destCount + 3) < nDestCapacity))
			{
				*pDest++ = static_cast<char>((c >> 12) | 0xe0);
				*pDest++ = static_cast<char>(((c >>  6) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>((c | 0x80) & 0xbf);
			}

			destCount += 3;
		}
		else if(c < 0x00200000u)
		{
			if(pDest && ((destCount + 4) < nDestCapacity))
			{
				*pDest++ = static_cast<char>((c >> 18) | 0xf0);
				*pDest++ = static_cast<char>(((c >> 12) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>(((c >>  6) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>((c | 0x80) & 0xbf);
			}

			destCount += 4;
		}
		else
		{
			// We don't currently support Unicode beyond "Plane 0", as game software has never needed it.
			// If you have a need for this support, feel free to submit a patch or make a specific request.
			const uint32_t kIllegalUnicodeChar = 0x0000fffd;

			if(pDest && ((destCount + 3) < nDestCapacity))
			{
				*pDest++ = static_cast<char>( (kIllegalUnicodeChar >> 12) | 0xe0);
				*pDest++ = static_cast<char>(((kIllegalUnicodeChar >>  6) | 0x80) & 0xbf);
				*pDest++ = static_cast<char>(((kIllegalUnicodeChar >>  0) | 0x80) & 0xbf);
			}

			destCount += 3;
		}
	}

	if(pDest && nDestCapacity != 0)
		*pDest = 0;

	return (int)(unsigned)destCount;
}

extern uint8_t utf8lengthTable[256];

// The minimum value that can be encoded in a particular number of bytes.
static const uint32_t utf8MinimumValueTable[] =
{
	0x00000000,
	0x00000000,
	0x00000080,
	0x00000800,
	0x00010000
};

// Used to subtract out the control bits in multi-byte sequence.
static const uint32_t utf8DecodingOffsetTable[] =
{
	0,
	0,
	(0xC0 << 6) + 0x80,
	(0xE0 << 12) + (0x80 << 6) + 0x80,
	(0xF0 << 18) + (0x80 << 12) + (0x80 << 6) + 0x80
};

// One past the maximum value that can be encoded in a particular number of bytes.
static const uint32_t utf8MaximumValueTable[] =
{
	0x00000000,
	0x00000080,
	0x00000800,
	0x00010000,
	0x00110000
};

EASTDC_API int Strlcpy(char16_t* pDest, const char* pSource, size_t nDestCapacity, size_t nSourceLength)
{
	size_t destCount = 0;

	while(nSourceLength-- > 0)
	{
		uint32_t c = (uint8_t)*pSource++;

		if(c < 128)
		{
			if(c == 0) // Break on NULL char, even if explicit length was set
				break;

			if(pDest && ((destCount + 1) < nDestCapacity)) // +1 because we want to append c to pDest but also append '\0'.
				*pDest++ = static_cast<char16_t>(c);

			destCount++;
		}
		else
		{
			uint32_t nLength = utf8lengthTable[c]; // nLength may be zero, in which case we'll return 'IncorrectEncoding'.

			// Do we have an incomplete or invalid string?
			if((nLength > (nSourceLength + 1)) || (nLength == 0))
			{
				if(EA::StdC::GetAssertionsEnabled())
					{ EA_FAIL_MSG("Incomplete Unicode character in buffer"); }
				return -1;
			}

			// Now decode the remaining ("following") bytes.
			for(uint32_t i = 0; i < nLength - 1; ++i)
			{
				uint8_t nByte = (uint8_t)*pSource++;

				if((nByte < 0x80u) || (nByte > 0xbfu))   // Syntax check
				{
					if(EA::StdC::GetAssertionsEnabled())
						{ EA_FAIL_MSG("Invalid following byte"); }
					return -1;
				}

				c = (c << 6) + nByte;   // Preserve control bits (don't OR)
			}

			nSourceLength -= (nLength - 1);           // We've just processed all remaining bytes for this multi-byte character
			c -= utf8DecodingOffsetTable[nLength];    // Subtract accumulated control bits just once

			// Check for canonical encoding.
			if((c >= utf8MinimumValueTable[nLength]) && (c < utf8MaximumValueTable[nLength]))
			{
				if(pDest && ((destCount + 1) < nDestCapacity))
					*pDest++ = static_cast<char16_t>(c);

				destCount++;
			}
			else
				break;
		}
	}

	if(pDest && (nDestCapacity != 0))
		*pDest = 0;

	return (int)(unsigned)destCount;
}

EASTDC_API int Strlcpy(char32_t* pDest, const char* pSource, size_t nDestCapacity, size_t nSourceLength)
{
	size_t destCount = 0;

	while(nSourceLength-- > 0)
	{
		uint32_t c = (uint8_t)*pSource++;

		if(c < 128)
		{
			if(c == 0) // Break on NULL char, even if explicit length was set
				break;

			if(pDest && ((destCount + 1) < nDestCapacity)) // +1 because we want to append c to pDest but also append '\0'.
				*pDest++ = static_cast<char32_t>(c);

			destCount++;
		}
		else
		{
			uint32_t nLength = utf8lengthTable[c]; // nLength may be zero, in which case we'll return 'IncorrectEncoding'.

			// Do we have an incomplete or invalid string?
			if((nLength > (nSourceLength + 1)) || (nLength == 0))
			{
				if(EA::StdC::GetAssertionsEnabled())
					{ EA_FAIL_MSG("Incomplete Unicode character in buffer"); }
				return -1;
			}

			// Now decode the remaining ("following") bytes.
			for(uint32_t i = 0; i < nLength - 1; ++i)
			{
				uint8_t nByte = (uint8_t)*pSource++;

				if((nByte < 0x80u) || (nByte > 0xbfu))   // Syntax check
				{
					if(EA::StdC::GetAssertionsEnabled())
						{ EA_FAIL_MSG("Invalid following byte"); }
					return -1;
				}

				c = (c << 6) + nByte;   // Preserve control bits (don't OR)
			}

			nSourceLength -= (nLength - 1);           // We've just processed all remaining bytes for this multi-byte character
			c -= utf8DecodingOffsetTable[nLength];    // Subtract accumulated control bits just once

			// Check for canonical encoding.
			if((c >= utf8MinimumValueTable[nLength]) && (c < utf8MaximumValueTable[nLength]))
			{
				if(pDest && ((destCount + 1) < nDestCapacity))
					*pDest++ = static_cast<char32_t>(c);

				destCount++;
			}
			else
				break;
		}
	}

	if(pDest && (nDestCapacity != 0))
		*pDest = 0;

	return (int)(unsigned)destCount;
}

EASTDC_API int Strlcpy(char32_t* pDest, const char16_t* pSource, size_t nDestCapacity, size_t nSourceLength)
{
	size_t destCount = 0;

	while(nSourceLength-- > 0)
	{
		uint32_t c = (uint32_t)*pSource++;

		if(c == 0) // Break on NULL char, even if explicit length was set
			break;

		if(pDest && ((destCount + 1) < nDestCapacity)) // +1 because we want to append c to pDest but also append '\0'.
			*pDest++ = static_cast<char32_t>(c);

		destCount += 1;
	}

	if(pDest && nDestCapacity != 0)
		*pDest = 0;

	return (int)(unsigned)destCount;
}

EASTDC_API char* Strcat(char* pDestination, const char* pSource)
{
	const char* s = pSource;
	char*       d = pDestination;

	while(*d++){}          // Do nothing.
		--d;
	while((*d++ = *s++) != 0)
		{} // Do nothing.
	
	return pDestination;
}

EASTDC_API char16_t* Strcat(char16_t* pDestination, const char16_t* pSource)
{
	const char16_t* s = pSource;
	char16_t*       d = pDestination;

	while(*d++){}          // Do nothing.
		--d;
	while((*d++ = *s++) != 0)
		{} // Do nothing.
	
	return pDestination;
}

EASTDC_API char32_t* Strcat(char32_t* pDestination, const char32_t* pSource)
{
	const char32_t* s = pSource;
	char32_t*       d = pDestination;

	while(*d++){}          // Do nothing.
		--d;
	while((*d++ = *s++) != 0)
		{} // Do nothing.

	return pDestination;
}

EASTDC_API char* Strncat(char* pDestination, const char* pSource, size_t n)
{
	const char* s = pSource;
	char*       d = pDestination;
	
	while(*d++){} // Do nothing.
	--d;
	++n;
	while(--n)
	{
		if((*d++ = *s++) == 0)
		{
			--d;
			break;
		}
	}
	*d = 0;
	
	return pDestination;
}

EASTDC_API char16_t* Strncat(char16_t* pDestination, const char16_t* pSource, size_t n)
{
	const char16_t* s = pSource;
	char16_t*       d = pDestination;
	
	while(*d++){} // Do nothing.
	--d;
	++n;
	while(--n)
	{
		if((*d++ = *s++) == 0)
		{
			--d;
			break;
		}
	}
	*d = 0;
	
	return pDestination;
}

EASTDC_API char32_t* Strncat(char32_t* pDestination, const char32_t* pSource, size_t n)
{
	const char32_t* s = pSource;
	char32_t*       d = pDestination;
	
	while(*d++){} // Do nothing.
	--d;
	++n;
	while(--n)
	{
		if((*d++ = *s++) == 0)
		{
			--d;
			break;
		}
	}
	*d = 0;
	
	return pDestination;
}

EASTDC_API char* StringnCat(char* pDestination, const char* pSource, size_t n)
{
	char* const pOriginalDest = pDestination;

	if(n)
	{
		while(*pDestination)
			++pDestination;

		while(n-- && *pSource)
			*pDestination++ = *pSource++;

		*pDestination = 0;
	}

	return pOriginalDest;
}

EASTDC_API char16_t* StringnCat(char16_t* pDestination, const char16_t* pSource, size_t n)
{
	char16_t* const pOriginalDest = pDestination;

	if(n)
	{
		while(*pDestination)
			++pDestination;

		while(n-- && *pSource)
			*pDestination++ = *pSource++;

		*pDestination = 0;
	}

	return pOriginalDest;
}

EASTDC_API char32_t* StringnCat(char32_t* pDestination, const char32_t* pSource, size_t n)
{
	char32_t* const pOriginalDest = pDestination;

	if(n)
	{
		while(*pDestination)
			++pDestination;

		while(n-- && *pSource)
			*pDestination++ = *pSource++;

		*pDestination = 0;
	}

	return pOriginalDest;
}

EASTDC_API size_t Strlcat(char16_t* pDestination, const char* pSource, size_t nDestCapacity)
{
	size_t sourceLen = StrlenUTF8Decoded(pSource);
	size_t destLen   = Strlen(pDestination);

	if(nDestCapacity > destLen)
		Strlcpy(pDestination + destLen, pSource, nDestCapacity - destLen);
	
	return sourceLen + destLen;
}

EASTDC_API size_t Strlcat(char32_t* pDestination, const char* pSource, size_t nDestCapacity)
{
	size_t sourceLen = StrlenUTF8Decoded(pSource);
	size_t destLen   = Strlen(pDestination);

	if(nDestCapacity > destLen)
		Strlcpy(pDestination + destLen, pSource, nDestCapacity - destLen);
	
	return sourceLen + destLen;
}

EASTDC_API size_t Strlcat(char* pDestination, const char16_t* pSource, size_t nDestCapacity)
{
	size_t sourceLen = Strlen(pSource);
	size_t destLen   = StrlenUTF8Decoded(pDestination);

	if(nDestCapacity > destLen)
		Strlcpy(pDestination + destLen, pSource, nDestCapacity - destLen);
	
	return sourceLen + destLen;
}

EASTDC_API size_t Strlcat(char* pDestination, const char32_t* pSource, size_t nDestCapacity)
{
	size_t sourceLen = Strlen(pSource);
	size_t destLen   = StrlenUTF8Decoded(pDestination);

	if(nDestCapacity > destLen)
		Strlcpy(pDestination + destLen, pSource, nDestCapacity - destLen);
	
	return sourceLen + destLen;
}

EASTDC_API size_t Strlcat(char16_t* pDestination, const char32_t* pSource, size_t nDestCapacity)
{
	size_t sourceLen = Strlen(pSource);
	size_t destLen   = Strlen(pDestination);

	if(nDestCapacity > destLen)
		Strlcpy(pDestination + destLen, pSource, nDestCapacity - destLen);
	
	return sourceLen + destLen;
}

EASTDC_API size_t Strlcat(char32_t* pDestination, const char16_t* pSource, size_t nDestCapacity)
{
	size_t sourceLen = Strlen(pSource);
	size_t destLen   = Strlen(pDestination);

	if(nDestCapacity > destLen)
		Strlcpy(pDestination + destLen, pSource, nDestCapacity - destLen);
	
	return sourceLen + destLen;
}

EASTDC_API size_t StrlenUTF8Decoded(const char* pString)
{
	size_t nLength = 0;

	while(*pString)
	{
		if((*pString & 0xc0) != 0x80)
			++nLength;
		++pString;
	}

	return nLength;
}

EASTDC_API size_t StrlenUTF8Encoded(const char16_t* pString)
{
	size_t   nLength = 0;
	uint32_t c;

	while((c = *pString++) != 0)
	{
		if(c < 0x00000080)
			nLength += 1;
		else if(c < 0x00000800)
			nLength += 2;
		else // if(c < 0x00010000) 
			nLength += 3;

		// The following would be used if the input string was 32 bit instead of 16 bit.
		//else if(c < 0x00200000)
		//    destCount += 4;
		//else                    // Else we use the error char 0xfffd
		//    destCount += 3;
	}

	return nLength;
}

EASTDC_API size_t StrlenUTF8Encoded(const char32_t* pString)
{
	size_t   nLength = 0;
	uint32_t c;

	while((c = *pString++) != 0)
	{
		if(c < 0x00000080)
			nLength += 1;
		else if(c < 0x00000800)
			nLength += 2;
		else // if(c < 0x00010000) 
			nLength += 3;

		// The following would be used if the input string was 32 bit instead of 32 bit.
		//else if(c < 0x00200000)
		//    destCount += 4;
		//else                    // Else we use the error char 0xfffd
		//    destCount += 3;
	}

	return nLength;
}

EASTDC_API size_t Strxfrm(char* pDest, const char* pSource, size_t n)
{
	const size_t nLength = Strlen(pSource);

	if(n > 0)
	{
		Strncpy(pDest, pSource, n - 1);
		if(n < nLength)
			pDest[n - 1] = 0;
	}

	return nLength;
}

EASTDC_API size_t Strxfrm(char16_t* pDest, const char16_t* pSource, size_t n)
{
	const size_t nLength = Strlen(pSource);

	if(n > 0)
	{
		Strncpy(pDest, pSource, n - 1);
		if(n < nLength)
			pDest[n - 1] = 0;
	}

	return nLength;
}

EASTDC_API size_t Strxfrm(char32_t* pDest, const char32_t* pSource, size_t n)
{
	const size_t nLength = Strlen(pSource);

	if(n > 0)
	{
		Strncpy(pDest, pSource, n - 1);
		if(n < nLength)
			pDest[n - 1] = 0;
	}

	return nLength;
}

EASTDC_API char* Strdup(const char* pString)
{
	if(pString)
	{
		const size_t nLength = Strlen(pString);
		char* const p = EASTDC_NEW(EASTDC_ALLOC_PREFIX "Strdup") char[nLength + 1]; // '+ 1' to include terminating zero.

		Strcpy(p, pString);
		return p;
	}

	return NULL;
}

EASTDC_API char16_t* Strdup(const char16_t* pString)
{
	if(pString)
	{
		const size_t nLength = Strlen(pString);
		char16_t* const p = EASTDC_NEW(EASTDC_ALLOC_PREFIX "Strdup") char16_t[nLength + 1]; // '+ 1' to include terminating zero.

		Strcpy(p, pString);
		return p;
	}

	return NULL;
}

EASTDC_API char32_t* Strdup(const char32_t* pString)
{
	if(pString)
	{
		const size_t nLength = Strlen(pString);
		char32_t* const p = EASTDC_NEW(EASTDC_ALLOC_PREFIX "Strdup") char32_t[nLength + 1]; // '+ 1' to include terminating zero.

		Strcpy(p, pString);
		return p;
	}

	return NULL;
}

EASTDC_API char* Strupr(char* pString)
{
	// This implementation converts only 7 bit ASCII characters.
	// As such it is safe to use with 7-bit-safe multibyte encodings
	// such as UTF8 but may yield incorrect results with such text.
	char* pStringTemp = pString;

	while(*pStringTemp)
	{
		if((uint8_t)*pStringTemp <= 127)
			*pStringTemp = (char)Toupper(*pStringTemp);
		++pStringTemp;
	}

	return pString;
}

EASTDC_API char16_t* Strupr(char16_t* pString)
{
	char16_t* pStringTemp = pString;

	while(*pStringTemp)
	{
		const char16_t c = *pStringTemp;
		*pStringTemp++ = Toupper(c);
	}

	return pString;
}

EASTDC_API char32_t* Strupr(char32_t* pString)
{
	char32_t* pStringTemp = pString;

	while(*pStringTemp)
	{
		const char32_t c = *pStringTemp;
		*pStringTemp++ = Toupper(c);
	}

	return pString;
}

EASTDC_API char* Strlwr(char* pString)
{
	// This implementation converts only 7 bit ASCII characters.
	// As such it is safe to use with 7-bit-safe multibyte encodings
	// such as UTF8 but may yield incorrect results with such text.
	char* pStringTemp = pString;

	while(*pStringTemp)
	{
		if((uint8_t)*pStringTemp <= 127)
			*pStringTemp = (char)Tolower(*pStringTemp);
		++pStringTemp;
	}

	return pString;
}

EASTDC_API char16_t* Strlwr(char16_t* pString)
{
	char16_t* pStringTemp = pString;

	while(*pStringTemp)
	{
		const char16_t c = *pStringTemp;
		*pStringTemp++ = Tolower(c);
	}

	return pString;
}

EASTDC_API char32_t* Strlwr(char32_t* pString)
{
	char32_t* pStringTemp = pString;

	while(*pStringTemp)
	{
		const char32_t c = *pStringTemp;
		*pStringTemp++ = Tolower(c);
	}

	return pString;
}

EASTDC_API char* Strmix(char* pDestination, const char* pSource, const char* pDelimiters)
{
	bool bCapitalize = true;
	char* const pOriginalDest = pDestination;

	while(*pSource)
	{
		char c = *pSource++;

		// This character is upper-cased if bCapitalize flag is true, else lower-cased
		if(bCapitalize)
		{
			if(Islower(c))
			{
				c = Toupper(c);
				bCapitalize = false;
			}
			else if(Isupper(c))
				bCapitalize = false;
		}
		else
		{
			if(Isupper(c))
				c = Tolower(c);
		}

		// Check whether this character is a separator character. If so, set the bCapitalize flag.
		for(const char* pCheck = pDelimiters; *pCheck; ++pCheck)
		{
			if(c == *pCheck)
				bCapitalize = true;
		}

		*pDestination++ = c;
	}

	*pDestination = 0;
	return pOriginalDest;
}

EASTDC_API char16_t* Strmix(char16_t* pDestination, const char16_t* pSource, const char16_t* pDelimiters)
{
	bool bCapitalize = true;
	char16_t* const pOriginalDest = pDestination;

	while(*pSource)
	{
		char16_t c = *pSource++;

		// This character is upper-cased if bCapitalize flag is true, else lower-cased
		if(bCapitalize)
		{
			if(Islower(c))
			{
				c = Toupper(c);
				bCapitalize = false;
			}
			else if(Isupper(c))
				bCapitalize = false;
		}
		else
		{
			if(Isupper(c))
				c = Tolower(c);
		}

		// Check whether this character is a separator character. If so, set the bCapitalize flag.
		for(const char16_t* pCheck = pDelimiters; *pCheck; ++pCheck)
		{
			if(c == *pCheck)
				bCapitalize = true;
		}

		*pDestination++ = c;
	}

	*pDestination = 0;
	return pOriginalDest;
}

EASTDC_API char32_t* Strmix(char32_t* pDestination, const char32_t* pSource, const char32_t* pDelimiters)
{
	bool bCapitalize = true;
	char32_t* const pOriginalDest = pDestination;

	while(*pSource)
	{
		char32_t c = *pSource++;

		// This character is upper-cased if bCapitalize flag is true, else lower-cased
		if(bCapitalize)
		{
			if(Islower(c))
			{
				c = Toupper(c);
				bCapitalize = false;
			}
			else if(Isupper(c))
				bCapitalize = false;
		}
		else
		{
			if(Isupper(c))
				c = Tolower(c);
		}

		// Check whether this character is a separator character. If so, set the bCapitalize flag.
		for(const char32_t* pCheck = pDelimiters; *pCheck; ++pCheck)
		{
			if(c == *pCheck)
				bCapitalize = true;
		}

		*pDestination++ = c;
	}

	*pDestination = 0;
	return pOriginalDest;
}

EASTDC_API size_t Strcspn(const char* pString1, const char* pString2)
{
	const char* pStringCurrent = pString1;

	// This implementation does a double loop. As such, it can get slow for
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2.
	while(*pStringCurrent)
	{
		for(const char* pCharSet = pString2; *pCharSet; ++pCharSet)
		{
			if(*pCharSet == *pStringCurrent)
				return (size_t)(pStringCurrent - pString1);
		}

		++pStringCurrent;
	}

	return (size_t)(pStringCurrent - pString1);
}

EASTDC_API size_t Strcspn(const char16_t* pString1, const char16_t* pString2)
{
	const char16_t* pStringCurrent = pString1;

	// This implementation does a double loop. As such, it can get slow for
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. But char16_t
	// means that the map would have to be 65536 bits (8192 bytes) in size.
	while(*pStringCurrent)
	{
		for(const char16_t* pCharSet = pString2; *pCharSet; ++pCharSet)
		{
			if(*pCharSet == *pStringCurrent)
				return (size_t)(pStringCurrent - pString1);
		}

		++pStringCurrent;
	}

	return (size_t)(pStringCurrent - pString1);
}

EASTDC_API size_t Strcspn(const char32_t* pString1, const char32_t* pString2)
{
	const char32_t* pStringCurrent = pString1;

	// This implementation does a double loop. As such, it can get slow for
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. But char32_t
	// means that the map would have to be huge in size.
	while(*pStringCurrent)
	{
		for(const char32_t* pCharSet = pString2; *pCharSet; ++pCharSet)
		{
			if(*pCharSet == *pStringCurrent)
				return (size_t)(pStringCurrent - pString1);
		}

		++pStringCurrent;
	}

	return (size_t)(pStringCurrent - pString1);
}

EASTDC_API char* Strpbrk(const char* pString1, const char* pString2)
{
	// This implementation does a double loop. As such, it can get slow for
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2.
	while(*pString1)
	{
		for(const char* pCharSet = pString2; *pCharSet; ++pCharSet)
		{
			if(*pCharSet == *pString1)
				return (char*)pString1;
		}

		++pString1;
	}

	return NULL;
}

EASTDC_API char16_t* Strpbrk(const char16_t* pString1, const char16_t* pString2)
{
	// This implementation does a double loop. As such, it can get slow for
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. But char16_t
	// means that the map would have to be 65536 bits (8192 bytes) in size.
	while(*pString1)
	{
		for(const char16_t* pCharSet = pString2; *pCharSet; ++pCharSet)
		{
			if(*pCharSet == *pString1)
				return (char16_t*)pString1;
		}

		++pString1;
	}

	return NULL;
}

EASTDC_API char32_t* Strpbrk(const char32_t* pString1, const char32_t* pString2)
{
	// This implementation does a double loop. As such, it can get slow for
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. But char32_t
	// means that the map would have to be huge in size.
	while(*pString1)
	{
		for(const char32_t* pCharSet = pString2; *pCharSet; ++pCharSet)
		{
			if(*pCharSet == *pString1)
				return (char32_t*)pString1;
		}

		++pString1;
	}

	return NULL;
}

EASTDC_API char* Strrchr(const char* pString, int c)
{
	const char* pFound = NULL;
	char cCurrent;

	while ((cCurrent = *pString++) != 0)
	{
		if (cCurrent == c)
			pFound = (pString - 1);
	}

	if (pFound)
		return (char*)pFound;

	return c ? NULL : (char*)(pString - 1);
}

EASTDC_API char16_t* Strrchr(const char16_t* pString, char16_t c)
{
	const char16_t* pFound = NULL;
	char16_t cCurrent;

	while ((cCurrent = *pString++) != 0)
	{
		if (cCurrent == c)
			pFound = (pString - 1);
	}

	if (pFound)
		return (char16_t*)pFound;

	return c ? NULL : (char16_t*)(pString - 1);
}

EASTDC_API char32_t* Strrchr(const char32_t* pString, char32_t c)
{
	const char32_t* pFound = NULL;
	char32_t        cCurrent;

	while ((cCurrent = *pString++) != 0)
	{
		if (cCurrent == c)
			pFound = (pString - 1);
	}

	if (pFound)
		return (char32_t*)pFound;

	return c ? NULL : (char32_t*)(pString - 1);
}

EASTDC_API size_t Strspn(const char* pString, const char* pSubString)
{
	// This implementation does a double loop. As such, it can get slow for 
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. 
	const char* pStringCurrent = pString;

	while(*pStringCurrent)
	{
		for(const char* pSubStringCurrent = pSubString; *pSubStringCurrent != *pStringCurrent; ++pSubStringCurrent)
		{
			if(*pSubStringCurrent == 0)
				return (size_t)(pStringCurrent - pString);
		}

		++pStringCurrent;
	}

	return (size_t)(pStringCurrent - pString);
}

EASTDC_API size_t Strspn(const char16_t* pString, const char16_t* pSubString)
{
	// This implementation does a double loop. As such, it can get slow for 
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. But char16_t 
	// means that the map would have to be 65536 bits (8192 bytes) in size.
	const char16_t* pStringCurrent = pString;

	while(*pStringCurrent)
	{
		for(const char16_t* pSubStringCurrent = pSubString; *pSubStringCurrent != *pStringCurrent; ++pSubStringCurrent)
		{
			if(*pSubStringCurrent == 0)
				return (size_t)(pStringCurrent - pString);
		}

		++pStringCurrent;
	}

	return (size_t)(pStringCurrent - pString);
}

EASTDC_API size_t Strspn(const char32_t* pString, const char32_t* pSubString)
{
	// This implementation does a double loop. As such, it can get slow for 
	// very long strings. An alternative implementation is to use a hash
	// table or to create a bytemap of the chars in pString2. But char32_t 
	// means that the map would have to be huge in size.
	const char32_t* pStringCurrent = pString;

	while(*pStringCurrent)
	{
		for(const char32_t* pSubStringCurrent = pSubString; *pSubStringCurrent != *pStringCurrent; ++pSubStringCurrent)
		{
			if(*pSubStringCurrent == 0)
				return (size_t)(pStringCurrent - pString);
		}

		++pStringCurrent;
	}

	return (size_t)(pStringCurrent - pString);
}

EASTDC_API char* Strstr(const char* pString, const char* pSubString)
{
	char* s1 = (char*)pString - 1;
	char* p1 = (char*)pSubString - 1;
	char  c0, c1, c2;

	if((c0 = *++p1) == 0)   // An empty pSubString results in success, return pString.
		return (char*)pString;

	while((c1 = *++s1) != 0)
	{
		if(c1 == c0)
		{
			const char* s2 = (s1 - 1);
			const char* p2 = (p1 - 1);
			
			while((c1 = *++s2) == (c2 = *++p2) && c1){} // Do nothing

			if(!c2)
				return (char*)s1;
		}
	}
	return NULL;
}

EASTDC_API char16_t* Strstr(const char16_t* pString, const char16_t* pSubString)
{
	char16_t* s1 = (char16_t*)pString - 1;
	char16_t* p1 = (char16_t*)pSubString - 1;
	char16_t  c0, c1, c2;

	if((c0 = *++p1) == 0)   // An empty pSubString results in success, return pString.
		return (char16_t*)pString;

	while((c1 = *++s1) != 0)
	{
		if(c1 == c0)
		{
			const char16_t* s2 = (s1 - 1);
			const char16_t* p2 = (p1 - 1);
			
			while((c1 = *++s2) == (c2 = *++p2) && c1){} // Do nothing

			if(!c2)
				return (char16_t*)s1;
		}
	}
	return NULL;
}

EASTDC_API char32_t* Strstr(const char32_t* pString, const char32_t* pSubString)
{
	char32_t* s1 = (char32_t*)pString - 1;
	char32_t* p1 = (char32_t*)pSubString - 1;
	char32_t  c0, c1, c2;

	if((c0 = *++p1) == 0)   // An empty pSubString results in success, return pString.
		return (char32_t*)pString;

	while((c1 = *++s1) != 0)
	{
		if(c1 == c0)
		{
			const char32_t* s2 = (s1 - 1);
			const char32_t* p2 = (p1 - 1);
			
			while((c1 = *++s2) == (c2 = *++p2) && c1){} // Do nothing

			if(!c2)
				return (char32_t*)s1;
		}
	}
	return NULL;
}

EASTDC_API char* Stristr(const char* s1, const char* s2)
{
	const char* cp = s1;

	if(!*s2)
		return (char*)s1;

	while(*cp)
	{
		const char* s = cp;
		const char* t = s2;

		while(*s && *t && (Tolower(*s) == Tolower(*t)))
			++s, ++t;

		if(*t == 0)
			return (char*)cp;
		++cp;
	}

	return 0;
}

EASTDC_API char16_t* Stristr(const char16_t* s1, const char16_t* s2)
{
	const char16_t* cp = s1;

	if(!*s2)
		return (char16_t*)s1;

	while(*cp)
	{
		const char16_t* s = cp;
		const char16_t* t = s2;

		while(*s && *t && (Tolower(*s) == Tolower(*t)))
			++s, ++t;

		if(*t == 0)
			return (char16_t*)cp;
		++cp;
	}

	return 0;
}

EASTDC_API char32_t* Stristr(const char32_t* s1, const char32_t* s2)
{
	const char32_t* cp = s1;

	if(!*s2)
		return (char32_t*)s1;

	while(*cp)
	{
		const char32_t* s = cp;
		const char32_t* t = s2;

		while(*s && *t && (Tolower(*s) == Tolower(*t)))
			++s, ++t;

		if(*t == 0)
			return (char32_t*)cp;
		++cp;
	}

	return 0;
}

EASTDC_API char* Strrstr(const char* s1, const char* s2) 
{
	if(!*s2)
		return (char*)s1;

	const char* ps1 = s1 + Strlen(s1);

	while(ps1 != s1) 
	{
		const char* psc1 = --ps1;
		const char* sc2  = s2;

		for(;;)
		{
			if(*psc1++ != *sc2++)
				break;
			else if(!*sc2)
				return (char*)ps1;
		}
	}

	return 0;
}

EASTDC_API char16_t* Strrstr(const char16_t* s1, const char16_t* s2) 
{
	if(!*s2)
		return (char16_t*)s1;

	const char16_t* ps1 = s1 + Strlen(s1);

	while(ps1 != s1) 
	{
		const char16_t* psc1 = --ps1;
		const char16_t* sc2  = s2;

		for(;;)
		{
			if(*psc1++ != *sc2++)
				break;
			else if(!*sc2)
				return (char16_t*)ps1;
		}
	}

	return 0;
}

EASTDC_API char32_t* Strrstr(const char32_t* s1, const char32_t* s2) 
{
	if(!*s2)
		return (char32_t*)s1;

	const char32_t* ps1 = s1 + Strlen(s1);

	while(ps1 != s1) 
	{
		const char32_t* psc1 = --ps1;
		const char32_t* sc2  = s2;

		for(;;)
		{
			if(*psc1++ != *sc2++)
				break;
			else if(!*sc2)
				return (char32_t*)ps1;
		}
	}

	return 0;
}

EASTDC_API char* Strirstr(const char* s1, const char* s2)
{
	if(!*s2)
		return (char*)s1;

	const char* ps1 = s1 + Strlen(s1);

	while(ps1 != s1) 
	{
		const char* psc1 = --ps1;
		const char* sc2  = s2;

		for(;;)
		{
			if(Tolower(*psc1++) != Tolower(*sc2++))
				break;
			else if(!*sc2)
				return (char*)ps1;
		}
	}

	return 0;
}

EASTDC_API char16_t* Strirstr(const char16_t* s1, const char16_t* s2)
{
	if(!*s2)
		return (char16_t*)s1;

	const char16_t* ps1 = s1 + Strlen(s1);

	while(ps1 != s1) 
	{
		const char16_t* psc1 = --ps1;
		const char16_t* sc2  = s2;

		for(;;)
		{
			if(Tolower(*psc1++) != Tolower(*sc2++))
				break;
			else if(!*sc2)
				return (char16_t*)ps1;
		}
	}

	return 0;
}

EASTDC_API char32_t* Strirstr(const char32_t* s1, const char32_t* s2)
{
	if(!*s2)
		return (char32_t*)s1;

	const char32_t* ps1 = s1 + Strlen(s1);

	while(ps1 != s1) 
	{
		const char32_t* psc1 = --ps1;
		const char32_t* sc2  = s2;

		for(;;)
		{
			if(Tolower(*psc1++) != Tolower(*sc2++))
				break;
			else if(!*sc2)
				return (char32_t*)ps1;
		}
	}

	return 0;
}

EASTDC_API const char* Strtok2(const char* pString, const char* pDelimiters, 
								  size_t* pResultLength, bool bFirst)
{
	// Skip any non-delimiters
	if(!bFirst)
	{
		while(*pString && !Strchr(pDelimiters, *pString))
			++pString;
	}

	// Skip any delimiters
	while(*pString && Strchr(pDelimiters, *pString))
		++pString;

	const char* const pBegin = pString;

	// Calculate the length of the string
	while(*pString && !Strchr(pDelimiters, *pString))
		++pString;

	if(pBegin != pString)
	{
		*pResultLength = static_cast<size_t>(pString - pBegin);
		return pBegin;
	}

	*pResultLength = 0;
	return NULL;
}

EASTDC_API const char16_t* Strtok2(const char16_t* pString, const char16_t* pDelimiters, size_t* pResultLength, bool bFirst)
{
	// Skip any non-delimiters
	if(!bFirst)
	{
		while(*pString && !Strchr(pDelimiters, *pString))
			++pString;
	}

	// Skip any delimiters
	while(*pString && Strchr(pDelimiters, *pString))
		++pString;

	const char16_t* const pBegin = pString;

	// Calculate the length of the string
	while(*pString && !Strchr(pDelimiters, *pString))
		++pString;

	if(pBegin != pString)
	{
		*pResultLength = static_cast<size_t>(pString - pBegin);
		return pBegin;
	}

	*pResultLength = 0;
	return NULL;
}

EASTDC_API const char32_t* Strtok2(const char32_t* pString, const char32_t* pDelimiters, size_t* pResultLength, bool bFirst)
{
	// Skip any non-delimiters
	if(!bFirst)
	{
		while(*pString && !Strchr(pDelimiters, *pString))
			++pString;
	}

	// Skip any delimiters
	while(*pString && Strchr(pDelimiters, *pString))
		++pString;

	const char32_t* const pBegin = pString;

	// Calculate the length of the string
	while(*pString && !Strchr(pDelimiters, *pString))
		++pString;

	if(pBegin != pString)
	{
		*pResultLength = static_cast<size_t>(pString - pBegin);
		return pBegin;
	}

	*pResultLength = 0;
	return NULL;
}

EASTDC_API char* Strnset(char* pString, int c, size_t n)
{
	char* pSaved = pString;

	for(size_t i = 0; *pString && (i < n); ++i)
		*pString++ = (char)c;

	return pSaved;
}

EASTDC_API char16_t* Strnset(char16_t* pString, char16_t c, size_t n)
{
	char16_t* pSaved = pString;

	for(size_t i = 0; *pString && (i < n); ++i)
		*pString++ = c;

	return pSaved;
}

EASTDC_API char32_t* Strnset(char32_t* pString, char32_t c, size_t n)
{
	char32_t* pSaved = pString;

	for(size_t i = 0; *pString && (i < n); ++i)
		*pString++ = c;

	return pSaved;
}

EASTDC_API char* Strrev(char* pString)
{
	for(char* p1 = pString, *p2 = (pString + Strlen(pString)) - 1; p1 < p2; ++p1, --p2)
	{
		char c = *p2;
		*p2 = *p1;
		*p1 = c;
	}

	return pString;
}

EASTDC_API char16_t* Strrev(char16_t* pString)
{
	for(char16_t* p1 = pString, *p2 = (pString + Strlen(pString)) - 1; p1 < p2; ++p1, --p2)
	{
		char16_t c = *p2;
		*p2 = *p1;
		*p1 = c;
	}

	return pString;
}

EASTDC_API char32_t* Strrev(char32_t* pString)
{
	for(char32_t* p1 = pString, *p2 = (pString + Strlen(pString)) - 1; p1 < p2; ++p1, --p2)
	{
		char32_t c = *p2;
		*p2 = *p1;
		*p1 = c;
	}

	return pString;
}

EASTDC_API int Strcmp(const char* pString1, const char* pString2)
{
	char c1, c2;

	while((c1 = *pString1++) == (c2 = *pString2++))
	{
		if(c1 == 0)
			return 0;
	}

	return ((uint8_t)c1 - (uint8_t)c2);
}

EASTDC_API int Strcmp(const char16_t* pString1, const char16_t* pString2)
{
	char16_t c1, c2;

	while((c1 = *pString1++) == (c2 = *pString2++))
	{
		if(c1 == 0) // If we've reached the end of the string with no difference...
			return 0;
	}

	return ((uint16_t)c1 - (uint16_t)c2);
}

EASTDC_API int Strncmp(const char* pString1, const char* pString2, size_t n)
{
	char c1, c2;

	++n;
	while(--n)
	{
		if((c1 = *pString1++) != (c2 = *pString2++))
			return ((uint8_t)c1 - (uint8_t)c2);
		else if(c1 == 0)
			break;
	}

	return 0;
}

EASTDC_API int Strncmp(const char16_t* pString1, const char16_t* pString2, size_t n)
{
	char16_t c1, c2;

	++n;
	while(--n)
	{
		if((c1 = *pString1++) != (c2 = *pString2++))
			return ((uint16_t)c1 - (uint16_t)c2);
		else if(c1 == 0)
			break;
	}

	return 0;
}

EASTDC_API int Stricmp(const char* pString1, const char* pString2)
{
	char c1, c2;

	while((c1 = Tolower(*pString1++)) == (c2 = Tolower(*pString2++)))
	{
		if(c1 == 0)
			return 0;
	}

	return ((uint8_t)c1 - (uint8_t)c2);
}

EASTDC_API int Stricmp(const char16_t* pString1, const char16_t* pString2)
{
	char16_t c1, c2;

	while((c1 = Tolower(*pString1++)) == (c2 = Tolower(*pString2++)))
	{
		if(c1 == 0)
			return 0;
	}

	return ((uint16_t)c1 - (uint16_t)c2);
}

EASTDC_API int Strcmp(const char32_t* pString1, const char32_t* pString2)
{
	char32_t c1, c2;

	while((c1 = *pString1++) == (c2 = *pString2++))
	{
		if(c1 == 0) // If we've reached the end of the string with no difference...
			return 0;
	}

	// We can't just return c1 - c2, because the difference might be greater than INT_MAX.
	return ((uint32_t)c1 > (uint32_t)c2) ? 1 : -1;
}

EASTDC_API int Strncmp(const char32_t* pString1, const char32_t* pString2, size_t n)
{
	char32_t c1, c2;

	++n;
	while(--n)
	{
		if((c1 = *pString1++) != (c2 = *pString2++))
		{
			// We can't just return c1 - c2, because the difference might be greater than INT_MAX.
			return ((uint32_t)c1 > (uint32_t)c2) ? 1 : -1;
		}
		else if(c1 == 0)
			break;
	}

	return 0;
}

EASTDC_API int Stricmp(const char32_t* pString1, const char32_t* pString2)
{
	char32_t c1, c2;

	while((c1 = Tolower(*pString1++)) == (c2 = Tolower(*pString2++)))
	{
		if(c1 == 0)
			return 0;
	}

	// We can't just return c1 - c2, because the difference might be greater than INT_MAX.
	return ((uint32_t)c1 > (uint32_t)c2) ? 1 : -1;
}

EASTDC_API int Strnicmp(const char* pString1, const char* pString2, size_t n)
{
	char c1, c2;

	++n;
	while(--n)
	{
		if((c1 = Tolower(*pString1++)) != (c2 = Tolower(*pString2++)))
			return ((uint8_t)c1 - (uint8_t)c2);
		else if(c1 == 0)
			break;
	}
		
	return 0;
}

EASTDC_API int Strnicmp(const char32_t* pString1, const char32_t* pString2, size_t n)
{
	char32_t c1, c2;

	++n;
	while(--n)
	{
		if((c1 = Tolower(*pString1++)) != (c2 = Tolower(*pString2++)))
		{
			// We can't just return c1 - c2, because the difference might be greater than INT_MAX.
			return ((uint32_t)c1 > (uint32_t)c2) ? 1 : -1;
		}
		else if(c1 == 0)
			break;
	}
		
	return 0;
}

EASTDC_API int StrcmpAlnum(const char* pString1, const char* pString2)
{
	char c1, c2;
	const char* pStart1      = pString1;
	const char* pStart2      = pString2;
	const char* pDigitStart1 = pString1;

	while(((c1 = *pString1++) == (c2 = *pString2++)) && c1)
	{
		if(!Isdigit(c1))
			pDigitStart1 = pString1;
	}

	const int c1d = Isdigit(c1);
	const int c2d = Isdigit(c2);

	if(c1d && c2d)
		return (int)StrtoI32(pDigitStart1, NULL, 10) - (int)StrtoI32(pStart2 + (pDigitStart1 - pStart1), NULL, 10);

	if(c1d != c2d)  // If one char is decimal and the other is not..
		return c1d ? 1 : -1;

	return ((uint8_t)c1 - (uint8_t)c2);
}

EASTDC_API int StrcmpAlnum(const char16_t* pString1, const char16_t* pString2)
{
	char16_t c1, c2;
	const char16_t* pStart1      = pString1;
	const char16_t* pStart2      = pString2;
	const char16_t* pDigitStart1 = pString1;

	while(((c1 = *pString1++) == (c2 = *pString2++)) && c1)
	{
		if(!Isdigit(c1))
			pDigitStart1 = pString1;
	}

	const int c1d = Isdigit(c1);
	const int c2d = Isdigit(c2);

	if(c1d && c2d)
		return (int)StrtoI32(pDigitStart1, NULL, 10) - (int)StrtoI32(pStart2 + (pDigitStart1 - pStart1), NULL, 10);

	if(c1d != c2d)  // If one char is decimal and the other is not..
		return c1d ? 1 : -1;

	return ((uint16_t)c1 - (uint16_t)c2);
}

EASTDC_API int StricmpAlnum(const char* pString1, const char* pString2)
{
	char c1, c2;
	const char* pStart1      = pString1;
	const char* pStart2      = pString2;
	const char* pDigitStart1 = pString1;

	while(((c1 = Tolower(*pString1++)) == (c2 = Tolower(*pString2++))) && c1)
	{
		if(!Isdigit(c1))
			pDigitStart1 = pString1;
	}

	const int c1d = Isdigit(c1);
	const int c2d = Isdigit(c2);

	if(c1d && c2d)
		return (int)StrtoI32(pDigitStart1, NULL, 10) - (int)StrtoI32(pStart2 + (pDigitStart1 - pStart1), NULL, 10);

	if(c1d != c2d)  // If one char is decimal and the other is not..
		return c1d ? 1 : -1;

	return ((uint8_t)c1 - (uint8_t)c2);
}

EASTDC_API int StricmpAlnum(const char16_t* pString1, const char16_t* pString2)
{
	char16_t c1, c2;
	const char16_t* pStart1      = pString1;
	const char16_t* pStart2      = pString2;
	const char16_t* pDigitStart1 = pString1;

	while(((c1 = Tolower(*pString1++)) == (c2 = Tolower(*pString2++))) && c1)
	{
		if(!Isdigit(c1))
			pDigitStart1 = pString1;
	}

	const int c1d = Isdigit(c1);
	const int c2d = Isdigit(c2);

	if(c1d && c2d)
		return (int)StrtoI32(pDigitStart1, NULL, 10) - (int)StrtoI32(pStart2 + (pDigitStart1 - pStart1), NULL, 10);

	if(c1d != c2d)  // If one char is decimal and the other is not..
		return c1d ? 1 : -1;

	return ((uint16_t)c1 - (uint16_t)c2);
}

EASTDC_API int StrcmpNumeric(const char* pString1, const char* pString2, 
							 size_t length1, size_t length2, 
							 char decimal, char thousandsSeparator)
{
	// To do: Implement this function. Ask Paul Pedriana to implement this if you need it.
	EA_UNUSED(pString1);
	EA_UNUSED(pString2);
	EA_UNUSED(length1);
	EA_UNUSED(length2);
	EA_UNUSED(decimal);
	EA_UNUSED(thousandsSeparator);

	return 0;
}

EASTDC_API int StrcmpNumeric(const char16_t* pString1, const char16_t* pString2, 
							 size_t length1, size_t length2, 
							 char16_t decimal, char16_t thousandsSeparator)
{
	// To do: Implement this function. Ask Paul Pedriana to implement this if you need it.
	EA_UNUSED(pString1);
	EA_UNUSED(pString2);
	EA_UNUSED(length1);
	EA_UNUSED(length2);
	EA_UNUSED(decimal);
	EA_UNUSED(thousandsSeparator);

	return 0;
}

EASTDC_API int StrcmpNumeric(const char32_t* pString1, const char32_t* pString2, 
							 size_t length1, size_t length2, 
							 char32_t decimal, char32_t thousandsSeparator)
{
	// To do: Implement this function. Ask Paul Pedriana to implement this if you need it.
	EA_UNUSED(pString1);
	EA_UNUSED(pString2);
	EA_UNUSED(length1);
	EA_UNUSED(length2);
	EA_UNUSED(decimal);
	EA_UNUSED(thousandsSeparator);

	return 0;
}

EASTDC_API int StricmpNumeric(const char* pString1, const char* pString2, 
							  size_t length1, size_t length2, 
							  char decimal, char thousandsSeparator)
{
	// To do: Implement this function. Ask Paul Pedriana to implement this if you need it.
	EA_UNUSED(pString1);
	EA_UNUSED(pString2);
	EA_UNUSED(length1);
	EA_UNUSED(length2);
	EA_UNUSED(decimal);
	EA_UNUSED(thousandsSeparator);

	return 0;
}

EASTDC_API int StricmpNumeric(const char16_t* pString1, const char16_t* pString2, 
							  size_t length1, size_t length2, 
							  char16_t decimal, char16_t thousandsSeparator)
{
	// To do: Implement this function. Ask Paul Pedriana to implement this if you need it.
	EA_UNUSED(pString1);
	EA_UNUSED(pString2);
	EA_UNUSED(length1);
	EA_UNUSED(length2);
	EA_UNUSED(decimal);
	EA_UNUSED(thousandsSeparator);

	return 0;
}

EASTDC_API int StricmpNumeric(const char32_t* pString1, const char32_t* pString2, 
							  size_t length1, size_t length2, 
							  char32_t decimal, char32_t thousandsSeparator)
{
	// To do: Implement this function. Ask Paul Pedriana to implement this if you need it.
	EA_UNUSED(pString1);
	EA_UNUSED(pString2);
	EA_UNUSED(length1);
	EA_UNUSED(length2);
	EA_UNUSED(decimal);
	EA_UNUSED(thousandsSeparator);

	return 0;
}

///////////////////////////////////////////////////////////////////////////////
// EcvtBuf / FcvtBuf
//
#if EASTDC_NATIVE_FCVT    
	EASTDC_API char* EcvtBuf(double dValue, int nDigitCount, int* decimalPos, int* sign, char* buffer)
	{
		#ifdef __GNUC__
			const char* const pResult =  ecvt(dValue, nDigitCount, decimalPos, sign);
		#else
			const char* const pResult = _ecvt(dValue, nDigitCount, decimalPos, sign);
		#endif

		strcpy(buffer, pResult);

		#if EASTDC_NATIVE_FCVT_SHORT
			// For ecvt, nDigitCount is the resulting length of the buffer of digits, regardless of the decimal point location.
			if(nDigitCount > 15) // The '> 15' part is a quick check to avoid the rest of the code for most cases.
			{
				int len = (int)strlen(buffer);

				while(len < nDigitCount)
					buffer[len++] = '0';
				buffer[len] = 0;
			}
		#endif

		return buffer;
	}

	EASTDC_API char* FcvtBuf(double dValue, int nDigitCountAfterDecimal, int* decimalPos, int* sign, char* buffer)
	{
		#ifdef __GNUC__
			const char* const pResult =  fcvt(dValue, nDigitCountAfterDecimal, decimalPos, sign);
		#else
			char pResult[_CVTBUFSIZE+1];
			_fcvt_s(pResult, sizeof(pResult), dValue, nDigitCountAfterDecimal, decimalPos, sign);
		#endif

		strcpy(buffer, pResult);

		#if EASTDC_NATIVE_FCVT_SHORT
			// For fcvt, nDigitCount is the resulting length of the buffer of digits after the decimal point location.
			nDigitCountAfterDecimal += *decimalPos;

			if(nDigitCountAfterDecimal > 15) // The '> 15' part is a quick check to avoid the rest of the code for most cases.
			{
				int len = (int)strlen(buffer);

				while(len < nDigitCountAfterDecimal)
					buffer[len++] = '0';
				buffer[len] = 0;
			}
		#endif

		return buffer;
	}

#else

	#if defined(EA_COMPILER_MSVC)
		#include <float.h>
		#define isnan(x)  _isnan(x)
	  //#define isinf(x) !_finite(x)
	#endif

	#if !defined(isnan)

		inline bool isnan(double fValue)
		{
			const union {
				double  f;
				int64_t i;
			} converter = { fValue };

			// An IEEE real value is a NaN if all exponent bits are one and
			// the mantissa is not zero.
			return (converter.i & ~kFloat64SignMask) > kFloat64ExponentMask;
		}
	#endif

	union DoubleShape
	{
		double   mValue;
		uint32_t mUint64;

		#if defined(EA_SYSTEM_LITTLE_ENDIAN)
			struct numberStruct
			{
				unsigned int fraction1 : 32;
				unsigned int fraction0 : 20;
				unsigned int exponent  : 11;
				unsigned int sign      :  1;
			} mNumber;
		#else
			struct numberStruct
			{
				unsigned int sign      :  1;
				unsigned int exponent  : 11;
				unsigned int fraction0 : 20;
				unsigned int fraction1 : 32;
			} mNumber;
		#endif
	};

	union FloatShape
	{
		float    mValue;
		uint32_t mUint32;

		#if defined(EA_SYSTEM_LITTLE_ENDIAN)
			struct numberStruct
			{
				unsigned int fraction : 23;
				unsigned int exponent :  8;
				unsigned int sign     :  1;
			} mNumber;
		#else
			struct numberStruct
			{
				unsigned int sign     :  1;
				unsigned int exponent :  8;
				unsigned int fraction : 23;
			} mNumber;
		#endif
	};

	EASTDC_API char* EcvtBuf(double dValue, int nDigitCount, int* decimalPos, int* sign, char* buffer)
	{
		int      nDigitCountAfterDecimal;
		double   fract;
		double   integer;
		double   tmp;
		int      neg = 0;
		int      expcnt = 0;
		char* buf = buffer;
		char* t = buf;
		char* p = buf + 62;
		char* pbuf = p;

		// We follow the same preconditions as Microsoft does with its _ecvt function.
		EA_ASSERT((nDigitCount >= 0) && (decimalPos != NULL) && (sign != NULL) && (buffer != NULL));

		// assume decimal to left of digits in string
		*decimalPos = 0;

		// To consider: Enable the following.
		//if(nDigitCount > 16) // It turns out that we can't get any more precision than this.
		//   nDigitCount = 16; // Any digits beyond 16 would be nearly meaningless.

		if(sizeof(double) == sizeof(float)) // If the user has the compiler set to use doubles that are smaller...
		{
			FloatShape floatShape;
			floatShape.mValue = (float)dValue; // This should be a lossless conversion.

			if(floatShape.mNumber.exponent == 0xff) // If not finite...
			{
				if(floatShape.mUint32 & 0x007fffff) // If is a NAN...
				{
					*t++ = 'N';
					*t++ = 'A';
					*t++ = 'N';
				}
				else
				{
					*t++ = 'I';
					*t++ = 'N';
					*t++ = 'F';
				}
				*t = 0;
				return buffer;
			}
		}
		else
		{
			DoubleShape doubleShape;
			doubleShape.mValue = dValue;

			if(doubleShape.mNumber.exponent == 0x7ff) // If not finite...
			{
				if(isnan(dValue)) // If is a NAN...
				{
					*t++ = 'N';
					*t++ = 'A';
					*t++ = 'N';
				}
				else
				{
					*t++ = 'I';
					*t++ = 'N';
					*t++ = 'F';
				}
				*t = 0;
				return buffer;
			}
		}

		if(dValue < 0)
		{
			neg  = 1;
			dValue = -dValue;
		}

		fract = modf(dValue, &integer);

		if(dValue >= 1.0f)
		{
			for(; integer; ++expcnt)
			{
				tmp = modf(integer * 0.1, &integer);
				*p-- = (char)((int)((tmp + 0.01f) * 10.0f) + '0');
				EA_ASSERT(p >= buffer);
			}
		}

		*t++ = 0;   // Extra slot for rounding
		buf += 1;   // Point return value to beginning of string.

		int tempExp = expcnt;
		nDigitCountAfterDecimal = nDigitCount - expcnt;
		
		if(expcnt)
		{
			//if expcnt > nDigitCount, need to round the integer part, and reset expcnt
			if(expcnt > nDigitCount)
			{
				pbuf = p + nDigitCount + 1;

				if(*pbuf >= '5')
				{
					do
					{
						pbuf--;
						if(++*pbuf <= '9')
							break;
						*pbuf = '0';
					}
					while(pbuf >= p+1);
				}

				expcnt = nDigitCount;
				fract = 0.0;//no more rounding will be needed down below!
			}

			for(++p; expcnt--;)
				*t++ = *p++;
		}

		if(nDigitCountAfterDecimal >= 0)
		{
			// Per spec, don't actually put decimal in string, just let caller know where it should be...
			*decimalPos = (int)(ptrdiff_t)(t - buf); // Count of chars into string when to place decimal point
		}
		else
			*decimalPos = (int)tempExp;

		bool leading = dValue < 1.0f ? true : false;//for Ecvt, leading zeros need to be omitted and decimalPos needs to be readjusted
		while((nDigitCountAfterDecimal > 0) && fract)
		{
			fract = modf(fract * 10.0f, &tmp);
			
			if(leading && (int)tmp == 0)
			{
				(*decimalPos)--;
				continue;
			}
			else
			{
				leading = false;
				*t++  = (char)((int)tmp + '0');
				nDigitCountAfterDecimal -= 1;
			}
		} 
		
		if(fract)
		{
			char* scan = (t - 1);

			// round off the number
			modf(fract * 10.0f, &tmp);

			if(tmp > 4)
			{
				for(; ; --scan)
				{
					if(*scan == '.')
						scan -= 1;
					if(++*scan <= '9')
						break;
					*scan = '0';
					if(scan == buf)
					{
						*--scan = '1';
						buf -= 1;      // Rounded into holding spot
						++*decimalPos;  // This line added by Paul Pedriana, May 8 2008, in order to fix a bug where ("%.1f", 0.952) gave "0.1" instead of "1.0". I need to investigate this more to verify the fix.
						break;
					}
				}
			} 
			else if(neg)
			{
				// fix ("%.3f", -0.0004) giving -0.000
				for( ; ; scan -= 1)
				{
					if(scan <= buf)
						break;
					if(*scan == '.')
						scan -= 1;
					if(*scan != '0')
						break;
					if(scan == buf)
						neg = 0;
				}
			}
		}
		
		if(nDigitCountAfterDecimal<0)//this means the digitcount is smaller than integre part and need to round the integer part
			nDigitCountAfterDecimal = 0;
		
		while(nDigitCountAfterDecimal--)
			*t++ = '0';
		*t++ = 0; // Always terminate the string of digits

		if(*buffer == 0) // If the above rounding place wasn't necessary...
			memmove(buffer, buffer + 1, (size_t)(t - (buffer + 1)));

		*sign = neg ? 1 : 0;

		return buffer;

	}

	EASTDC_API char* FcvtBuf(double dValue, int nDigitCountAfterDecimal, int* decimalPos, int* sign, char* buffer)
	{
		double   fract;
		double   integer;
		double   tmp;
		int      neg = 0;
		int      expcnt = 0;
		char* buf = buffer;
		char* t = buf;
		char* p = buf + 62;

		// We follow the same preconditions as Microsoft does with its _fcvt function.
		EA_ASSERT((nDigitCountAfterDecimal >= 0) && (decimalPos != NULL) && (sign != NULL) && (buffer != NULL));

		// assume decimal to left of digits in string
		*decimalPos = 0;

		if(sizeof(double) == sizeof(float)) // If the user has the compiler set to use doubles that are smaller...
		{
			FloatShape floatShape;
			floatShape.mValue = (float)dValue; // This should be a lossless conversion.

			if(floatShape.mNumber.exponent == 0xff) // If not finite...
			{
				if(floatShape.mUint32 & 0x007fffff) // If is a NAN...
				{
					*t++ = 'N';
					*t++ = 'A';
					*t++ = 'N';
				}
				else
				{
					*t++ = 'I';
					*t++ = 'N';
					*t++ = 'F';
				}
				*t = 0;
				return buffer;
			}
		}
		else
		{
			DoubleShape doubleShape;
			doubleShape.mValue = dValue;

			if(doubleShape.mNumber.exponent == 0x7ff) // If not finite...
			{
				if(isnan(dValue)) // If is a NAN...
				{
					*t++ = 'N';
					*t++ = 'A';
					*t++ = 'N';
				}
				else
				{
					*t++ = 'I';
					*t++ = 'N';
					*t++ = 'F';
				}
				*t = 0;
				return buffer;
			}
		}

		if(dValue < 0)
		{
			neg  = 1;
			dValue = -dValue;
		}

		fract = modf(dValue, &integer);

		if(dValue >= 1.0f)
		{
			for(; integer; ++expcnt)
			{
				tmp = modf(integer * 0.1, &integer);
				*p-- = (char)((int)((tmp + 0.01f) * 10.0f) + '0');
				EA_ASSERT(p >= buffer);
			}
		}

		*t++ = 0;   // Extra slot for rounding
		buf += 1;   // Point return value to beginning of string.
		
		if(expcnt)
		{
			for(++p; expcnt--;)
				*t++ = *p++;
		}

		// Per spec, don't actually put decimal in string, just let caller know where it should be...
		*decimalPos = (int)(ptrdiff_t)(t - buf); // Count of chars into string when to place decimal point.

		// We give up trying to calculate fractions beyond 16 digits, which is the maximum possible precision with a double.
		int count = (nDigitCountAfterDecimal <= 16) ? nDigitCountAfterDecimal : 16;
		while(count && fract)
		{
			fract = modf(fract * 10.0f, &tmp);
			*t++  = (char)((int)tmp + '0');
			nDigitCountAfterDecimal--;
			count--;
		}

		if(fract)
		{
			char* scan = (t - 1);

			// round off the number
			modf(fract * 10.0f, &tmp);

			if(tmp > 4)
			{
				for(; ; --scan)
				{
					if(*scan == '.')
						scan -= 1;
					if(++*scan <= '9')
						break;
					*scan = '0';
					if(scan == buf)
					{
						*--scan = '1';
						buf -= 1;       // Rounded into holding spot
						++*decimalPos;  // This line added by Paul Pedriana, May 8 2008, in order to fix a bug where ("%.1f", 0.952) gave "0.1" instead of "1.0". I need to investigate this more to verify the fix.
						break;
					}
				}
			} 
			else if(neg)
			{
				// fix ("%.3f", -0.0004) giving -0.000
				for( ; ; --scan)
				{
					if(scan <= buf)
						break;
					if(*scan == '.')
						scan -= 1;
					if(*scan != '0')
						break;
					if(scan == buf)
						neg = 0;
				}
			}
		}

		while(nDigitCountAfterDecimal--)
			*t++ = '0';
		*t++ = 0; // Always terminate the string of digits

		if(*buffer == 0) // If the above rounding place wasn't necessary...
			memmove(buffer, buffer + 1, (size_t)(t - (buffer + 1)));

		*sign = neg ? 1 : 0;

		return buffer;
	}

	// Matching #undef for each #define above for unity build friendliness.
	#if defined(EA_COMPILER_MSVC)
		#undef isnan
	  //#undef isinf
	#endif

#endif // Compiler support

EASTDC_API char16_t* EcvtBuf(double dValue, int nDigitCount, int* decimalPos, int* sign, char16_t* buffer)
{
	// We implement this by calling the 8 bit version and copying its data.
	char   pBufferCvt8[kEcvtBufMaxSize];
	char16_t* pCurrent16 = buffer;

	EcvtBuf(dValue, nDigitCount, decimalPos, sign, pBufferCvt8);

	for(char* pCurrent8 = pBufferCvt8; *pCurrent8; ) // Do a 8 bit to 16 bit strcpy.
		*pCurrent16++ = (char16_t)(unsigned char)*pCurrent8++;

	*pCurrent16 = 0;

	return buffer;
}

EASTDC_API char32_t* EcvtBuf(double dValue, int nDigitCount, int* decimalPos, int* sign, char32_t* buffer)
{
	// We implement this by calling the 8 bit version and copying its data.
	char   pBufferCvt8[kEcvtBufMaxSize];
	char32_t* pCurrent32 = buffer;

	EcvtBuf(dValue, nDigitCount, decimalPos, sign, pBufferCvt8);

	for(char* pCurrent8 = pBufferCvt8; *pCurrent8; ) // Do a 8 bit to 32 bit strcpy.
		*pCurrent32++ = (char32_t)(unsigned char)*pCurrent8++;

	*pCurrent32 = 0;

	return buffer;
}

EASTDC_API char16_t* FcvtBuf(double dValue, int nDigitCountAfterDecimal, int* decimalPos, int* sign, char16_t* buffer)
{
	// We implement this by calling the 8 bit version and copying its data.
	char   pBufferCvt8[kEcvtBufMaxSize];
	char16_t* pCurrent16 = buffer;

	FcvtBuf(dValue, nDigitCountAfterDecimal, decimalPos, sign, pBufferCvt8);

	for(char* pCurrent8 = pBufferCvt8; *pCurrent8; ) // Do a 8 bit to 16 bit strcpy.
		*pCurrent16++ = (char16_t)(unsigned char)*pCurrent8++;

	*pCurrent16 = 0;

	return buffer;
}

EASTDC_API char32_t* FcvtBuf(double dValue, int nDigitCountAfterDecimal, int* decimalPos, int* sign, char32_t* buffer)
{
	// We implement this by calling the 8 bit version and copying its data.
	char   pBufferCvt8[kEcvtBufMaxSize];
	char32_t* pCurrent32 = buffer;

	FcvtBuf(dValue, nDigitCountAfterDecimal, decimalPos, sign, pBufferCvt8);

	for(char* pCurrent8 = pBufferCvt8; *pCurrent8; ) // Do a 8 bit to 32 bit strcpy.
		*pCurrent32++ = (char32_t)(unsigned char)*pCurrent8++;

	*pCurrent32 = 0;

	return buffer;
}

static char* X64toaCommon(uint64_t nValue, char* pBuffer, int nBase, bool bNegative)
{
	char* pCurrent = pBuffer;

	if(bNegative)
		*pCurrent++ = '-';

	char* pFirstDigit = pCurrent;

	do{
		const unsigned nDigit = (unsigned)(nValue % nBase);
		nValue /= nBase;

		if(nDigit > 9)
			*pCurrent++ = (char)(nDigit - 10 + 'a');
		else
			*pCurrent++ = (char)(nDigit + '0');
	} while(nValue > 0);

	// Need to reverse the string.
	*pCurrent-- = 0;

	do{
		const char cTemp = *pCurrent;
		*pCurrent--         = *pFirstDigit;
		*pFirstDigit++      =  cTemp;
	}while(pFirstDigit < pCurrent);

	return pBuffer;
}

static char16_t* X64toaCommon(uint64_t nValue, char16_t* pBuffer, int nBase, bool bNegative)
{
	char16_t* pCurrent = pBuffer;

	if(bNegative)
		*pCurrent++ = '-';

	char16_t* pFirstDigit = pCurrent;

	do{
		const unsigned nDigit = (unsigned)(nValue % nBase);
		nValue /= nBase;

		if(nDigit > 9)
			*pCurrent++ = (char16_t)(nDigit - 10 + 'a');
		else
			*pCurrent++ = (char16_t)(nDigit + '0');
	} while(nValue > 0);

	// Need to reverse the string.
	*pCurrent-- = 0;

	do{
		const char16_t cTemp = *pCurrent;
		*pCurrent--          = *pFirstDigit;
		*pFirstDigit++       =  cTemp;
	}while(pFirstDigit < pCurrent);

	return pBuffer;
}

static char32_t* X64toaCommon(uint64_t nValue, char32_t* pBuffer, int nBase, bool bNegative)
{
	char32_t* pCurrent = pBuffer;

	if(bNegative)
		*pCurrent++ = '-';

	char32_t* pFirstDigit = pCurrent;

	do{
		const unsigned nDigit = (unsigned)(nValue % nBase);
		nValue /= nBase;

		if(nDigit > 9)
			*pCurrent++ = (char32_t)(nDigit - 10 + 'a');
		else
			*pCurrent++ = (char32_t)(nDigit + '0');
	} while(nValue > 0);

	// Need to reverse the string.
	*pCurrent-- = 0;

	do{
		const char32_t cTemp = *pCurrent;
		*pCurrent--          = *pFirstDigit;
		*pFirstDigit++       =  cTemp;
	}while(pFirstDigit < pCurrent);

	return pBuffer;
}

EASTDC_API char* I32toa(int32_t nValue, char* pBuffer, int nBase)
{
	const bool bNegative = (nValue < 0) && (nBase == 10);

	if(bNegative)
		nValue = -nValue;

	return X64toaCommon((uint64_t)(uint32_t)nValue, pBuffer, nBase, bNegative);
}

EASTDC_API char16_t* I32toa(int32_t nValue, char16_t* pBuffer, int nBase)
{
	const bool bNegative = (nValue < 0) && (nBase == 10);

	if(bNegative)
		nValue = -nValue;

	return X64toaCommon((uint64_t)(uint32_t)nValue, pBuffer, nBase, bNegative);
}

EASTDC_API char32_t* I32toa(int32_t nValue, char32_t* pBuffer, int nBase)
{
	const bool bNegative = (nValue < 0) && (nBase == 10);

	if(bNegative)
		nValue = -nValue;

	return X64toaCommon((uint64_t)(uint32_t)nValue, pBuffer, nBase, bNegative);
}

EASTDC_API char* I64toa(int64_t nValue, char* pBuffer, int nBase)
{
	const bool bNegative = (nValue < 0) && (nBase == 10);

	if(bNegative)
		nValue = -nValue;

	return X64toaCommon((uint64_t)nValue, pBuffer, nBase, bNegative);
}

EASTDC_API char16_t* I64toa(int64_t nValue, char16_t* pBuffer, int nBase)
{
	const bool bNegative = (nValue < 0) && (nBase == 10);

	if(bNegative)
		nValue = -nValue;

	return X64toaCommon((uint64_t)nValue, pBuffer, nBase, bNegative);
}

EASTDC_API char32_t* I64toa(int64_t nValue, char32_t* pBuffer, int nBase)
{
	const bool bNegative = (nValue < 0) && (nBase == 10);

	if(bNegative)
		nValue = -nValue;

	return X64toaCommon((uint64_t)nValue, pBuffer, nBase, bNegative);
}

EASTDC_API char* U32toa(uint32_t nValue, char* pBuffer, int nBase)
{
	return X64toaCommon((uint64_t)nValue, pBuffer, nBase, 0);
}

EASTDC_API char16_t* U32toa(uint32_t nValue, char16_t* pBuffer, int nBase)
{
	return X64toaCommon((uint64_t)nValue, pBuffer, nBase, 0);
}

EASTDC_API char32_t* U32toa(uint32_t nValue, char32_t* pBuffer, int nBase)
{
	return X64toaCommon((uint64_t)nValue, pBuffer, nBase, 0);
}

EASTDC_API char* U64toa(uint64_t nValue, char* pBuffer, int nBase)
{
	return X64toaCommon(nValue, pBuffer, nBase, 0);
}

EASTDC_API char16_t* U64toa(uint64_t nValue, char16_t* pBuffer, int nBase)
{
	return X64toaCommon(nValue, pBuffer, nBase, 0);
}

EASTDC_API char32_t* U64toa(uint64_t nValue, char32_t* pBuffer, int nBase)
{
	return X64toaCommon(nValue, pBuffer, nBase, 0);
}


#define EASTDC_MAX(a, b) ((a) > (b) ? (a) : (b))

EASTDC_API char* FtoaEnglish(double dValue, char* pResult, int nResultCapacity, int nPrecision, bool bExponentEnabled)
{
	// Note that this function is a duplicate of FtoaEnglish16 but 
	// with char instead of char16_t. Modifications to either of 
	// these functions should be replicated to the other.

	int nDecimalPosition, nSign;
	int nPositionResult(0);
	int nPositionTemp(0);
	int i;
	int nExponent;

	if(nResultCapacity <= 0)
		return NULL;

	if(bExponentEnabled){
		if(dValue == 0.0)
			nExponent = 0;
		else
		{
			const double dValueAbs = fabs(dValue);
			const double dValueLog = ::log10(dValueAbs);
			nExponent = (int)::floor(dValueLog);
		}

		if((nExponent >= nPrecision) || (nExponent < -4)){    // printf's %g switches to exponential whenever exp >= precision || exp < -4.
			// Compute how many digits we need for the exponent.
			int nDigits = 1;
			int nLimit  = 10;

			while(nLimit <= nExponent){
				nLimit *= 10;
				++nDigits;
			}

			const double dExpPow = ::pow(10.0, (double)-nExponent);

			if(FtoaEnglish(dValue * dExpPow, pResult, nResultCapacity - nDigits - 2, nPrecision, false)){
				char* p = pResult + Strlen(pResult);

				*p++ = (char)'e';
				*p++ = ((nExponent < 0) ? (char)'-' : (char)'+');
				I32toa(abs(nExponent), p, 10);
				return pResult;
			}
			return NULL;
		}
	}

	// fcvt is a function that converts a floating point value to its component
	// string, sign, and decimal position. It doesn't convert it to a fully
	// finished string because sign and decimal usage usually varies between
	// locales and this function is trying to be locale-independent. It is up
	// to the user of this function to present the final data in a form that 
	// is locale-savvy. Actually, not all compilers implement fcvt.
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__   // nPrecision refers to the number of digits after the decimal point.
		const char* const pResultTemp =  fcvt(dValue, nPrecision, &nDecimalPosition, &nSign);
		#else
		char pResultTemp[_CVTBUFSIZE+1];
		_fcvt_s(pResultTemp, sizeof(pResultTemp), dValue, nPrecision, &nDecimalPosition, &nSign);
		#endif
	#else
	   char bufferTemp[kFcvtBufMaxSize];
	   const char* const pResultTemp = FcvtBuf(dValue, nPrecision, &nDecimalPosition, &nSign, bufferTemp);
	#endif

	// If the value is negative, then add a leading '-' sign.
	if(nSign){
		if(nPositionResult >= nResultCapacity){
			pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
			return NULL;
		}
		pResult[nPositionResult] = '-';
		nPositionResult++;
	}

	// If the value is < 1, then add a leading '0' digit.
	if(fabs(dValue) < 1.0){ 
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
		// GCC's fcvt has a quirk: If the input dValue is 0 (but no other value, fractional or not),
		// it yields an output string with a leading "0." So we need to make a special case to 
		// detect this here.
		if(dValue != 0.0)
	  #endif
		{
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = '0';
		}
	}

	// Read digits up to the decimal position and write them to the output string.
	if(nDecimalPosition > 0){      // If the input was something like 1000.0
		for(i = 0; (i < nDecimalPosition) && pResultTemp[nPositionTemp]; i++){
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = pResultTemp[nPositionTemp++];
		}
	}

	if(pResultTemp[nPositionTemp]){
		// Find the last of the zeroes in the pResultTemp string. We don't want
		// to add unnecessary trailing zeroes to the returned string and don't
		// want to return a decimal point in the string if it isn't necessary.
		int nFirstTrailingZeroPosition(nPositionTemp);
		int nLastPositionTemp(nPositionTemp);

		while(pResultTemp[nLastPositionTemp]){
			if(pResultTemp[nLastPositionTemp] != '0')
				nFirstTrailingZeroPosition = nLastPositionTemp + 1;
			nLastPositionTemp++;
		}

		// If there is any reason to write a decimal point, then we write 
		// it and write the data that comes after it.
		if((nFirstTrailingZeroPosition > nPositionTemp) && (nPrecision > 0)){
			// Add a decimal point.
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = '.';

			if(nDecimalPosition < 0){ // If there are zeroes after the decimal...
				for(i = nDecimalPosition; i < 0; i++){
					if(nPositionResult >= nResultCapacity){
						pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
						return NULL;
					}
					pResult[nPositionResult++] = '0';
					--nPrecision; 
				}
			}

			// Read digits after the decimal position and write them to the output string.
			for(i = 0; (i < nPrecision) && (nPositionTemp < nFirstTrailingZeroPosition) && pResultTemp[nPositionTemp]; i++){
				if(nPositionResult >= nResultCapacity){
					//What we do here is possibly erase trailing zeroes that we've written after the decimal.
					int nEndPosition = EASTDC_MAX(nPositionResult - 1, 0);
					pResult[nEndPosition] = 0;
					while((--nEndPosition > 0) && (pResult[nEndPosition] == '0'))
						pResult[nEndPosition] = 0;
					return NULL;
				}
				pResult[nPositionResult++] = pResultTemp[nPositionTemp++];
			}
		}
	}

	// Write the final terminating zero.
	if(nPositionResult >= nResultCapacity){
		pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
		return NULL;
	}
	pResult[nPositionResult] = 0;
	return pResult;
}

EASTDC_API char16_t* FtoaEnglish(double dValue, char16_t* pResult, int nResultCapacity, int nPrecision, bool bExponentEnabled)
{
	// Note that this function is a duplicate of FtoaEnglish8 but 
	// with char16_t instead of char. Modifications to either of 
	// these functions should be replicated to the other.

	int nDecimalPosition, nSign;
	int nPositionResult(0);
	int nPositionTemp(0);
	int i;
	int nExponent;

	if(nResultCapacity <= 0)
		return NULL;

	if(bExponentEnabled){
		if(dValue == 0.0)
			nExponent = 0;
		else
		{
			const double dValueAbs = fabs(dValue);
			const double dValueLog = ::log10(dValueAbs);
			nExponent = (int)::floor(dValueLog);
		}

		if((nExponent >= nPrecision) || (nExponent < -4)){    // printf's %g switches to exponential whenever exp >= mnPrecisionUsed || exp < -4.
			// Compute how many digits we need for the exponent.
			int nDigits = 1;
			int nLimit  = 10;

			while(nLimit <= nExponent){
				nLimit *= 10;
				++nDigits;
			}

			const double dExpPow = ::pow(10.0, (double)-nExponent);

			if(FtoaEnglish(dValue * dExpPow, pResult, nResultCapacity - nDigits - 2, nPrecision, false)){
				char16_t* p = pResult + Strlen(pResult);

				*p++ = (char16_t)'e';
				*p++ = ((nExponent < 0) ? (char16_t)'-' : (char16_t)'+');
				I32toa(abs(nExponent), p, 10);
				return pResult;
			}
			return NULL;
		}
	}

	// fcvt is a function that converts a floating point value to its component
	// string, sign, and decimal position. It doesn't convert it to a fully
	// finished string because sign and decimal usage usually varies between
	// locales and this function is trying to be locale-independent. It is up
	// to the user of this function to present the final data in a form that 
	// is locale-savvy. Actually, not all compilers implement fcvt.
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__
			const char* const pResultTemp =  fcvt(dValue, nPrecision, &nDecimalPosition, &nSign);
		#else
			const char* const pResultTemp = _fcvt(dValue, nPrecision, &nDecimalPosition, &nSign);
		#endif
	#else
	   char bufferTemp[kFcvtBufMaxSize];
	   const char* const pResultTemp = FcvtBuf(dValue, nPrecision, &nDecimalPosition, &nSign, bufferTemp);
	#endif

	// If the value is negative, then add a leading '-' sign.
	if(nSign){
		if(nPositionResult >= nResultCapacity){
			pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
			return NULL;
		}
		pResult[nPositionResult] = '-';
		nPositionResult++;
	}

	// If the value is < 1, then add a leading '0' digit.
	if(fabs(dValue) < 1.0){ 
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
		// GCC's fcvt has a quirk: If the input dValue is 0 (but no other value, fractional or not),
		// it yields an output string with a leading "0." So we need to make a special case to 
		// detect this here.
		if(dValue != 0.0)
	  #endif
		{
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = '0';
		}
	}

	// Read digits up to the decimal position and write them to the output string.
	if(nDecimalPosition > 0){      // If the input was something like 1000.0
		for(i = 0; (i < nDecimalPosition) && pResultTemp[nPositionTemp]; i++){
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = (char16_t)pResultTemp[nPositionTemp++];
		}
	}

	if(pResultTemp[nPositionTemp]){
		// Find the last of the zeroes in the pResultTemp string. We don't want
		// to add unnecessary trailing zeroes to the returned string and don't
		// want to return a decimal point in the string if it isn't necessary.
		int nFirstTrailingZeroPosition(nPositionTemp);
		int nLastPositionTemp(nPositionTemp);

		while(pResultTemp[nLastPositionTemp]){
			if(pResultTemp[nLastPositionTemp] != '0')
				nFirstTrailingZeroPosition = nLastPositionTemp + 1;
			nLastPositionTemp++;
		}

		// If there is any reason to write a decimal point, then we write 
		// it and write the data that comes after it.
		if((nFirstTrailingZeroPosition > nPositionTemp) && (nPrecision > 0)){
			// Add a decimal point.
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = '.';

			if(nDecimalPosition < 0){ // If there are zeroes after the decimal...
				for(i = nDecimalPosition; i < 0; i++){
					if(nPositionResult >= nResultCapacity){
						pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
						return NULL;
					}
					pResult[nPositionResult++] = '0';
					--nPrecision; 
				}
			}

			// Read digits after the decimal position and write them to the output string.
			for(i = 0; (i < nPrecision) && (nPositionTemp < nFirstTrailingZeroPosition) && pResultTemp[nPositionTemp]; i++){
				if(nPositionResult >= nResultCapacity){
					//What we do here is possibly erase trailing zeroes that we've written after the decimal.
					int nEndPosition = EASTDC_MAX(nPositionResult - 1, 0);
					pResult[nEndPosition] = 0;
					while((--nEndPosition > 0) && (pResult[nEndPosition] == '0'))
						pResult[nEndPosition] = 0;
					return NULL;
				}
				pResult[nPositionResult++] = (char16_t)pResultTemp[nPositionTemp++];
			}
		}
	}

	// Write the final terminating zero.
	if(nPositionResult >= nResultCapacity){
		pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
		return NULL;
	}
	pResult[nPositionResult] = 0;
	return pResult;
}

EASTDC_API char32_t* FtoaEnglish(double dValue, char32_t* pResult, int nResultCapacity, int nPrecision, bool bExponentEnabled)
{
	// Note that this function is a duplicate of FtoaEnglish8 but 
	// with char32_t instead of char. Modifications to either of 
	// these functions should be replicated to the other.

	int nDecimalPosition, nSign;
	int nPositionResult(0);
	int nPositionTemp(0);
	int i;
	int nExponent;

	if(nResultCapacity <= 0)
		return NULL;

	if(bExponentEnabled){
		if(dValue == 0.0)
			nExponent = 0;
		else
		{
			const double dValueAbs = fabs(dValue);
			const double dValueLog = ::log10(dValueAbs);
			nExponent = (int)::floor(dValueLog);
		}

		if((nExponent >= nPrecision) || (nExponent < -4)){    // printf's %g switches to exponential whenever exp >= mnPrecisionUsed || exp < -4.
			// Compute how many digits we need for the exponent.
			int nDigits = 1;
			int nLimit  = 10;

			while(nLimit <= nExponent){
				nLimit *= 10;
				++nDigits;
			}

			const double dExpPow = ::pow(10.0, (double)-nExponent);

			if(FtoaEnglish(dValue * dExpPow, pResult, nResultCapacity - nDigits - 2, nPrecision, false)){
				char32_t* p = pResult + Strlen(pResult);

				*p++ = (char32_t)'e';
				*p++ = ((nExponent < 0) ? (char32_t)'-' : (char32_t)'+');
				I32toa(abs(nExponent), p, 10);
				return pResult;
			}
			return NULL;
		}
	}

	// fcvt is a function that converts a floating point value to its component
	// string, sign, and decimal position. It doesn't convert it to a fully
	// finished string because sign and decimal usage usually varies between
	// locales and this function is trying to be locale-independent. It is up
	// to the user of this function to present the final data in a form that 
	// is locale-savvy. Actually, not all compilers implement fcvt.
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__
			const char* const pResultTemp =  fcvt(dValue, nPrecision, &nDecimalPosition, &nSign);
		#else
			const char* const pResultTemp = _fcvt(dValue, nPrecision, &nDecimalPosition, &nSign);
		#endif
	#else
	   char bufferTemp[kFcvtBufMaxSize];
	   const char* const pResultTemp = FcvtBuf(dValue, nPrecision, &nDecimalPosition, &nSign, bufferTemp);
	#endif

	// If the value is negative, then add a leading '-' sign.
	if(nSign){
		if(nPositionResult >= nResultCapacity){
			pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
			return NULL;
		}
		pResult[nPositionResult] = '-';
		nPositionResult++;
	}

	// If the value is < 1, then add a leading '0' digit.
	if(fabs(dValue) < 1.0){ 
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
		// GCC's fcvt has a quirk: If the input dValue is 0 (but no other value, fractional or not),
		// it yields an output string with a leading "0." So we need to make a special case to 
		// detect this here.
		if(dValue != 0.0)
	  #endif
		{
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = '0';
		}
	}

	// Read digits up to the decimal position and write them to the output string.
	if(nDecimalPosition > 0){      // If the input was something like 1000.0
		for(i = 0; (i < nDecimalPosition) && pResultTemp[nPositionTemp]; i++){
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = (char32_t)pResultTemp[nPositionTemp++];
		}
	}

	if(pResultTemp[nPositionTemp]){
		// Find the last of the zeroes in the pResultTemp string. We don't want
		// to add unnecessary trailing zeroes to the returned string and don't
		// want to return a decimal point in the string if it isn't necessary.
		int nFirstTrailingZeroPosition(nPositionTemp);
		int nLastPositionTemp(nPositionTemp);

		while(pResultTemp[nLastPositionTemp]){
			if(pResultTemp[nLastPositionTemp] != '0')
				nFirstTrailingZeroPosition = nLastPositionTemp + 1;
			nLastPositionTemp++;
		}

		// If there is any reason to write a decimal point, then we write 
		// it and write the data that comes after it.
		if((nFirstTrailingZeroPosition > nPositionTemp) && (nPrecision > 0)){
			// Add a decimal point.
			if(nPositionResult >= nResultCapacity){
				pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
				return NULL;
			}
			pResult[nPositionResult++] = '.';

			if(nDecimalPosition < 0){ // If there are zeroes after the decimal...
				for(i = nDecimalPosition; i < 0; i++){
					if(nPositionResult >= nResultCapacity){
						pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
						return NULL;
					}
					pResult[nPositionResult++] = '0';
					--nPrecision; 
				}
			}

			// Read digits after the decimal position and write them to the output string.
			for(i = 0; (i < nPrecision) && (nPositionTemp < nFirstTrailingZeroPosition) && pResultTemp[nPositionTemp]; i++){
				if(nPositionResult >= nResultCapacity){
					//What we do here is possibly erase trailing zeroes that we've written after the decimal.
					int nEndPosition = EASTDC_MAX(nPositionResult - 1, 0);
					pResult[nEndPosition] = 0;
					while((--nEndPosition > 0) && (pResult[nEndPosition] == '0'))
						pResult[nEndPosition] = 0;
					return NULL;
				}
				pResult[nPositionResult++] = (char32_t)pResultTemp[nPositionTemp++];
			}
		}
	}

	// Write the final terminating zero.
	if(nPositionResult >= nResultCapacity){
		pResult[EASTDC_MAX(nPositionResult - 1, 0)] = 0;
		return NULL;
	}
	pResult[nPositionResult] = 0;
	return pResult;
}

EASTDC_API double StrtodEnglish(const char* pValue, char** ppEnd)
{
	// This implementation is an exact copy of StrtodEnglish but 
	// with char in place of char16_t. For the time being, if 
	// you do maintenance on either of these functions, you need to 
	// copy the result to the other version.
	int            c;
	double         dTotal(0.0);
	char        chSign('+');
	const char* pEnd = pValue;

	while(Isspace(*pValue))
		++pValue;    //Remove leading spaces.

	pEnd =  pValue;
	c    = *pValue++;
	if(c == '-' || c == '+'){
		chSign = (char)c;
		pEnd   = pValue;
		c      = *pValue++;
	}

	while((unsigned)(c - '0') < 10){
		dTotal = (10 * dTotal) + (c - '0');
		pEnd = pValue;
		c = *pValue++;
	}

	if(c == '.'){
		double dMultiplier(1); //Possibly some BCD variable would be more accurate.

		pEnd = pValue;
		c    = *pValue++;
		while((unsigned)(c - '0') < 10){
			dMultiplier *= 0.1;
			dTotal += (c - '0') * dMultiplier;
			pEnd = pValue;
			c    = *pValue++;
		}
	}

	if(c == 'e' || c == 'E'){
		int     nExponentValue(0);
		double  dExponentTotal;
		char chExponentSign('+');

		pEnd = pValue;
		c    = *pValue++; //Move past the exponent.

		if(c == '-' || c == '+'){
			chExponentSign = (char)c;
			pEnd = pValue;
			c    = *pValue++; //Move past the '+' or '-' sign.
		}

		while((unsigned)(c - '0') < 10){
			nExponentValue = (10 * nExponentValue) + (c - '0');
			pEnd = pValue;
			c    = *pValue++;
		}

		dExponentTotal = ::pow(10.0, (double)nExponentValue); // The CRT pow function is actually somewhat slow and weak.
															  // It would be very nice to change this to at least implement
		if(chExponentSign == '-')                             // the low exponents with a lookup table.
			dExponentTotal = 1/dExponentTotal;
		dTotal *= dExponentTotal;
	}

	if(ppEnd)
		*ppEnd = (char*)pEnd;

	if(chSign == '-')
		return -dTotal;
	return dTotal;
}

EASTDC_API double StrtodEnglish(const char16_t* pValue, char16_t** ppEnd)
{
	// This implementation is an exact copy of StrtodEnglish8 but 
	// with char16_t in place of char. For the time being, if you
	// do maintenance on either of these functions, you need to 
	// copy the result to the other version.
	char16_t        c;
	double          dTotal(0.0);
	char16_t        chSign('+');
	const char16_t* pEnd = pValue;

	while(Isspace(*pValue))
		++pValue;    // Remove leading spaces.

	pEnd =  pValue;
	c    = *pValue++;
	if(c == '-' || c == '+'){
		chSign = (char16_t)c;
		pEnd   = pValue;
		c      = *pValue++;
	}

	while((unsigned)(c - '0') < 10){
		dTotal = (10 * dTotal) + (c - '0');
		pEnd = pValue;
		c = *pValue++;
	}

	if(c == '.'){
		double dMultiplier(1); // Possibly some BCD variable would be more accurate.

		pEnd = pValue;
		c    = *pValue++;
		while((unsigned)(c - '0') < 10){
			dMultiplier *= 0.1;
			dTotal += (c - '0') * dMultiplier;
			pEnd = pValue;
			c    = *pValue++;
		}
	}

	if(c == 'e' || c == 'E'){
		int      nExponentValue(0);
		double   dExponentTotal;
		char16_t chExponentSign('+');

		pEnd = pValue;
		c    = *pValue++; //Move past the exponent.

		if(c == '-' || c == '+'){
			chExponentSign = (char16_t)c;
			pEnd = pValue;
			c    = *pValue++; // Move past the '+' or '-' sign.
		}

		while((unsigned)(c - '0') < 10){
			nExponentValue = (int)((10 * nExponentValue) + (c - '0'));
			pEnd = pValue;
			c    = *pValue++;
		}

		dExponentTotal = ::pow(10.0, (double)nExponentValue);  // The CRT pow function is actually somewhat slow and weak.
															   // It would be very nice to change this to at least implement
		if(chExponentSign == '-')                              // the low exponents with a lookup table.
			dExponentTotal = 1/dExponentTotal;
		dTotal *= dExponentTotal;
	}

	if(ppEnd)
		*ppEnd = (char16_t*)pEnd;

	if(chSign == '-')
		return -dTotal;
	return dTotal;
}

EASTDC_API double StrtodEnglish(const char32_t* pValue, char32_t** ppEnd)
{
	// This implementation is an exact copy of StrtodEnglish8 but 
	// with char32_t in place of char. For the time being, if you
	// do maintenance on either of these functions, you need to 
	// copy the result to the other version.
	char32_t        c;
	double          dTotal(0.0);
	char32_t        chSign('+');
	const char32_t* pEnd = pValue;

	while(Isspace(*pValue))
		++pValue;    // Remove leading spaces.

	pEnd =  pValue;
	c    = *pValue++;
	if(c == '-' || c == '+'){
		chSign = (char32_t)c;
		pEnd   = pValue;
		c      = *pValue++;
	}

	while((c >= '0') && (c <= '9')){
		dTotal = (10 * dTotal) + (c - '0');
		pEnd = pValue;
		c = *pValue++;
	}

	if(c == '.'){
		double dMultiplier(1); // Possibly some BCD variable would be more accurate.

		pEnd = pValue;
		c    = *pValue++;
		while((c >= '0') && (c <= '9')){
			dMultiplier *= 0.1;
			dTotal += (c - '0') * dMultiplier;
			pEnd = pValue;
			c    = *pValue++;
		}
	}

	if(c == 'e' || c == 'E'){
		int      nExponentValue(0);
		double   dExponentTotal;
		char32_t chExponentSign('+');

		pEnd = pValue;
		c     = *pValue++; //Move past the exponent.

		if(c == '-' || c == '+'){
			chExponentSign = (char32_t)c;
			pEnd = pValue;
			c    = *pValue++; // Move past the '+' or '-' sign.
		}

		while((c >= '0') && (c <= '9')){
			nExponentValue = (int)((10 * nExponentValue) + (c - '0'));
			pEnd = pValue;
			c    = *pValue++;
		}

		dExponentTotal = ::pow(10.0, (double)nExponentValue);  // The CRT pow function is actually somewhat slow and weak.
															   // It would be very nice to change this to at least implement
		if(chExponentSign == '-')                              // the low exponents with a lookup table.
			dExponentTotal = 1/dExponentTotal;
		dTotal *= dExponentTotal;
	}

	if(ppEnd)
		*ppEnd = (char32_t*)pEnd;

	if(chSign == '-')
		return -dTotal;
	return dTotal;
}

static uint64_t StrtoU64Common(const char* pValue, char** ppEnd, int nBase, bool bUnsigned)
{
	uint64_t       nValue(0);                 // Current value
	const char* p = pValue;                // Current position
	char        c;                         // Temp value
	char        chSign('+');               // One of either '+' or '-'
	bool           bDigitWasRead(false);      // True if any digits were read.
	bool           bOverflowOccurred(false);  // True if integer overflow occurred.

	// Skip leading whitespace
	c = *p++;
	while(Isspace(c))
		c = *p++;

	// Check for sign.
	if((c == '-') || (c == '+')){
		chSign = c;
		c = *p++;
	}

	// Do checks on nBase.
	if((nBase < 0) || (nBase == 1) || (nBase > 36)){
		if(ppEnd)
			*ppEnd = (char*)pValue;
		return 0;
	}
	else if(nBase == 0){
		// Auto detect one of base 8, 10, or 16. 
		if(c != '0')
			nBase = 10;
		else if(*p == 'x' || *p == 'X')
			nBase = 16;
		else
			nBase = 8;
	}
	if(nBase == 16){
		// If there is a leading '0x', then skip past it.
		if((c == '0') && ((*p == 'x') || (*p == 'X'))) {
			++p;
			c = *p++;
		}
	}

	// If nValue exceeds this, an integer overflow is reported.
	#if (EA_PLATFORM_WORD_SIZE >= 8)
		const uint64_t nMaxValue(UINT64_MAX / nBase);
		const uint64_t nModValue(UINT64_MAX % nBase);
	#else
		// 32 bit platforms are very slow at doing 64 bit div and mod operations.
		uint64_t nMaxValue;
		uint64_t nModValue;

		switch(nBase)
		{
			case 2:
				nMaxValue = UINT64_C(9223372036854775807);
				nModValue = 1;
				break;
			case 8:
				nMaxValue = UINT64_C(2305843009213693951);
				nModValue = 7;
				break;
			case 10:
				nMaxValue = UINT64_C(1844674407370955161);
				nModValue = 5;
				break;
			case 16:
				nMaxValue = UINT64_C(1152921504606846975);
				nModValue = 15;
				break;
			default:
				nMaxValue = (UINT64_MAX / nBase);
				nModValue = (UINT64_MAX % nBase);
				break;
		}
	#endif

	for(unsigned nCurrentDigit; ; ){
		if(Isdigit(c))
			nCurrentDigit = (unsigned)(c - '0');
		else if(Isalpha(c))
			nCurrentDigit = (unsigned)(Toupper(c) - 'A' + 10);
		else
			break; // The digit is invalid.

		if(nCurrentDigit >= (unsigned)nBase)
			break; // The digit is invalid.

		bDigitWasRead = true;

		// Check for overflow.
		if((nValue < nMaxValue) || ((nValue == nMaxValue) && ((uint64_t)nCurrentDigit <= nModValue)))
			nValue = (nValue * nBase) + nCurrentDigit;
		else
			bOverflowOccurred = true; // Set the flag, but continue processing.

		c = *p++;
	}

	--p; // Go back to the last character

	if(!bDigitWasRead){
		if(ppEnd)
			p = pValue; // We'll assign 'ppEnd' below.
	}
	else if(bOverflowOccurred || (!bUnsigned && (((chSign == '-') && (nValue > ((uint64_t)INT64_MAX + 1))) || ((chSign == '+') && (nValue > (uint64_t)INT64_MAX))))){
		// Integer overflow occurred.
		if(bUnsigned)
			nValue = UINT64_MAX;
		else if(chSign == '-')
			nValue = (uint64_t)INT64_MAX + 1; // INT64_MAX + 1 is the same thing as -INT64_MIN with most compilers.
		else
			nValue = INT64_MAX;

		errno = ERANGE; // The standard specifies that we set this value.
	}

	if(ppEnd)
		*ppEnd = (char*)p;

	if(chSign == '-')
		nValue = -nValue;

	return nValue;
}

EASTDC_API int64_t StrtoI64(const char* pString, char** ppStringEnd, int nBase)
{
	return (int64_t)StrtoU64Common(pString, ppStringEnd, nBase, false);
}

EASTDC_API uint64_t StrtoU64(const char* pString, char** ppStringEnd, int nBase)
{
	return StrtoU64Common(pString, ppStringEnd, nBase, true);
}

EASTDC_API size_t ReduceFloatString(char* pString, size_t nLength)
{
	if(nLength == (size_t)-1)
		nLength = strlen(pString);

	size_t nNewLength(nLength);

	if(nLength > 0)
	{
		// Get the decimal index and exponent index. We won't chop off any zeros 
		// unless they are after the decimal position and before an exponent position.
		int nDecimalIndex  = -1;
		int nExponentIndex = -1;
		int nCurrentIndex  =  0;

		while(nCurrentIndex < (int)nLength)
		{
			if(pString[nCurrentIndex] == '.')
				nDecimalIndex = nCurrentIndex;
			if((pString[nCurrentIndex] == 'e') || (pString[nCurrentIndex] == 'E'))
				nExponentIndex = nCurrentIndex;
			nCurrentIndex++;
		}

		// Now we need to go to the end of the string and walk backwards to 
		// find any contiguous zero digits after a decimal point.
		if(nDecimalIndex >= 0) // If there is any decimal point...
		{
			const int nFirstDigitToCheck(nDecimalIndex + 1);
			const int nLastDigitToCheck ((nExponentIndex >= 0) ? (nExponentIndex - 1) : (int)(nLength - 1));

			nCurrentIndex = nLastDigitToCheck;

			while(nCurrentIndex >= nFirstDigitToCheck)
			{
				// assert((pString[nCurrentIndex] >= '0') && (pString[nCurrentIndex] <= '9'));

				if(pString[nCurrentIndex] == '0')
				{
					// Copy the string downward. Note that we copy the trailing 
					// terminator of the string as well.
					for(int i = nCurrentIndex; i < (int)nNewLength; i++)
						pString[i] = pString[i + 1]; // Copy the string downward.
					nNewLength--;
				}
				else
					break;
				nCurrentIndex--;
			}
		}
		else
		{
			// If the string is all zeroes, convert it to just one zero.
			size_t i;

			for(i = 0; (i < nLength) && (pString[i] == '0'); i++)
				{ } // Do nothing.

			if(i == nLength)
				nLength = 0; // And fall through to the code below.
		}

		// It is possible that the input string was "000", in which case the above code would 
		// erase the entire string. Here we simply make a string of "0" and return it.
		if(nLength == 0)
		{
			pString[0] = '0';
			pString[1] =  0;
			nNewLength =  1;
		}
		else
		{
			// We may have a number such as "234.", in which case we remove the trailing decimal.
			if((nDecimalIndex >= 0) && (nDecimalIndex == ((int)(unsigned)nNewLength - 1)))
			{
				pString[nDecimalIndex] = 0;
				nNewLength--;
			}

			size_t i;

			// It is also posible that we now have a string like "0." or "000." or just ".".
			// In this case, we simply set the string to "0".
			for(i = 0; i < nNewLength; i++)
			{
				if((pString[i] != '0') && (pString[i] != '.'))
					break;
			}

			if(i == nNewLength) // If the string was all zeros...
			{
				pString[0] = '0';
				pString[1] = 0;
				nNewLength = 1;
			}

			if((nNewLength >= 3) && (pString[0] == '0') && (pString[1] == '.'))   // If we have "0.x"
			{
				memmove(pString, pString + 1, nNewLength * sizeof(char));
				nNewLength--;
			}
		}
	}

	return nNewLength;
}

EASTDC_API size_t ReduceFloatString(char16_t* pString, size_t nLength)
{
	// We implement this by calling the 8 bit version and copying its data.
	char   pBuffer8[64];
	char*  pCurrent8;
	char16_t* pCurrent16;
	size_t    n = 0;

	if(nLength < 63)
		nLength = 63;

	for(pCurrent8 = pBuffer8, pCurrent16 = pString; *pCurrent16 && (n < nLength); ++n) // Do a 16 bit to 8 bit strcpy.
		*pCurrent8++ = (char)(unsigned char)*pCurrent16++;
	
	*pCurrent8 = 0;

	n = ReduceFloatString(pBuffer8, n);

	for(pCurrent8 = pBuffer8, pCurrent16 = pString; *pCurrent8; ) // Do a 8 bit to 16 bit strcpy.
		*pCurrent16++ = (char16_t)(unsigned char)*pCurrent8++;

	*pCurrent16 = 0;

	return n;
}

EASTDC_API size_t ReduceFloatString(char32_t* pString, size_t nLength)
{
	// We implement this by calling the 8 bit version and copying its data.
	char   pBuffer8[64];
	char*  pCurrent8;
	char32_t* pCurrent32;
	size_t    n = 0;

	if(nLength < 63)
		nLength = 63;

	for(pCurrent8 = pBuffer8, pCurrent32 = pString; *pCurrent32 && (n < nLength); ++n) // Do a 32 bit to 8 bit strcpy.
		*pCurrent8++ = (char)(unsigned char)*pCurrent32++;
	
	*pCurrent8 = 0;

	n = ReduceFloatString(pBuffer8, n);

	for(pCurrent8 = pBuffer8, pCurrent32 = pString; *pCurrent8; ) // Do a 8 bit to 32 bit strcpy.
		*pCurrent32++ = (char32_t)(unsigned char)*pCurrent8++;

	*pCurrent32 = 0;

	return n;
}

EASTDC_API size_t GetEnvironmentVar(const char* pName, char* pValue, size_t valueCapacity)
{
	#if defined(EA_PLATFORM_WINDOWS) && EA_WINAPI_FAMILY_PARTITION(EA_WINAPI_PARTITION_DESKTOP)
		DWORD dwLength = GetEnvironmentVariableA(pName, pValue, (DWORD)valueCapacity);

		if(dwLength == 0)
		{
			if(GetLastError() == ERROR_ENVVAR_NOT_FOUND)
				return (size_t)-1;
		}
		else if(dwLength > valueCapacity)
			dwLength -= 1; // On insufficient capacity, Windows returns the required capacity.

		return (size_t)dwLength;

	#elif defined(EA_PLATFORM_UNIX)
		const char* const var = getenv(pName);
		if (var)
			return Strlcpy(pValue, var, valueCapacity);
		return (size_t)-1;
	#else
		// To consider: Implement this manually for the given platform.
		// Environment variables are application globals and so we probably need to use our OSGlobal to implement this.
		EA_UNUSED(pName);
		EA_UNUSED(pValue);
		EA_UNUSED(valueCapacity);
		return (size_t)-1;
	#endif
}

EASTDC_API bool SetEnvironmentVar(const char* pName, const char* pValue)
{
	#if defined(EA_PLATFORM_WINDOWS) && EA_WINAPI_FAMILY_PARTITION(EA_WINAPI_PARTITION_DESKTOP)
		const BOOL bResult = SetEnvironmentVariableA(pName, pValue); // Windows has the same behavior as us: NULL pValue removes the variable.
		return (bResult != 0);
	#elif defined(EA_PLATFORM_UNIX)
		// The opinion of the Linux people is that you just shouldn't ever call setenv during application runtime.
		// A better solution for us is to use shared mapped memory (shm_open(), mmap()): http://www.ibm.com/developerworks/aix/library/au-spunix_sharedmemory/index.html
		if(pValue)
			return setenv(pName, pValue, 1) == 0;
		else
			return unsetenv(pName) == 0;
	#else
		// To consider: Implement this manually for the given platform.
		// Environment variables are application globals and so we probably need to use our OSGlobal to implement this.
		// The easiest way for us to implement this is with an stl/eastl map. But we don't currently have access to those
		// from this package. So we are currently stuck using something simpler, like a key=value;key=value;key=value... string.
		EA_UNUSED(pName);
		EA_UNUSED(pValue);
		return false;
	#endif
}

int ExecuteShellCommand(const char* pCommand)
{
	#if defined(EA_PLATFORM_WINDOWS) && EA_WINAPI_FAMILY_PARTITION(EA_WINAPI_PARTITION_DESKTOP)
		// Todo: verify that newlines work here and support them if not.
		return system(pCommand); // We could do this via the shell api as well.
	#elif defined(EA_PLATFORM_UNIX)
		return system(pCommand);
	#else
		EA_UNUSED(pCommand);
		return false;
	#endif
}

EASTDC_API bool SearchEnvironmentPath(const char* pFileName, char* pPath, const char* pEnvironmentVar)
{
	#if defined(EA_PLATFORM_WINDOWS) && EA_WINAPI_FAMILY_PARTITION(EA_WINAPI_PARTITION_DESKTOP)
		if(!pEnvironmentVar)
			pEnvironmentVar = "PATH";
		_searchenv(pFileName, pEnvironmentVar, pPath);
		return (*pPath != 0);

	#elif defined(DISABLED_____EA_PLATFORM_UNIX) // Need to implement this in a way that doesn't use EASTL or an allocator.
		eastl::string8 path8(EASTLAllocatorType(UTFFOUNDATION_ALLOC_PREFIX "EAProcess"));
		bool success;

		if (pEnvironmentVar)
			success = SearchEnvPathWithMode(pEnvironmentVar, pFileName, F_OK, &path8); // Just require existence.
		else
			success = SearchEnvPathWithMode("PATH", pFileName, X_OK, &path8); // Require executability.
			
		if (success)
		{
			Strcpy(pPath, path8.c_str());
			return true;
		}
		return false;

	#else
		EA_UNUSED(pFileName); 
		EA_UNUSED(pPath); 
		EA_UNUSED(pEnvironmentVar);
		return false;
	#endif
}

EASTDC_API void SetCurrentProcessPath(char* /*pPath*/)
{
}

EASTDC_API size_t GetCurrentProcessPath(char* pPath, int pathCapacity)
{
	ssize_t resultLen = readlink("/proc/self/exe", pPath, pathCapacity);
	if( resultLen != -1 )
	{
		ssize_t terminatorLocation = resultLen < (pathCapacity-1) ? resultLen : (pathCapacity-1);
		pPath[terminatorLocation] = ' ';
		return terminatorLocation;
	}
	else
	{
		pPath[0] = 0;
		return 0;
	}
}

EASTDC_API size_t GetCurrentProcessPath(char16_t* pPath, int pathCapacity)
{
	char path8[kMaxPathLength];
	GetCurrentProcessPath(path8, EAArrayCount(path8));

	const int intendedStrlen = Strlcpy(pPath, path8, pathCapacity);

	if((intendedStrlen >= 0) && (intendedStrlen < pathCapacity)) // If successful (UTF8 to UTF16 conversions can theoretically fail, if the encoded chars are bad...
		return (size_t)intendedStrlen;

	pPath[0] = 0;
	return 0;
}

EASTDC_API size_t GetCurrentProcessDirectory(char* pDirectory, int pathCapacity)
{
	ssize_t resultLen = readlink("/proc/self/exe", pDirectory, pathCapacity);
	if( resultLen != -1 )
	{
		for(int pos = resultLen; pos > 0; --pos)
		{
			if(pDirectory[pos - 1] != '/')
				pDirectory[pos - 1] = 0;
			else
				break;
		}
		return strlen(pDirectory);
	}
	else
	{
		pDirectory[0] = 0;
		return 0;
	}
}

EASTDC_API size_t GetCurrentProcessDirectory(char16_t* pDirectory, int pathCapacity)
{
	char path8[kMaxDirectoryLength];    // We don't have access to EAIO here.
	GetCurrentProcessDirectory(path8, EAArrayCount(path8));

	const int intendedStrlen = Strlcpy(pDirectory, path8, pathCapacity);

	if((intendedStrlen >= 0) && (intendedStrlen < pathCapacity)) // If successful (UTF8 to UTF16 conversions can theoretically fail, if the encoded chars are bad...
		return (size_t)intendedStrlen;

	pDirectory[0] = 0;
	return 0;
}

// The 32 bit versions of GetCurrentProcessPath and GetCurrentProcessDirectory are the same generic
// versions for all platforms, as they just route to using the platform-specific versions.
EASTDC_API size_t GetCurrentProcessPath(char32_t* pPath, int pathCapacity)
{
	char path8[kMaxPathLength];
	GetCurrentProcessPath(path8, EAArrayCount(path8));

	const int intendedStrlen = Strlcpy(pPath, path8, (size_t)pathCapacity);

	if((intendedStrlen >= 0) && (intendedStrlen < pathCapacity)) // If successful...
		return (size_t)intendedStrlen;

	pPath[0] = 0;
	return 0;
}

EASTDC_API size_t GetCurrentProcessDirectory(char32_t* pDirectory, int pathCapacity)
{
	char path8[kMaxDirectoryLength];    // We don't have access to EAIO here.
	GetCurrentProcessDirectory(path8, EAArrayCount(path8));

	const int intendedStrlen = Strlcpy(pDirectory, path8, (size_t)pathCapacity);

	if((intendedStrlen >= 0) && (intendedStrlen < pathCapacity)) // If successful...
		return (size_t)intendedStrlen;

	pDirectory[0] = 0;
	return 0;
}

EASTDC_API size_t GetEnvironmentVar(const char16_t* pName, char16_t* pValue, size_t valueCapacity)
{
	char name8[260];    
	char value8[260];    

	Strlcpy(name8, pName, 260);
	const size_t len = GetEnvironmentVar(name8, value8, 260);

	if(len < 260)
		return (size_t)Strlcpy(pValue, value8, valueCapacity, len);

	return len; // Note that the len here is for UTF8 chars, but the user is asking for 16 bit chars. So the returned len may be higher than the actual required len.
}

EASTDC_API bool SetEnvironmentVar(const char16_t* pName, const char16_t* pValue)
{
	char name8[260];
	Strlcpy(name8, pName, 260);

	char value8[260];
	Strlcpy(value8, pValue, 260);

	return SetEnvironmentVar(name8, value8);
}

EASTDC_API int Spawn(const char16_t* pPath, const char16_t* const* pArgumentArray, bool wait)
{
	EA_UNUSED(pPath);
	EA_UNUSED(pArgumentArray);
	EA_UNUSED(wait);

	return -1;
}

EASTDC_API int Spawn(const char* pPath, const char* const* pArgumentArray, bool wait)
{
	pid_t id = fork();

	if(id == 0) // child
	{
		execv(pPath, (char* const*)pArgumentArray);
		exit(errno);
	}

	if(wait)
	{
		int status;
		waitpid(id, &status, 0); // waitpid() is safer than wait(), and seems currently be available on all OSs that matter to us.

		if(WIFEXITED(status))
			return WEXITSTATUS(status); // exit value of child

		// the child was killed due to a signal. we could find out
		// which signal if we wanted, but we're not really doing unix signals.
		return -1;
	}
	return 0;
}

EASTDC_API int ExecuteShellCommand(const char16_t* pCommand)
{
	char command8[260];   
	Strlcpy(command8, pCommand, 260);

	return ExecuteShellCommand(command8);
}

EASTDC_API bool SearchEnvironmentPath(const char16_t* pFileName, char16_t* pPath, const char16_t* pEnvironmentVar)
{
	char path8    [260]; 
	char fileName8[260]; 

	Strlcpy(path8,     pPath,     260);
	Strlcpy(fileName8, pFileName, 260);

	bool success;

	if (pEnvironmentVar)
	{
		char environmentVariable8[260]; 
		Strlcpy(environmentVariable8, pEnvironmentVar, 260);

		success = EA::StdC::SearchEnvironmentPath(fileName8, path8, environmentVariable8);
	}
	else
		success = EA::StdC::SearchEnvironmentPath(fileName8, path8);

	Strlcpy(pPath, path8, 260);
	return success;
}

EASTDC_API bool OpenFile(const char16_t* pPath)
{
	char path8[260];
	Strlcpy(path8, pPath, 260);

	return OpenFile(path8);
}

EASTDC_API bool OpenFile(const char* pPath)
{
	EA_UNUSED(pPath);
	return false;
}

static uint64_t StrtoU64Common(const char16_t* pValue, char16_t** ppEnd, int nBase, bool bUnsigned)
{
	uint64_t        nValue(0);                 // Current value
	const char16_t* p = pValue;                // Current position
	char16_t        c;                         // Temp value
	char16_t        chSign('+');               // One of either '+' or '-'
	bool            bDigitWasRead(false);      // True if any digits were read.
	bool            bOverflowOccurred(false);  // True if integer overflow occurred.

	// Skip leading whitespace
	c = *p++;
	while(Isspace(c))
		c = *p++;

	// Check for sign.
	if((c == '-') || (c == '+')){
		chSign = c;
		c = *p++;
	}

	// Do checks on nBase.
	if((nBase < 0) || (nBase == 1) || (nBase > 36)){
		if(ppEnd)
			*ppEnd = (char16_t*)pValue;
		return 0;
	}
	else if(nBase == 0){
		// Auto detect one of base 8, 10, or 16. 
		if(c != '0')
			nBase = 10;
		else if(*p == 'x' || *p == 'X')
			nBase = 16;
		else
			nBase = 8;
	}
	if(nBase == 16){
		// If there is a leading '0x', then skip past it.
		if((c == '0') && ((*p == 'x') || (*p == 'X'))) {
			++p;
			c = *p++;
		}
	}

	// If nValue exceeds this, an integer overflow is reported.
	#if (EA_PLATFORM_WORD_SIZE >= 8)
		const uint64_t nMaxValue(UINT64_MAX / nBase);
		const uint64_t nModValue(UINT64_MAX % nBase);
	#else
		// 32 bit platforms are very slow at doing 64 bit div and mod operations.
		uint64_t nMaxValue;
		uint64_t nModValue;

		switch(nBase)
		{
			case 2:
				nMaxValue = UINT64_C(9223372036854775807);
				nModValue = 1;
				break;
			case 8:
				nMaxValue = UINT64_C(2305843009213693951);
				nModValue = 7;
				break;
			case 10:
				nMaxValue = UINT64_C(1844674407370955161);
				nModValue = 5;
				break;
			case 16:
				nMaxValue = UINT64_C(1152921504606846975);
				nModValue = 15;
				break;
			default:
				nMaxValue = (UINT64_MAX / nBase);
				nModValue = (UINT64_MAX % nBase);
				break;
		}
	#endif

	for(unsigned nCurrentDigit; ;){
		if(Isdigit(c))
			nCurrentDigit = (unsigned)(c - '0');
		else if(Isalpha(c))
			nCurrentDigit = (unsigned)(Toupper(c) - 'A' + 10);
		else
			break; // The digit is invalid.

		if(nCurrentDigit >= (unsigned)nBase)
			break; // The digit is invalid.

		bDigitWasRead = true;

		// Check for overflow.
		if((nValue < nMaxValue) || ((nValue == nMaxValue) && ((uint64_t)nCurrentDigit <= nModValue)))
			nValue = (nValue * nBase) + nCurrentDigit;
		else
			bOverflowOccurred = true; // Set the flag, but continue processing.

		c = *p++;
	}

	--p; // Go back to the last character

	if(!bDigitWasRead){
		if(ppEnd)
			p = pValue; // We'll assign 'ppEnd' below.
	}                                                                                  // INT64_MAX + 1 is the same thing as -INT64_MIN with most compilers.
	else if(bOverflowOccurred || (!bUnsigned && (((chSign == '-') && (nValue > ((uint64_t)INT64_MAX + 1))) || ((chSign == '+') && (nValue > (uint64_t)INT64_MAX))))){
		// Integer overflow occurred.
		if(bUnsigned)
			nValue = UINT64_MAX;
		else if(chSign == '-')
			nValue = (uint64_t)INT64_MAX + 1; // INT64_MAX + 1 is the same thing as -INT64_MIN with most compilers.
		else
			nValue = INT64_MAX;

		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoU64Common: Range underflow or overflow.");}
		errno = ERANGE; // The standard specifies that we set this value.
	}

	if(ppEnd)
		*ppEnd = (char16_t*)p;

	if(chSign == '-')
		nValue = -nValue;

	return nValue;
}

static uint64_t StrtoU64Common(const char32_t* pValue, char32_t** ppEnd, int nBase, bool bUnsigned)
{
	uint64_t        nValue(0);                 // Current value
	const char32_t* p = pValue;                // Current position
	char32_t        c;                         // Temp value
	char32_t        chSign('+');               // One of either '+' or '-'
	bool            bDigitWasRead(false);      // True if any digits were read.
	bool            bOverflowOccurred(false);  // True if integer overflow occurred.

	// Skip leading whitespace
	c = *p++;
	while(Isspace(c))
		c = *p++;

	// Check for sign.
	if((c == '-') || (c == '+')){
		chSign = c;
		c = *p++;
	}

	// Do checks on nBase.
	if((nBase < 0) || (nBase == 1) || (nBase > 36)){
		if(ppEnd)
			*ppEnd = (char32_t*)pValue;
		return 0;
	}
	else if(nBase == 0){
		// Auto detect one of base 8, 10, or 32. 
		if(c != '0')
			nBase = 10;
		else if(*p == 'x' || *p == 'X')
			nBase = 32;
		else
			nBase = 8;
	}
	if(nBase == 16){
		// If there is a leading '0x', then skip past it.
		if((c == '0') && ((*p == 'x') || (*p == 'X'))) {
			++p;
			c = *p++;
		}
	}

	// If nValue exceeds this, an integer overflow is reported.
	#if (EA_PLATFORM_WORD_SIZE >= 8)
		const uint64_t nMaxValue(UINT64_MAX / nBase);
		const uint64_t nModValue(UINT64_MAX % nBase);
	#else
		// 32 bit platforms are very slow at doing 64 bit div and mod operations.
		uint64_t nMaxValue;
		uint64_t nModValue;

		switch(nBase)
		{
			case 2:
				nMaxValue = UINT64_C(9223372036854775807);
				nModValue = 1;
				break;
			case 8:
				nMaxValue = UINT64_C(2305843009213693951);
				nModValue = 7;
				break;
			case 10:
				nMaxValue = UINT64_C(1844674407370955161);
				nModValue = 5;
				break;
			case 16:
				nMaxValue = UINT64_C(1152921504606846975);
				nModValue = 15;
				break;
			default:
				nMaxValue = (UINT64_MAX / nBase);
				nModValue = (UINT64_MAX % nBase);
				break;
		}
	#endif

	for(unsigned nCurrentDigit; ;){
		if(Isdigit(c))
			nCurrentDigit = (unsigned)(c - '0');
		else if(Isalpha(c))
			nCurrentDigit = (unsigned)(Toupper(c) - 'A' + 10);
		else
			break; // The digit is invalid.

		if(nCurrentDigit >= (unsigned)nBase)
			break; // The digit is invalid.

		bDigitWasRead = true;

		// Check for overflow.
		if((nValue < nMaxValue) || ((nValue == nMaxValue) && ((uint64_t)nCurrentDigit <= nModValue)))
			nValue = (nValue * nBase) + nCurrentDigit;
		else
			bOverflowOccurred = true; // Set the flag, but continue processing.

		c = *p++;
	}

	--p; // Go back to the last character

	if(!bDigitWasRead){
		if(ppEnd)
			p = pValue; // We'll assign 'ppEnd' below.
	}                                                                                  // INT64_MAX + 1 is the same thing as -INT64_MIN with most compilers.
	else if(bOverflowOccurred || (!bUnsigned && (((chSign == '-') && (nValue > ((uint64_t)INT64_MAX + 1))) || ((chSign == '+') && (nValue > (uint64_t)INT64_MAX))))){
		// Integer overflow occurred.
		if(bUnsigned)
			nValue = UINT64_MAX;
		else if(chSign == '-')
			nValue = (uint64_t)INT64_MAX + 1; // INT64_MAX + 1 is the same thing as -INT64_MIN with most compilers.
		else
			nValue = INT64_MAX;

		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoU64Common: Range underflow or overflow.");}
		errno = ERANGE; // The standard specifies that we set this value.
	}

	if(ppEnd)
		*ppEnd = (char32_t*)p;

	if(chSign == '-')
		nValue = -nValue;

	return nValue;
}

EASTDC_API int32_t StrtoI32(const char* pValue, char** ppEnd, int nBase)
{
	int64_t val = (int64_t) StrtoU64Common(pValue, ppEnd, nBase, false);

	if(val < INT32_MIN)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoI32: Range underflow. You may need to use StrtoI64 instead."); }
		errno = ERANGE;
		return (int32_t)INT32_MIN;
	}

	if(val > INT32_MAX)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoI32: Range overflow. You may need to use StrtoU32 or StrtoU64 instead."); }
		errno = ERANGE;
		return INT32_MAX;
	}
	
	return (int32_t) val;
}

EASTDC_API int32_t StrtoI32(const char16_t* pValue, char16_t** ppEnd, int nBase)
{
	int64_t val = (int64_t) StrtoU64Common(pValue, ppEnd, nBase, false);

	if(val < INT32_MIN)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoI32: Range underflow. You may need to use StrtoI64 instead."); }
		errno = ERANGE;
		return (int32_t)INT32_MIN;
	}

	if(val > INT32_MAX)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoI32: Range overflow. You may need to use StrtoU32 or StrtoU64 instead."); }
		errno = ERANGE;
		return INT32_MAX;
	}
	
	return (int32_t) val;
}

EASTDC_API int32_t StrtoI32(const char32_t* pValue, char32_t** ppEnd, int nBase)
{
	int64_t val = (int64_t) StrtoU64Common(pValue, ppEnd, nBase, false);

	if(val < INT32_MIN)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoI32: Range underflow. You may need to use StrtoI64 instead."); }
		errno = ERANGE;
		return (int32_t)INT32_MIN;
	}

	if(val > INT32_MAX)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoI32: Range overflow. You may need to use StrtoU32 or StrtoU64 instead."); }
		errno = ERANGE;
		return INT32_MAX;
	}
	
	return (int32_t) val;
}

EASTDC_API uint32_t StrtoU32(const char* pValue, char** ppEnd, int nBase)
{
	uint64_t val = StrtoU64Common(pValue, ppEnd, nBase, true);

	if(val > UINT32_MAX)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoU32: Range overflow. You may need to use StrtoU64 instead."); }
		errno = ERANGE;
		return UINT32_MAX;
	}

	return (uint32_t)val;
}

EASTDC_API uint32_t StrtoU32(const char16_t* pValue, char16_t** ppEnd, int nBase)
{
	uint64_t val = StrtoU64Common(pValue, ppEnd, nBase, true);

	if(val > UINT32_MAX)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoU32: Range overflow. You may need to use StrtoU64 instead."); }
		errno = ERANGE;
		return UINT32_MAX;
	}

	return (uint32_t)val;
}

EASTDC_API uint32_t StrtoU32(const char32_t* pValue, char32_t** ppEnd, int nBase)
{
	uint64_t val = StrtoU64Common(pValue, ppEnd, nBase, true);

	if(val > UINT32_MAX)
	{
		if(EA::StdC::GetAssertionsEnabled())
			{ EA_FAIL_MSG("StrtoU32: Range overflow. You may need to use StrtoU64 instead."); }
		errno = ERANGE;
		return UINT32_MAX;
	}

	return (uint32_t)val;
}

EASTDC_API int64_t StrtoI64(const char16_t* pString, char16_t** ppStringEnd, int nBase)
{
	return (int64_t)StrtoU64Common(pString, ppStringEnd, nBase, false);
}

EASTDC_API int64_t StrtoI64(const char32_t* pString, char32_t** ppStringEnd, int nBase)
{
	return (int64_t)StrtoU64Common(pString, ppStringEnd, nBase, false);
}

EASTDC_API uint64_t StrtoU64(const char16_t* pString, char16_t** ppStringEnd, int nBase)
{
	return StrtoU64Common(pString, ppStringEnd, nBase, true);
}

EASTDC_API uint64_t StrtoU64(const char32_t* pString, char32_t** ppStringEnd, int nBase)
{
	return StrtoU64Common(pString, ppStringEnd, nBase, true);
}

EASTDC_API size_t Strlcat(char* pDestination, const char* pSource, size_t nDestCapacity)
{
	const size_t d = nDestCapacity ? Strlen(pDestination) : 0;
	const size_t s = Strlen(pSource);
	const size_t t = s + d;

	EA_ASSERT_MSG((nDestCapacity == 0) || (d < nDestCapacity), "Destination string is longer than the specified capacity! "
		"Either an out of bounds write has occurred previous to this call or the specified capacity is incorrect.");

	if(t < nDestCapacity)
		memcpy(pDestination + d, pSource, (s + 1) * sizeof(*pSource));
	else
	{
		if(nDestCapacity)
		{
			memcpy(pDestination + d, pSource, ((nDestCapacity - d) - 1) * sizeof(*pSource));
			pDestination[nDestCapacity - 1] = 0;
		}
	}

	return t;
}

EASTDC_API size_t Strlcat(char16_t* pDestination, const char16_t* pSource, size_t nDestCapacity)
{
	const size_t d = nDestCapacity ? Strlen(pDestination) : 0;
	const size_t s = Strlen(pSource);
	const size_t t = s + d;

	EA_ASSERT_MSG((nDestCapacity == 0) || (d < nDestCapacity), "Destination string is longer than the specified capacity! "
		"Either an out of bounds write has occurred previous to this call or the specified capacity is incorrect.");

	if(t < nDestCapacity)
		memcpy(pDestination + d, pSource, (s + 1) * sizeof(*pSource));
	else
	{
		if(nDestCapacity)
		{
			memcpy(pDestination + d, pSource, ((nDestCapacity - d) - 1) * sizeof(*pSource));
			pDestination[nDestCapacity - 1] = 0;
		}
	}

	return t;
}

EASTDC_API size_t Strlcat(char32_t* pDestination, const char32_t* pSource, size_t nDestCapacity)
{
	const size_t d = nDestCapacity ? Strlen(pDestination) : 0;
	const size_t s = Strlen(pSource);
	const size_t t = s + d;

	EA_ASSERT_MSG((nDestCapacity == 0) || (d < nDestCapacity), "Destination string is longer than the specified capacity! "
		"Either an out of bounds write has occurred previous to this call or the specified capacity is incorrect.");

	if(t < nDestCapacity)
		memcpy(pDestination + d, pSource, (s + 1) * sizeof(*pSource));
	else
	{
		if(nDestCapacity)
		{
			memcpy(pDestination + d, pSource, ((nDestCapacity - d) - 1) * sizeof(*pSource));
			pDestination[nDestCapacity - 1] = 0;
		}
	}

	return t;
}

EASTDC_API int Strnicmp(const char16_t* pString1, const char16_t* pString2, size_t n)
{
	char16_t c1, c2;

	// Code below which uses (c1 - c2) assumes this.
	EA_COMPILETIME_ASSERT(sizeof(int) > sizeof(uint16_t));

	++n;
	while(--n)
	{
		if((c1 = Tolower(*pString1++)) != (c2 = Tolower(*pString2++)))
			return ((uint16_t)c1 - (uint16_t)c2);
		else if(c1 == 0)
			break;
	}
		
	return 0;
}

EASTDC_API char* Strtok(char* pString, const char* pDelimiters, char** pContext)
{
	// find point on string to resume
	char* s = pString;

	if(!s)
	{
		s = *pContext;
		if(!s)
			return NULL;
	}

	// Compute bit hash based on lower 5 bits of delimiter characters
	const char* d = pDelimiters;
	int32_t        hash = 0;
	uint32_t       delimiterCount = 0;

	while(const char c = *d++)
	{
		hash |= (int32_t)(0x80000000 >> (c & 31));
		++delimiterCount;
	}

	// Skip delimiters
	for(;;)
	{
		const char c = *s;

		// If we hit the end of the string, it ends solely with delimiters
		// and there are no more tokens to get.
		if(!c)
		{
			*pContext = NULL;
			return NULL;
		}

		// Fast rejection against hash set
		if((hash << (c & 31)) >= 0)
			break;

		// brute-force search against delimiter list
		for(uint32_t i=0; i<delimiterCount; ++i)
		{
			if (pDelimiters[i] == c)    // Is it a delimiter? ...
				goto still_delimiters;  // yes, continue the loop
		}

		// Not a token, so exit
		break;

	still_delimiters:
		++s;
	}

	// Mark beginning of token
	char* const pToken = s;

	// Search for end of token
	while(const char c = *s)
	{
		// Fast rejection against hash set
		if((hash << (c & 31)) < 0)
		{
			// Brute-force search against delimiter list
			for(uint32_t i=0; i<delimiterCount; ++i)
			{
				if(pDelimiters[i] == c)
				{
					// This token ends with a delimiter.
					*s = 0;                 // null-term substring
					*pContext = (s + 1);    // restart on next byte
					return pToken;          // return found token
				}
			}
		}

		++s;
	}

	// We found a token but it was at the end of the string, 
	// so we null out the context and return the last token.
	*pContext = NULL;           // no more tokens
	return pToken;              // return found token
}

EASTDC_API char16_t* Strtok(char16_t* pString, const char16_t* pDelimiters, char16_t** pContext)
{
	// Find point on string to resume
	char16_t* s = pString;

	if(!s)
	{
		s = *pContext;
		if(!s)
			return NULL;
	}

	// compute bit hash based on lower 5 bits of delimiter characters
	const char16_t* d = pDelimiters;
	int32_t         hash = 0;
	uint32_t        delimiterCount = 0;

	while(const char16_t c = *d++)
	{
		hash |= (int32_t)(0x80000000 >> (c & 31));
		++delimiterCount;
	}

	// Skip delimiters
	for(;;)
	{
		const char16_t c = *s;

		// If we hit the end of the string, it ends solely with delimiters
		// and there are no more tokens to get.
		if(!c)
		{
			*pContext = NULL;
			return NULL;
		}

		// Fast rejection against hash set
		if((hash << (c & 31)) >= 0)
			break;

		// Brute-force search against delimiter list
		for(uint32_t i=0; i<delimiterCount; ++i)
		{
			if(pDelimiters[i] == (char16_t)c)    // Is it a delimiter? ...
				goto still_delimiters;           // yes, continue the loop
		}

		// Not a token, so exit
		break;

	still_delimiters:
		++s;
	}

	// Mark beginning of token
	char16_t* const pToken = s;

	// Search for end of token
	while(const char16_t c = *s)
	{
		// Fast rejection against hash set
		if((hash << (c & 31)) < 0)
		{
			// Brute-force search against delimiter list
			for(uint32_t i=0; i<delimiterCount; ++i)
			{
				if(pDelimiters[i] == c)
				{
					// This token ends with a delimiter.
					*s = 0;                 // null-term substring
					*pContext = (s + 1);    // restart on next byte
					return pToken;          // return found token
				}
			}
		}

		++s;
	}

	// We found a token but it was at the end of the string, 
	// so we null out the context and return the last token.
	*pContext = NULL;           // no more tokens
	return pToken;              // return found token
}

EASTDC_API char32_t* Strtok(char32_t* pString, const char32_t* pDelimiters, char32_t** pContext)
{
	// Find point on string to resume
	char32_t* s = pString;

	if(!s)
	{
		s = *pContext;
		if(!s)
			return NULL;
	}

	// compute bit hash based on lower 5 bits of delimiter characters
	const char32_t* d = pDelimiters;
	int32_t         hash = 0;
	uint32_t        delimiterCount = 0;

	while(const uint32_t c = (uint32_t)*d++)
	{
		hash |= (int32_t)(0x80000000 >> (c & 31));
		++delimiterCount;
	}

	// Skip delimiters
	for(;;)
	{
		const char32_t c = *s;

		// If we hit the end of the string, it ends solely with delimiters
		// and there are no more tokens to get.
		if(!c)
		{
			*pContext = NULL;
			return NULL;
		}

		// Fast rejection against hash set
		if((hash << (c & 31)) >= 0)
			break;

		// Brute-force search against delimiter list
		for(uint32_t i=0; i<delimiterCount; ++i)
		{
			if(pDelimiters[i] == c)    // Is it a delimiter? ...
				goto still_delimiters;  // yes, continue the loop
		}

		// Not a token, so exit
		break;

	still_delimiters:
		++s;
	}

	// Mark beginning of token
	char32_t* const pToken = s;

	// Search for end of token
	while(const uint32_t c = (uint32_t)*s)
	{
		// Fast rejection against hash set
		if((hash << (c & 31)) < 0)
		{
			// Brute-force search against delimiter list
			for(uint32_t i=0; i<delimiterCount; ++i)
			{
				if(pDelimiters[i] == (char32_t)c)
				{
					// This token ends with a delimiter.
					*s = 0;                 // null-term substring
					*pContext = (s + 1);    // restart on next byte
					return pToken;          // return found token
				}
			}
		}

		++s;
	}

	// We found a token but it was at the end of the string, 
	// so we null out the context and return the last token.
	*pContext = NULL;           // no more tokens
	return pToken;              // return found token
}

} // namespace StdC
} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EACType.h>
#include <EAStdC/EAMathHelp.h>
#include <EAStdC/EAStdC.h>
#include EA_ASSERT_HEADER
#include <EAStdC/EAAlignment.h>
#include <EAStdC/EABitTricks.h>
#include EA_ASSERT_HEADER
EA_DISABLE_ALL_VC_WARNINGS()
#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
EA_RESTORE_ALL_VC_WARNINGS()

EA_DISABLE_VC_WARNING(4996 4127 6385 4146) // 'ecvt' was declared deprecated
									       // conditional expression is constant.
									       // Invalid data: accessing 'comp1', the readable size is '20' bytes, but '4194248' bytes might be read: Lines: 504, 505, 507, 508, 510, 512, 514
										   //  warning C4146: unary minus operator applied to unsigned type, result still unsigned
#if defined(EA_COMPILER_GNUC) && (EA_COMPILER_VERSION >= 4007)
#endif
#if EASTDC_STATIC_ANALYSIS_ENABLED
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRLEN
		#if EA_COMPILER_HAS_BUILTIN(__builtin_strlen)
		#else
				#if defined(__GNUC__) && (__GNUC__ >= 3) && !defined(__EDG_VERSION__)
				#endif
		#endif
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRLEN
			#if defined(__GNUC__) && (__GNUC__ >= 3) && !defined(__EDG_VERSION__)
			#endif
#else
#endif
#if EASTDC_STATIC_ANALYSIS_ENABLED
#else                                        // end past the trailing 0 char. Valgrind reports this as an error, but it's not actually an error in practice.
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP
#else
#endif
#if EASTDC_NATIVE_FCVT    
		#ifdef __GNUC__
		#else
		#endif
		#if EASTDC_NATIVE_FCVT_SHORT
		#endif
		#ifdef __GNUC__
		#else
		#endif
		#if EASTDC_NATIVE_FCVT_SHORT
		#endif
#else
	#if !defined(isnan)
	#endif
		#if defined(EA_SYSTEM_LITTLE_ENDIAN)
		#else
		#endif
		#if defined(EA_SYSTEM_LITTLE_ENDIAN)
		#else
		#endif
#endif // Compiler support
		#if defined(__GNUC__)   // -INT32_MIN => INT32_MIN, but with GCC on Android it's acting differently.
		#endif
		#if defined(__GNUC__)   // -INT32_MIN => INT32_MIN, but with GCC on Android it's acting differently.
		#endif
		#if defined(__GNUC__)   // -INT32_MIN => INT32_MIN, but with GCC on Android it's acting differently.
		#endif
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__   // nPrecision refers to the number of digits after the decimal point.
		#else
		#endif
	#else
	#endif
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
	  #endif
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__
		#else
		#endif
	#else
	#endif
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
	  #endif
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__
		#else
		#endif
	#else
	#endif
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
	  #endif

#undef EASTDC_MIN
#undef EASTDC_MAX

#if defined(EA_COMPILER_GNUC) && (EA_COMPILER_VERSION >= 4007)
#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#else
	#endif
	#if EASPRINTF_SNPRINTF_C99_RETURN
	#else
	#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#else
	#endif
	#if EASPRINTF_SNPRINTF_C99_RETURN
	#else
	#endif
	#if EASPRINTF_SNPRINTF_C99_RETURN
	#else
	#endif
#if EASTDC_VSNPRINTF8_ENABLED
	#if defined(EA_WCHAR_UNIQUE) && EA_WCHAR_UNIQUE
	#endif
#endif

EA_RESTORE_VC_WARNING()

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/internal/SprintfCore.h>
#include <EAStdC/EAMathHelp.h>
#include <EAStdC/EAString.h>
#include EA_ASSERT_HEADER
#include <string.h>
#include <float.h>
#include <math.h>
	#include <android/log.h>

//include for OutputDebugStringA
#if defined(EASTDC_OUTPUTDEBUGSTRING_ENABLED) && EASTDC_OUTPUTDEBUGSTRING_ENABLED
		EA_DISABLE_ALL_VC_WARNINGS();
		#ifndef WIN32_LEAN_AND_MEAN
			#define WIN32_LEAN_AND_MEAN
		#endif
		#include <windows.h>
		EA_RESTORE_ALL_VC_WARNINGS();
#endif

// To do: switch this to instead use <EABase/eastdarg.h>'s va_list_reference at about Summer of 2015:
#if (defined(__GNUC__) && (defined(__x86__) || defined(__x86_64__)))
	#define VA_LIST_REFERENCE(arguments) ((va_list*) arguments)
#else
	#define VA_LIST_REFERENCE(arguments) ((va_list*)&arguments)
#endif

namespace EA
{
namespace StdC
{
namespace SprintfLocal
{

///////////////////////////////////////////////////////////////////////////////
// Helper template to avoid including EASTL
//
template<typename T, typename U>
struct IsSameType
{
	enum { value = 0 };
};

template<typename T>
struct IsSameType<T, T>
{
	enum { value = 1 };
};

	
///////////////////////////////////////////////////////////////////////////////
// StringNull 
// 
// Based on the character type, return the appropriate (null) string.
//
template <typename CharT>
const CharT* StringNull();

///////////////////////////////////////////////////////////////////////////////
// StringFormatHelper
//
// This is a structure template since we want to do partial specialization and it could be the case that some 
// compilers don't support it.  There are two forms of the implementation.  The first is when the
// in and out types are the same.  In that case we can use the input buffer as the output buffer and do
// no conversions.  When they are different, we are required to convert from one encoding to another.
// 
template <bool IsSameType, typename InCharT, typename OutCharT>
struct StringFormatHelper
{};

template <typename InCharT, typename OutCharT>
struct StringFormatHelper<true, InCharT, OutCharT>
{
	int operator()(int(*pWriteFunction)(const OutCharT* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext, WriteFunctionState wfs),
		void* EA_RESTRICT pWriteFunctionContext, const SprintfLocal::FormatData& fd, OutCharT* pScratchBuffer, const InCharT* pInBufferData)
	{
		int nWriteCount = StringFormatLength(fd, pInBufferData);
		return WriteBuffer(pWriteFunction, pWriteFunctionContext, fd, pInBufferData, nWriteCount);
	}
};

				#if EASPRINTF_MS_STYLE_S_FORMAT
				#else
				#endif

///////////////////////////////////////////////////////////////////////////////
// VprintfCore
//

							#ifdef EA_SYSTEM_BIG_ENDIAN
							#else
							#endif

} // namespace SprintfLocal
} // namespace StdC
} // namespace EA

// For bulk build friendliness, undef all local #defines.
#undef IsNeg
#undef EASPRINTF_MIN
#undef EASPRINTF_MAX

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/EAScanf.h>
#include <EAStdC/internal/ScanfCore.h>

namespace EA
{
namespace StdC
{

// Support for the deprecated WriteFunction8Old / WriteFunction16Old (no WriteFunctionState).
struct OldWriteFunctionContext8
{
	WriteFunction8Old mpWriteFunction;
	void*             mpContext;
};

struct OldWriteFunctionContext16
{
	WriteFunction16Old mpWriteFunction;
	void*              mpContext;
};

static int OldWriteFunctionAdapter8(const char* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext, WriteFunctionState)
{
	OldWriteFunctionContext8* pOWFC = (OldWriteFunctionContext8*)pContext;
	return pOWFC->mpWriteFunction(pData, nCount, pOWFC->mpContext);
}

static int OldWriteFunctionAdapter16(const char16_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext, WriteFunctionState)
{
	OldWriteFunctionContext16* pOWFC = (OldWriteFunctionContext16*)pContext;
	return pOWFC->mpWriteFunction(pData, nCount, pOWFC->mpContext);
}

///////////////////////////////////////////////////////////////////////////////
// char functions
///////////////////////////////////////////////////////////////////////////////

EASTDC_API int Vcprintf(WriteFunction8 pWriteFunction8, void* EA_RESTRICT pContext, const char* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(pWriteFunction8, pContext, pFormat, arguments);
}

EASTDC_API int Vfprintf(FILE* EA_RESTRICT pFile, const char* EA_RESTRICT pFormat, va_list arguments)
{
	if((pFile == stdout) || (pFile == stderr))
		return SprintfLocal::VprintfCore(SprintfLocal::PlatformLogWriter, NULL, pFormat, arguments);

	return SprintfLocal::VprintfCore(SprintfLocal::FILEWriter8, pFile, pFormat, arguments);
}

EASTDC_API int Vprintf(const char* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(SprintfLocal::PlatformLogWriter, NULL, pFormat, arguments);
}

EASTDC_API int Vsprintf(char* EA_RESTRICT pDestination, const char* EA_RESTRICT pFormat, va_list arguments)
{
	return Vsnprintf(pDestination, (size_t)-1, pFormat, arguments);
}

EASTDC_API int Vsnprintf(char* EA_RESTRICT pDestination, size_t n, const char* EA_RESTRICT pFormat, va_list arguments)
{
	SprintfLocal::SnprintfContext8 sc(pDestination, 0, pDestination ? n : 0);

	const int nRequiredLength = SprintfLocal::VprintfCore(SprintfLocal::StringWriter8, &sc, pFormat, arguments);

	#if EASPRINTF_SNPRINTF_C99_RETURN
		if(pDestination && (nRequiredLength >= 0))
		{
			if((size_t)nRequiredLength < n) // If there was enough space...
				pDestination[nRequiredLength] = 0;
			else if(n > 0)
				pDestination[n - 1] = 0;
		} // Else an encoding error has occurred and we can do nothing.

		return nRequiredLength;
	#else
		if((size_t)nRequiredLength < n)
		{
			if(pDestination)
				pDestination[nRequiredLength] = 0;
			return nRequiredLength;
		}
		else if((n > 0) && pDestination)
			pDestination[n - 1] = 0;
		else if(n == 0)
			return nRequiredLength;
		return -1;
	#endif
}

EASTDC_API int Vscprintf(const char* EA_RESTRICT pFormat, va_list arguments)
{
	// vscprintf returns the number of chars that are needed for a printf operation.
	return Vsnprintf(NULL, 0, pFormat, arguments);
}

EASTDC_API int Cprintf(WriteFunction8 pWriteFunction, void* EA_RESTRICT pContext, const char* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(pWriteFunction, pContext, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Fprintf(FILE* EA_RESTRICT pFile, const char* EA_RESTRICT pFormat, ...)
{
	int result;

	va_list arguments;
	va_start(arguments, pFormat);

	if((pFile == stdout) || (pFile == stderr))
		result = SprintfLocal::VprintfCore(SprintfLocal::PlatformLogWriter, NULL, pFormat, arguments);
	else
		result = SprintfLocal::VprintfCore(SprintfLocal::FILEWriter8, pFile, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Printf(const char* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(SprintfLocal::PlatformLogWriter, NULL, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Sprintf(char* EA_RESTRICT pDestination, const char* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vsnprintf(pDestination, (size_t)SprintfLocal::kNoPrecision, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Snprintf(char* EA_RESTRICT pDestination, size_t n, const char* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vsnprintf(pDestination, n, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Vcprintf(WriteFunction8Old pWriteFunction8, void* EA_RESTRICT pContext, const char* EA_RESTRICT pFormat, va_list arguments)
{
	OldWriteFunctionContext8 owfc = { pWriteFunction8, pContext };

	return SprintfLocal::VprintfCore(OldWriteFunctionAdapter8, &owfc, pFormat, arguments);
}

EASTDC_API int Cprintf(WriteFunction8Old pWriteFunction, void* EA_RESTRICT pContext, const char* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vcprintf(pWriteFunction, pContext, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Vcprintf(WriteFunction16Old pWriteFunction16, void* EA_RESTRICT pContext, const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	OldWriteFunctionContext16 owfc = { pWriteFunction16, pContext };

	return SprintfLocal::VprintfCore(OldWriteFunctionAdapter16, &owfc, pFormat, arguments);
}

EASTDC_API int Cprintf(WriteFunction16Old pWriteFunction, void* EA_RESTRICT pContext, const char16_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vcprintf(pWriteFunction, pContext, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Vcprintf(WriteFunction16 pWriteFunction16, void* EA_RESTRICT pContext, const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(pWriteFunction16, pContext, pFormat, arguments);
}

EASTDC_API int Vfprintf(FILE* EA_RESTRICT pFile, const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(SprintfLocal::FILEWriter16, pFile, pFormat, arguments);
}

EASTDC_API int Vprintf(const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(SprintfLocal::FILEWriter16, stdout, pFormat, arguments);
}

EASTDC_API int Vsprintf(char16_t* EA_RESTRICT pDestination, const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	return Vsnprintf(pDestination, (size_t)-1, pFormat, arguments);
}

EASTDC_API int Vsnprintf(char16_t* EA_RESTRICT pDestination, size_t n, const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	SprintfLocal::SnprintfContext16 sc(pDestination, 0, pDestination ? n : 0);

	const int nRequiredLength = SprintfLocal::VprintfCore(SprintfLocal::StringWriter16, &sc, pFormat, arguments);

	#if EASPRINTF_SNPRINTF_C99_RETURN
		if(pDestination && (nRequiredLength >= 0))
		{
			if((size_t)nRequiredLength < n) // If there was enough space...
				pDestination[nRequiredLength] = 0;
			else if(n > 0)
				pDestination[n - 1] = 0;
		} // Else an encoding error has occurred and we can do nothing.

		return nRequiredLength;
	#else
		if((size_t)nRequiredLength < n)
		{
			if(pDestination)
				pDestination[nRequiredLength] = 0;
			return nRequiredLength;
		}
		else if((n > 0) && pDestination)
			pDestination[n - 1] = 0;
		else if(n == 0)
			return nRequiredLength;
		return -1;
	#endif
}

EASTDC_API int Vscprintf(const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
	// vscprintf returns the number of chars that are needed for a printf operation.
	return Vsnprintf(NULL, 0, pFormat, arguments);
}

EASTDC_API int Cprintf(WriteFunction16 pWriteFunction, void* EA_RESTRICT pContext, const char16_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(pWriteFunction, pContext, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Fprintf(FILE* EA_RESTRICT pFile, const char16_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(SprintfLocal::FILEWriter16, pFile, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Printf(const char16_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(SprintfLocal::FILEWriter16, stdout, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Sprintf(char16_t* EA_RESTRICT pDestination, const char16_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vsnprintf(pDestination, (size_t)SprintfLocal::kNoPrecision, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Snprintf(char16_t* EA_RESTRICT pDestination, size_t n, const char16_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vsnprintf(pDestination, n, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Vcprintf(WriteFunction32 pWriteFunction32, void* EA_RESTRICT pContext, const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(pWriteFunction32, pContext, pFormat, arguments);
}

EASTDC_API int Vfprintf(FILE* EA_RESTRICT pFile, const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(SprintfLocal::FILEWriter32, pFile, pFormat, arguments);
}

EASTDC_API int Vprintf(const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
	return SprintfLocal::VprintfCore(SprintfLocal::FILEWriter32, stdout, pFormat, arguments);
}

EASTDC_API int Vsprintf(char32_t* EA_RESTRICT pDestination, const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
	return Vsnprintf(pDestination, (size_t)-1, pFormat, arguments);
}

EASTDC_API int Vsnprintf(char32_t* EA_RESTRICT pDestination, size_t n, const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
	SprintfLocal::SnprintfContext32 sc(pDestination, 0, pDestination ? n : 0);

	const int nRequiredLength = SprintfLocal::VprintfCore(SprintfLocal::StringWriter32, &sc, pFormat, arguments);

	#if EASPRINTF_SNPRINTF_C99_RETURN
		if(pDestination && (nRequiredLength >= 0))
		{
			if((size_t)nRequiredLength < n) // If there was enough space...
				pDestination[nRequiredLength] = 0;
			else if(n > 0)
				pDestination[n - 1] = 0;
		} // Else an encoding error has occurred and we can do nothing.

		return nRequiredLength;
	#else
		if((size_t)nRequiredLength < n)
		{
			if(pDestination)
				pDestination[nRequiredLength] = 0;
			return nRequiredLength;
		}
		else if((n > 0) && pDestination)
			pDestination[n - 1] = 0;
		else if(n == 0)
			return nRequiredLength;
		return -1;
	#endif
}

EASTDC_API int Vscprintf(const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
	// vscprintf returns the number of chars that are needed for a printf operation.
	return Vsnprintf(NULL, 0, pFormat, arguments);
}

EASTDC_API int Cprintf(WriteFunction32 pWriteFunction, void* EA_RESTRICT pContext, const char32_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(pWriteFunction, pContext, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Fprintf(FILE* EA_RESTRICT pFile, const char32_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(SprintfLocal::FILEWriter32, pFile, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Printf(const char32_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = SprintfLocal::VprintfCore(SprintfLocal::FILEWriter32, stdout, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Sprintf(char32_t* EA_RESTRICT pDestination, const char32_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vsnprintf(pDestination, (size_t)SprintfLocal::kNoPrecision, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Snprintf(char32_t* EA_RESTRICT pDestination, size_t n, const char32_t* EA_RESTRICT pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	int result = Vsnprintf(pDestination, n, pFormat, arguments);

	va_end(arguments);

	return result;
}

EASTDC_API int Cscanf(ReadFunction8 pReadFunction8, void* pContext, const char* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(pReadFunction8, pContext, pFormat, arguments); 
}

EASTDC_API int Fscanf(FILE* pFile, const char* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader8, pFile, pFormat, arguments); 
}

EASTDC_API int Scanf(const char* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader8, stdin, pFormat, arguments); 
}

EASTDC_API int Sscanf(const char* pDestination, const char* pFormat, ...)
{
	ScanfLocal::SscanfContext8 sc(pDestination);

	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::StringReader8, &sc, pFormat, arguments); 
}

EASTDC_API int Vcscanf(ReadFunction8 pReadFunction8, void* pContext, const char* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(pReadFunction8, pContext, pFormat, arguments); 
}

EASTDC_API int Vfscanf(FILE* pFile, const char* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader8, pFile, pFormat, arguments); 
}

EASTDC_API int Vscanf(const char* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader8, stdin, pFormat, arguments); 
}

EASTDC_API int Vsscanf(const char* pDestination, const char* pFormat, va_list arguments)
{
	ScanfLocal::SscanfContext8 sc(pDestination);

	return ScanfLocal::VscanfCore(ScanfLocal::StringReader8, &sc, pFormat, arguments); 
}

///////////////////////////////////////////////////////////////////////////////
// char16_t functions
///////////////////////////////////////////////////////////////////////////////

EASTDC_API int Cscanf(ReadFunction16 pReadFunction16, void* pContext, const char16_t* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(pReadFunction16, pContext, pFormat, arguments);
}

EASTDC_API int Fscanf(FILE* pFile, const char16_t* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader16, pFile, pFormat, arguments); 
}

EASTDC_API int Scanf(const char16_t* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader16, stdin, pFormat, arguments); 
}

EASTDC_API int Sscanf(const char16_t* pDestination, const char16_t* pFormat, ...)
{
	ScanfLocal::SscanfContext16 sc(pDestination);

	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::StringReader16, &sc, pFormat, arguments); 
}

EASTDC_API int Vcscanf(ReadFunction16 pReadFunction16, void* pContext, const char16_t* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(pReadFunction16, pContext, pFormat, arguments); 
}

EASTDC_API int Vfscanf(FILE* pFile, const char16_t* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader16, pFile, pFormat, arguments); 
}

EASTDC_API int Vscanf(const char16_t* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader16, stdin, pFormat, arguments); 
}

EASTDC_API int Vsscanf(const char16_t* pDestination, const char16_t* pFormat, va_list arguments)
{
	ScanfLocal::SscanfContext16 sc(pDestination);

	return ScanfLocal::VscanfCore(ScanfLocal::StringReader16, &sc, pFormat, arguments); 
}

///////////////////////////////////////////////////////////////////////////////
// char32_t functions
///////////////////////////////////////////////////////////////////////////////

EASTDC_API int Cscanf(ReadFunction32 pReadFunction32, void* pContext, const char32_t* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(pReadFunction32, pContext, pFormat, arguments);
}

EASTDC_API int Fscanf(FILE* pFile, const char32_t* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader32, pFile, pFormat, arguments); 
}

EASTDC_API int Scanf(const char32_t* pFormat, ...)
{
	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader32, stdin, pFormat, arguments); 
}

EASTDC_API int Sscanf(const char32_t* pDestination, const char32_t* pFormat, ...)
{
	ScanfLocal::SscanfContext32 sc(pDestination);

	va_list arguments;
	va_start(arguments, pFormat);

	return ScanfLocal::VscanfCore(ScanfLocal::StringReader32, &sc, pFormat, arguments); 
}

EASTDC_API int Vcscanf(ReadFunction32 pReadFunction32, void* pContext, const char32_t* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(pReadFunction32, pContext, pFormat, arguments); 
}

EASTDC_API int Vfscanf(FILE* pFile, const char32_t* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader32, pFile, pFormat, arguments); 
}

EASTDC_API int Vscanf(const char32_t* pFormat, va_list arguments)
{
	return ScanfLocal::VscanfCore(ScanfLocal::FILEReader32, stdin, pFormat, arguments); 
}

EASTDC_API int Vsscanf(const char32_t* pDestination, const char32_t* pFormat, va_list arguments)
{
	ScanfLocal::SscanfContext32 sc(pDestination);

	return ScanfLocal::VscanfCore(ScanfLocal::StringReader32, &sc, pFormat, arguments); 
}

#if defined(EA_WCHAR_UNIQUE) && EA_WCHAR_UNIQUE
	EASTDC_API int Vcprintf(WriteFunctionW pWriteFunctionW, void* EA_RESTRICT pContext, const wchar_t* EA_RESTRICT pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vcprintf(reinterpret_cast<WriteFunction16>(pWriteFunctionW), pContext, reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vcprintf(reinterpret_cast<WriteFunction32>(pWriteFunctionW), pContext, reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vfprintf(FILE* EA_RESTRICT pFile, const wchar_t* EA_RESTRICT pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vfprintf(pFile, reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vfprintf(pFile, reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vprintf(const wchar_t* EA_RESTRICT pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vprintf(reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vprintf(reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vsprintf(wchar_t* EA_RESTRICT pDestination, const wchar_t* EA_RESTRICT pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vsprintf(reinterpret_cast<char16_t *>(pDestination), reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vsprintf(reinterpret_cast<char32_t *>(pDestination), reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vsnprintf(wchar_t* EA_RESTRICT pDestination, size_t n, const wchar_t* EA_RESTRICT pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vsnprintf(reinterpret_cast<char16_t *>(pDestination), n, reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vsnprintf(reinterpret_cast<char32_t *>(pDestination), n, reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vscprintf(const wchar_t* EA_RESTRICT pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vscprintf(reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vscprintf(reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Cprintf(WriteFunctionW pWriteFunction, void* EA_RESTRICT pContext, const wchar_t* EA_RESTRICT pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vcprintf(pWriteFunction, pContext, pFormat, arguments);

		va_end(arguments);

		return result;
	}

	EASTDC_API int Fprintf(FILE* EA_RESTRICT pFile, const wchar_t* EA_RESTRICT pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vfprintf(pFile, pFormat, arguments);

		va_end(arguments);

		return result;
	}

	EASTDC_API int Printf(const wchar_t* EA_RESTRICT pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vprintf(pFormat, arguments);

		va_end(arguments);

		return result;
	}

	EASTDC_API int Sprintf(wchar_t* EA_RESTRICT pDestination, const wchar_t* EA_RESTRICT pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vsprintf(pDestination, pFormat, arguments);

		va_end(arguments);

		return result;
	}

	EASTDC_API int Snprintf(wchar_t* EA_RESTRICT pDestination, size_t n, const wchar_t* EA_RESTRICT pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vsnprintf(pDestination, n, pFormat, arguments);

		va_end(arguments);

		return result;
	}
#endif

#if defined(EA_WCHAR_UNIQUE) && EA_WCHAR_UNIQUE
	EASTDC_API int Cscanf(ReadFunctionW pReadFunctionW, void* pContext, const wchar_t* pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vcscanf(pReadFunctionW, pContext, pFormat, arguments);

		va_end(arguments);
		return result;
	}

	EASTDC_API int Fscanf(FILE* pFile, const wchar_t* pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vfscanf(pFile, pFormat, arguments);

		va_end(arguments);
		return result;
	}

	EASTDC_API int Scanf(const wchar_t* pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vscanf(pFormat, arguments);

		va_end(arguments);
		return result;
	}

	EASTDC_API int Sscanf(const wchar_t* pTextBuffer, const wchar_t* pFormat, ...)
	{
		va_list arguments;
		va_start(arguments, pFormat);

		int result = Vsscanf(pTextBuffer, pFormat, arguments);

		va_end(arguments);
		return result;
	}

	EASTDC_API int Vcscanf(ReadFunctionW pReadFunctionW, void* pContext, const wchar_t* pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vcscanf(reinterpret_cast<ReadFunction16>(pReadFunctionW), pContext, reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vcscanf(reinterpret_cast<ReadFunction32>(pReadFunctionW), pContext, reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vfscanf(FILE* pFile, const wchar_t* pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vfscanf(pFile, reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vfscanf(pFile, reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vscanf(const wchar_t* pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vscanf(reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vscanf(reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

	EASTDC_API int Vsscanf(const wchar_t* pTextBuffer, const wchar_t* pFormat, va_list arguments)
	{
		#if (EA_WCHAR_SIZE == 2)
			return Vsscanf(reinterpret_cast<const char16_t *>(pTextBuffer), reinterpret_cast<const char16_t *>(pFormat), arguments);
		#else
			return Vsscanf(reinterpret_cast<const char32_t *>(pTextBuffer), reinterpret_cast<const char32_t *>(pFormat), arguments);
		#endif
	}

#endif

} // namespace StdC
} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/EAScanf.h>
#include <EAStdC/internal/ScanfCore.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EACType.h>
#include <EAStdC/EAMathHelp.h>
#include EA_ASSERT_HEADER
EA_DISABLE_ALL_VC_WARNINGS()
#include <math.h>
#include <float.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
EA_RESTORE_ALL_VC_WARNINGS()
EA_DISABLE_VC_WARNING(4127 4146) // C4127: conditional expression is constant.
								 // C4146: unary minus operator applied to unsigned type, result still unsigned

// EA_ENABLE_PRECISE_FP / EA_RESTORE_PRECISE_FP
//
// Allows you to force the usage of precise floating point support by the compiler, whereas the 
// compiler may have been set to default to another form which is faster but doesn't strictly
// follow conventions. For example, see:
//     http://connect.microsoft.com/VisualStudio/feedback/details/754839/signed-double-0-0-vs-0-0-msvs2012-visual-c-bug-in-x64-mode-when-compiled-with-fp-fast-o2
// Reference:
//     http://msdn.microsoft.com/en-us/library/45ec64h6.aspx
//
// Example usage:
//      EA_ENABLE_PRECISE_FP()
//      void SomeFunction(){ ... }
//      EA_RESTORE_PRECISE_FP()
//
#if !defined(EA_ENABLE_PRECISE_FP)
		#define EA_ENABLE_PRECISE_FP()
#endif
#if !defined(EA_RESTORE_PRECISE_FP)
		#define EA_RESTORE_PRECISE_FP()
#endif

namespace EA
{
namespace StdC
{

extern uint8_t utf8lengthTable[256];

namespace ScanfLocal
{

int FILEReader8(ReadAction readAction, int value, void* pContext);
			#if (!defined(__GNUC__) || (__GNUC__ >= 4)) // Older versions of GCC don't support fwide().
			#endif

int FILEReader16(ReadAction readAction, int value, void* pContext);

int FILEReader32(ReadAction readAction, int value, void* pContext);

int StringReader8(ReadAction readAction, int /*value*/, void* pContext);

int StringReader16(ReadAction readAction, int /*value*/, void* pContext);

int StringReader32(ReadAction readAction, int /*value*/, void* pContext);

///////////////////////////////////////////////////////////////////////////////
// ToDouble
//
// We have a string of digits and an exponent. We need to convert them to 
// a double. 
//
// The proper conversion from string to double is not entirely trivial, 
// as documented in the papers:
//    What Every Computer Scientist Should Know About Floating Point Arithmetic
//    How to Read Floating Point Numbers Accurately
//    Correctly Rounded Binary-Decimal and Decimal-Binary Conversions
//
const double powerTable[18] = { 1e-6, 1e-5, 1e-4, 1e-3, 1e-2, 1e-1, 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11 };

double DoubleValue::ToDouble() const
{
	if(mExponent >= -6 && mExponent <= 11) // If we can handle the result quickly and accurately with a simple implementation...
	{
		// We could handle exponents bigger than this if we used a bigger table or (better) if we 
		// wrote code that allowed us to apply a multiplier to the existing table. On the other hand,
		// for our purposes it is uncommon to work with such huge numbers.
		double result = 0.0;

		for(int i = 0; i < mSigLen; ++i)
			result = (result * 10.0) + (float)(mSigStr[i] - '0');

		result *= powerTable[mExponent + 6];  // +6 because our smallest exponent above is 1e-6

		return result;
	}
	else
	{
		// Negative exponents mean the number has a fractional component. 
		// However, floating point hardware can't perfectly represent decimal
		// fractions. A result of this, as noted in the above papers, is that
		// a simple loop which multiplies by 10 won't yield an ideal floating 
		// point representation for all decimal values. In the absence of 
		// FPU hardware support for decimal to binary conversions, the only 
		// way to achieve the ideal solution is to use an iterative approximating
		// algorithm.
		//
		// Until we implement that algorithm we do a fallback to the system
		// provided strtod function, which in many cases will implement such 
		// an algorithm itself internally.

		char buffer[kMaxSignificandDigits + 12];
		int     i;

		for(i = 0; i < mSigLen; ++i)
			buffer[i] = mSigStr[i];

		if(mExponent)
		{
			int multiplier;
			int e = mExponent;

			buffer[i++] = 'e';

			if(e < 0)
			{
				buffer[i++] = '-';
				e = -e;
			}

			if(e >= 100)
				multiplier = 100;
			else if(e >= 10)
				multiplier = 10;
			else
				multiplier = 1;

			while(multiplier)
			{
				buffer[i++] = (char)('0' + (e / multiplier));
				e          %= multiplier;
				multiplier /= 10;
			}
		}

		buffer[i] = 0;

		return strtod(buffer, NULL);  // This is not a fast function. That's why we want to replace it.
	}
}

// Force precise floating support by the compiler. This is necessary under VC++ because otherwise
// it's possible that the /fp:fast compiler argument was used, which causes the -0.0 code below to
// be generated by the compiler in a non-conformant way. This generation is by design, but prevents
// us from having a conforming scanf implementation.
EA_ENABLE_PRECISE_FP()

									#if EASTDC_SCANF_WARNINGS_ENABLED
									#endif
									#if EASTDC_SCANF_WARNINGS_ENABLED
									#endif
					#if EASCANF_MS_STYLE_S_FORMAT
					#else
					#endif
					#if EASCANF_MS_STYLE_S_FORMAT
					#else
					#endif

typedef bool(*ReadFormatSpanFunction8)(FormatData& fd, int& c, ReadFunction8 pReadFunction, void* pContext, int stringTypeSize, char*& pArgumentCurrent, int& nReadCount);
typedef bool(*ReadFormatSpanFunction16)(FormatData& fd, int& c, ReadFunction16 pReadFunction, void* pContext, int stringTypeSize, char*& pArgumentCurrent, int& nReadCount);
typedef bool(*ReadFormatSpanFunction32)(FormatData& fd, int& c, ReadFunction32 pReadFunction, void* pContext, int stringTypeSize, char*& pArgumentCurrent, int& nReadCount);

// Undo the floating point precision statement we made above with EA_ENABLE_PRECISE_FP.
EA_RESTORE_PRECISE_FP()

} // namespace ScanfLocal
} // namespace StdC
} // namespace EA

EA_RESTORE_VC_WARNING()

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EACType.h>
#include <EAStdC/EAMathHelp.h>
#include <EAStdC/EAStdC.h>
#include EA_ASSERT_HEADER
// EAMemory.h
#include <EAStdC/EAAlignment.h>
#include <EAStdC/EABitTricks.h>
#include EA_ASSERT_HEADER
EA_DISABLE_ALL_VC_WARNINGS()
#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
EA_RESTORE_ALL_VC_WARNINGS()

EA_DISABLE_VC_WARNING(4996 4127 6385 4146) // 'ecvt' was declared deprecated
									       // conditional expression is constant.
									       // Invalid data: accessing 'comp1', the readable size is '20' bytes, but '4194248' bytes might be read: Lines: 504, 505, 507, 508, 510, 512, 514
										   //  warning C4146: unary minus operator applied to unsigned type, result still unsigned
#if defined(EA_COMPILER_GNUC) && (EA_COMPILER_VERSION >= 4007)
#endif
#if (EA_PLATFORM_WORD_SIZE == 8) // From EABase
#else
#endif
#if EASTDC_STATIC_ANALYSIS_ENABLED
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRLEN
		#if EA_COMPILER_HAS_BUILTIN(__builtin_strlen)
		#else
				#if defined(__GNUC__) && (__GNUC__ >= 3) && !defined(__EDG_VERSION__)
				#endif
		#endif
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRLEN
			#if defined(__GNUC__) && (__GNUC__ >= 3) && !defined(__EDG_VERSION__)
			#endif
#else
#endif
#if EASTDC_STATIC_ANALYSIS_ENABLED
#else                                        // end past the trailing 0 char. Valgrind reports this as an error, but it's not actually an error in practice.
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP
	#if defined(EA_PLATFORM_LINUX) || defined(EA_PLATFORM_OSX)
	#else
	#endif
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP
#else
#endif
#if EASTDC_ENABLE_OPTIMIZED_STRCMP && (defined(EA_PLATFORM_LINUX) || defined(EA_PLATFORM_OSX))
#else
#endif
#if EASTDC_NATIVE_FCVT    
		#ifdef __GNUC__
		#else
		#endif
		#if EASTDC_NATIVE_FCVT_SHORT
		#endif
		#ifdef __GNUC__
		#else
		#endif
		#if EASTDC_NATIVE_FCVT_SHORT
		#endif
#else
	#if defined(EA_COMPILER_MSVC)
	#endif
	#if !defined(isnan)
	#endif
		#if defined(EA_SYSTEM_LITTLE_ENDIAN)
		#else
		#endif
		#if defined(EA_SYSTEM_LITTLE_ENDIAN)
		#else
		#endif
	#if defined(EA_COMPILER_MSVC)
	#endif
#endif // Compiler support
		#if defined(__GNUC__)   // -INT32_MIN => INT32_MIN, but with GCC on Android it's acting differently.
		#endif
		#if defined(__GNUC__)   // -INT32_MIN => INT32_MIN, but with GCC on Android it's acting differently.
		#endif
		#if defined(__GNUC__)   // -INT32_MIN => INT32_MIN, but with GCC on Android it's acting differently.
		#endif
	#if (EA_PLATFORM_WORD_SIZE >= 8)
	#else
	#endif
	#if (EA_PLATFORM_WORD_SIZE >= 8)
	#else
	#endif
	#if (EA_PLATFORM_WORD_SIZE >= 8)
	#else
	#endif
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__   // nPrecision refers to the number of digits after the decimal point.
		#else
		#endif
	#else
	#endif
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
	  #endif
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__
		#else
		#endif
	#else
	#endif
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
	  #endif
	#if EASTDC_NATIVE_FCVT
		#ifdef __GNUC__
		#else
		#endif
	#else
	#endif
	  #if EASTDC_NATIVE_FCVT && defined(__GNUC__)
	  #endif

#undef EASTDC_MIN
#undef EASTDC_MAX

#if defined(EA_COMPILER_GNUC) && (EA_COMPILER_VERSION >= 4007)
#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#else
	#endif
	#if EASPRINTF_SNPRINTF_C99_RETURN
	#else
	#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#endif
	#if EASTDC_PRINTF_DEBUG_ENABLED
	#else
	#endif
	#if EASPRINTF_SNPRINTF_C99_RETURN
	#else
	#endif
	#if EASPRINTF_SNPRINTF_C99_RETURN
	#else
	#endif
#if EASTDC_VSNPRINTF8_ENABLED
	#if defined(EA_WCHAR_UNIQUE) && EA_WCHAR_UNIQUE
	#endif
#endif
#if defined(EA_WCHAR_UNIQUE) && EA_WCHAR_UNIQUE
		#if (EA_WCHAR_SIZE == 2)
		#else
		#endif
		#if (EA_WCHAR_SIZE == 2)
		#else
		#endif
		#if (EA_WCHAR_SIZE == 2)
		#else
		#endif
		#if (EA_WCHAR_SIZE == 2)
		#else
		#endif
		#if (EA_WCHAR_SIZE == 2)
		#else
		#endif
		#if (EA_WCHAR_SIZE == 2)
		#else
		#endif
#endif

EA_RESTORE_VC_WARNING()

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/EAHashString.h>
#include <EAStdC/EACType.h>

namespace EA
{
namespace StdC
{

///////////////////////////////////////////////////////////////////////////////
// DJB2
//
// This function is deprecated, as FNV1 has been shown to be superior.
///////////////////////////////////////////////////////////////////////////////

EASTDC_API uint32_t DJB2(const void* pData, size_t nLength, uint32_t nInitialValue)
{
	const uint8_t* pData8 = (const uint8_t*)pData;
	const uint8_t* const pData8End = pData8 + nLength;

	while(pData8 < pData8End)
		nInitialValue = ((nInitialValue << 5) + nInitialValue) + *pData8++;

	return nInitialValue;
}

EASTDC_API uint32_t DJB2_String8(const char* pData8, uint32_t nInitialValue, CharCase charCase)
{
	uint32_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint8_t)*pData8++) != 0)
				nInitialValue = ((nInitialValue << 5) + nInitialValue) + c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint8_t)*pData8++) != 0)
				nInitialValue = ((nInitialValue << 5) + nInitialValue) + Tolower((char)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint8_t)*pData8++) != 0)
				nInitialValue = ((nInitialValue << 5) + nInitialValue) + Toupper((char)c);
			break;
		}
	}

	return nInitialValue;
}

EASTDC_API uint32_t DJB2_String16(const char16_t* pData16, uint32_t nInitialValue, CharCase charCase)
{
	uint32_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = ((nInitialValue << 5) + nInitialValue) + c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = ((nInitialValue << 5) + nInitialValue) + Tolower((char16_t)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = ((nInitialValue << 5) + nInitialValue) + Toupper((char16_t)c);
			break;
		}
	}

	return nInitialValue;
}

///////////////////////////////////////////////////////////////////////////////
// FNV1
///////////////////////////////////////////////////////////////////////////////

EASTDC_API uint32_t FNV1(const void* pData, size_t nLength, uint32_t nInitialValue)
{
	const uint8_t* pData8 = (const uint8_t*)pData;
	const uint8_t* const pData8End = pData8 + nLength;

	while(pData8 < pData8End)
		nInitialValue = (nInitialValue * 16777619) ^ *pData8++;

	return nInitialValue;
}

EASTDC_API uint32_t FNV1_String8(const char* pData8, uint32_t nInitialValue, CharCase charCase)
{
	uint32_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint8_t)*pData8++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint8_t)*pData8++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ Tolower((char)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint8_t)*pData8++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ Toupper((char)c);
			break;
		}
	}

	return nInitialValue;
}

EASTDC_API uint32_t FNV1_String16(const char16_t* pData16, uint32_t nInitialValue, CharCase charCase)
{
	uint32_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ Tolower((char16_t)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ Toupper((char16_t)c);
			break;
		}
	}

	return nInitialValue;
}

EASTDC_API uint32_t FNV1_String32(const char32_t* pData32, uint32_t nInitialValue, CharCase charCase)
{
	uint32_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint32_t)*pData32++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint32_t)*pData32++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ Tolower((char32_t)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint32_t)*pData32++) != 0)
				nInitialValue = (nInitialValue * 16777619) ^ Toupper((char32_t)c);
			break;
		}
	}

	return nInitialValue;
}

EASTDC_API uint64_t FNV64(const void* pData, size_t nLength, uint64_t nInitialValue)
{
	const uint8_t* pData8 = (const uint8_t*)pData;
	const uint8_t* const pData8End = pData8 + nLength;

	while(pData8 < pData8End)
		nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ *pData8++;

	return nInitialValue;
}

EASTDC_API uint64_t FNV64_String16(const char16_t* pData16, uint64_t nInitialValue, CharCase charCase)
{
	uint64_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ Tolower((char16_t)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint16_t)*pData16++) != 0)
				nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ Toupper((char16_t)c);
			break;
		}
	}

	return nInitialValue;
}

EASTDC_API uint64_t FNV64_String32(const char32_t* pData32, uint64_t nInitialValue, CharCase charCase)
{
	uint64_t c;

	switch (charCase)
	{
		case kCharCaseAny:
		{
			while((c = (uint32_t)*pData32++) != 0)
				nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ c;
			break;
		}

		case kCharCaseLower:
		{
			while((c = (uint32_t)*pData32++) != 0)
				nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ Tolower((char32_t)c);
			break;
		}

		case kCharCaseUpper:
		{
			while((c = (uint32_t)*pData32++) != 0)
				nInitialValue = (nInitialValue * UINT64_C(1099511628211)) ^ Toupper((char32_t)c);
			break;
		}
	}

	return nInitialValue;
}

} // namespace StdC
} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/EAStdC.h>
#include EA_ASSERT_HEADER
#include <EAStdC/internal/SprintfCore.h>

namespace EA
{
	namespace StdC
	{
		EASTDC_API void Init()
		{
			SprintfLocal::EASprintfInit();
		}

		EASTDC_API void Shutdown()
		{
			SprintfLocal::EASprintfShutdown();
		}

		// Disabled by default, for compatibility with C99 behavior.
		bool gAssertionsEnabled = false;

		EASTDC_API void SetAssertionsEnabled(bool enabled)
		{
			gAssertionsEnabled = enabled;
		}

		EASTDC_API bool GetAssertionsEnabled()
		{
			return gAssertionsEnabled;
		}
	}
}

///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#include <EAStdC/internal/Config.h>
#include <EAStdC/EATextUtil.h>
#include <EAStdC/EAString.h>

/////////////////////////////////////////////////////////////////////////////
// EATEXTUTIL_MIN / EATEXTUTIL_MAX
//
#define EATEXTUTIL_MIN(a, b) ((a) < (b) ? (a) : (b))
#define EATEXTUTIL_MAX(a, b) ((a) > (b) ? (a) : (b))

namespace EA
{
namespace StdC
{

extern uint8_t utf8lengthTable[256];

///////////////////////////////////////////////////////////////////////////////
// UTF8Validate
//
// There are multiple definitions of what a valid UTF8 string is. UTF8 allows
// the ability to encode the same UTF16 character in multiple ways. This in
// one sense is a legal UTF8 array. However, for some security reasons it is
// sometimes considered that a UTF8 array is illegal (or at least 'unsafe')
// if it encodes some character with more bytes than needed. Actually the
// Unicode standard v3.0 says that these 'insecure' UTF8 sequences are
// formally illegal to generate but not illegal to interpret.
// See "http://www.unicode.org/unicode/uni2errata/UTF-8_Corrigendum.html"
//
// We take the high-security approach here, though it is slower. We could write
// a simpler function that does a non-security check with the simple table
// of info here:
//    0x00-0x7f are single standalone bytes.
//    0xc2-0xFD are first byte of a multi-byte sequence.
//    0xc2-0xdf are first byte of a pair.
//    0xe0-0xef are first byte of a triplet.
//    0x00-0xf7 are first byte of a quadruplet.
//    0xf8-0xfb are first byte of a 5-tuplet.
//    0xfc-0xfd are first byte of a 6-tuplet.
//    0xfe-0xff are invalid bytes anywhere in a UTF8 string.
//    0x80-0xbf are the second-sixth byte of a multi-byte sequence, though not all values are valid for all such bytes.
//
// See 'http://www.cl.cam.ac.uk/~mgk25/unicode.html' or search for "UTF8 FAQ"
// on the Internet for more details on UTF8 and Unicode.
//
EASTDC_API bool UTF8Validate(const char* pText, size_t nLength)
{
	const uint8_t*       pSource8    = (const uint8_t*)pText;
	const uint8_t* const pSource8End = pSource8 + nLength;

	while(pSource8 < pSource8End)
	{
		if(pSource8[0] < 0x80)
			++pSource8;
		else if(pSource8[0] < 0xC2)
			break; // The character is invalid. It is important that we check for this because various security issues potentially arise if we don't.
		else if(pSource8[0] < 0xE0) // If 2 input chars result in 1 output char...
		{
			if(pSource8End - pSource8 >= 2)
			{
				if(!((pSource8[1] ^ 0x80) < 0x40))
					break; //The character is invalid. It is important that we check for this because various security issues potentially arise if we don't.
				pSource8 += 2;
			}
			else
				break; //The input string is not long enough to finish reading the current character.
		}
		else if(pSource8[0] < 0xF0) // If 3 input chars result in 1 output char...
		{
			if((pSource8End - pSource8) >= 3)
			{
				if(!(((pSource8[1] ^ 0x80) < 0x40) &&
					 ((pSource8[2] ^ 0x80) < 0x40) &&
					  (pSource8[0] >= 0xE1 || pSource8[1] >= 0xA0)))
					break; //The character is invalid. It is important that we check for this because various security issues potentially arise if we don't.
				pSource8 += 3;
			}
			else
				break; //The input string is not long enough to finish reading the current character.
		}
		else if(pSource8[0] < 0xF8) // If 4 input chars result in 1 output char...
		{
			if((pSource8End - pSource8) >= 4)
			{
				if(!(((pSource8[1] ^ 0x80) < 0x40) &&
					 ((pSource8[2] ^ 0x80) < 0x40) &&
					 ((pSource8[3] ^ 0x80) < 0x40) &&
					  (pSource8[0] >= 0xF1 || pSource8[1] >= 0x90)))
					break; // The character is invalid. It is important that we check for this because various security issues potentially arise if we don't.
				pSource8 += 4;
			}
			else
				break; //The input string is not long enough to finish reading the current character.
		}
		else if(pSource8[0] < 0xFC) // If 5 input chars result in 1 output char...
		{
			if((pSource8End - pSource8) >= 5)
			{
				if(!(((pSource8[1] ^ 0x80) < 0x40) &&
					 ((pSource8[2] ^ 0x80) < 0x40) &&
					 ((pSource8[3] ^ 0x80) < 0x40) &&
					 ((pSource8[4] ^ 0x80) < 0x40) &&
					  (pSource8[0] >= 0xf9 || pSource8[1] >= 0x88)))
					break; //The character is invalid. It is important that we check for this because various security issues potentially arise if we don't.
				pSource8 += 5;
			}
			else
				break; //The input string is not long enough to finish reading the current character.
		}
		else if(pSource8[0] < 0xFE) // If 6 input chars result in 1 output char...
		{
			if((pSource8End - pSource8) >= 6)
			{
				if(!(((pSource8[1] ^ 0x80) < 0x40) &&
					 ((pSource8[2] ^ 0x80) < 0x40) &&
					 ((pSource8[3] ^ 0x80) < 0x40) &&
					 ((pSource8[4] ^ 0x80) < 0x40) &&
					 ((pSource8[5] ^ 0x80) < 0x40) &&
					  (pSource8[0] >= 0xfd || pSource8[1] >= 0x84)))
					break; //The character is invalid. It is important that we check for this because various security issues potentially arise if we don't.
				pSource8 += 6;
			}
			else
				break; //The input string is not long enough to finish reading the current character.
		}
		else //Else the current input char is invalid.
			break;
	}

	return (pSource8 == pSource8End); // The return value is OK if we successfully processed all characters.
}

// Returns the pointer p incremented by n multibyte characters.
// The string must be a valid UTF8 string or else the behavior is undefined.
// If the string is not known to be valid, then it should be first validated independently
// or a validating version of this function should be used instead.
EASTDC_API char* UTF8Increment(const char* p, size_t n)
{
	while(n--)
	{
		// To do: Change this code to instead use the utf8lengthTable fropm EAString.cpp

		const int c = (uint8_t)*p;

		if     (c <= 0xc1)    // Actually, any value greater than 0x80 and less than 0xc2 is an invalid leading UTF8 char.
			p += 1;
		else if(c <= 0xdf) 
			p += 2;
		else if(c <= 0xef)
			p += 3;
		else if(c <= 0xf7)
			p += 4;
		else if(c <= 0xfb)
			p += 5;
		else if(c <= 0xfd)
			p += 6;
		else
			p += 1;           // Error. We return 1 instead of 0 or -1 because the user is probably iterating a string and so this is safer.
	}

	return (char*)p;
}

// Returns the pointer p decremented by n multibyte characters.
// The string must be decrementable by the given number of characters or else 
// the behavior becomes undefined.
// The string must be a valid UTF8 string or else the behavior is undefined.
// If the string is not known to be valid, then it should be first validated independently
// or a validating version of this function should be used instead.
EASTDC_API char* UTF8Decrement(const char* p, size_t n)
{
	while(n)
	{
		if(!UTF8IsFollowByte(*--p))
			--n;
	}

	return (char*)p;
}

// Returns number of Unicode characters are in the UTF8-encoded string.
// Return value will be <= Strlen(pString).
// The string p must be 0-terminated or the behavior of this function is undefined.
// The string must be a valid UTF8 string or else the behavior is undefined.
// If the string is not known to be valid, then it should be first validated independently
// or a validating version of this function should be used instead.
EASTDC_API size_t UTF8Length(const char* p)
{
	size_t n = 0;

	while(*p)
	{
		if((*p & 0xc0) != 0x80) // If this is a leading char...
			++n;
		++p;
	}

	return n;
}

// Returns number of characters that would be in a UTF8-encoded string.
// Return value will be >= Strlen(pString).
// The string p must be 0-terminated or the behavior of this function is undefined.
EASTDC_API size_t UTF8Length(const char16_t* p)
{
	size_t   n = 0;
	uint32_t c;

	while((c = *p++) != 0)
	{
		if(c < 0x00000080)
			n += 1;
		else if(c < 0x00000800)
			n += 2;
		else // if(c < 0x00010000) 
			n += 3;
	}

	return n;
}

EASTDC_API size_t UTF8Length(const char32_t* p)
{
	size_t   n = 0;
	uint32_t c;

	while((c = *p++) != 0)
	{
		if(c < 0x00000080)
			n += 1;
		else if(c < 0x00000800)
			n += 2;
		else // if(c < 0x00010000) 
			n += 3;
	}

	return n;
}

EASTDC_API size_t UTF8CharSize(const char* p)
{
	const int c = (uint8_t)*p;
	if     (c <= 0xc2)
		return 1;
	else if(c <= 0xdf)
		return 2;
	else if(c <= 0xef)
		return 3;
	else if(c <= 0xf7)    // This refers to a unicode point > char16_t
		return 4;
	else if(c <= 0xfb)    // This refers to a unicode point > char16_t
		return 5;
	else if(c <= 0xfd)    // This refers to a unicode point > char16_t
		return 6;
	return 1; // Error. We return 1 instead of 0 or -1 because the user is probably iterating a string and so this is safer.
}

EASTDC_API size_t UTF8CharSize(char16_t c)
{
	if(c < 0x00000080)
		return 1;
	else if(c < 0x00000800)
		return 2;
	else // if(c < 0x00010000) 
		return 3;

	// The following would be used if the input was 32 bit instead of 16 bit.
	//else if(c < 0x00010000)
	//    return 3;
	//else if(c < 0x00200000)
	//    return 4;
	//else if(c < 0x04000000)
	//    return 5;
	//else if(c <= 0x7fffffff)
	//    return 6;
	//
	//return 1; // Error
}

EASTDC_API size_t UTF8CharSize(char32_t c)
{
	if((uint32_t)c < 0x00000080)
		return 1;
	else if((uint32_t)c < 0x00000800)
		return 2;
	else if((uint32_t)c < 0x00010000)
		return 3;
	else if((uint32_t)c < 0x00200000)
		return 4;
	else if((uint32_t)c < 0x04000000)
		return 5;
	else if((uint32_t)c < 0x80000000)
		return 6;
	
	return 1; // Error
}

EASTDC_API char16_t UTF8ReadChar(const char* p, const char** ppEnd)
{
	char16_t        c = 0;
	const char*  pCurrent;
	uint8_t         cChar0((uint8_t)*p), cChar1, cChar2, cChar3;

	//assert((cChar0 != 0xFE) && (cChar0 != 0xFF));     //  No byte can contain 0xFE or 0xFF

	if(cChar0 < 0x80)
	{
		c = cChar0;
		pCurrent = p + 1;
	}
	else
	{
		//assert((cChar0 & 0xC0) == 0xC0);              //  The top two bits need to be equal to 1

		if((cChar0 & 0xE0) == 0xC0)
		{
			c = (char16_t)((cChar0 & 0x1F) << 6);

			cChar1 = static_cast<uint8_t>(p[1]);
			//assert((cChar1 & 0xC0) == 0x80);          //  All subsequent code should be b10xxxxxx
			c |= cChar1 & 0x3F;

			//assert(c >= 0x0080 && c < 0x0800);        //  Check that we have the smallest coding

			pCurrent = p + 2;
		}
		else if((cChar0 & 0xF0) == 0xE0)
		{
			c = (char16_t)((cChar0 & 0xF) << 12);

			cChar1 = static_cast<uint8_t>(p[1]);
			//assert((cChar1 & 0xC0) == 0x80);           //  All subsequent code should be b10xxxxxx
			c |= (cChar1 & 0x3F) << 6;

			cChar2 = static_cast<uint8_t>(p[2]);
			//assert((cChar2 & 0xC0) == 0x80);           //  All subsequent code should be b10xxxxxx
			c |= cChar2 & 0x3F;

			//assert(c >= 0x00000800 && c <  0x00010000); //  Check that we have the smallest coding

			pCurrent = p + 3;
		}
		else
		{
			//assert((cChar0 & 0xf8) == 0xf0);          //  We handle the unicode but not UCS-4
			c = (char16_t)((cChar0 & 0x7) << 18);

			cChar1 = static_cast<uint8_t>(p[1]);
			//assert((cChar1 & 0xC0) == 0x80);          //  All subsequent code should be b10xxxxxx
			c |= (char16_t)((cChar1 & 0x3F) << 12);

			cChar2 = static_cast<uint8_t>(p[2]);
			//assert((cChar2 & 0xC0) == 0x80);          //  All subsequent code should be b10xxxxxx
			c |= (cChar2 & 0x3F) << 6;

			cChar3 = static_cast<uint8_t>(p[3]);
			//assert((cChar3 & 0xC0) == 0x80);          //  All subsequent code should be b10xxxxxx
			c |= cChar3 & 0x3F;

			//assert(c >= 0x00010000 && c <= 0x0010FFFF); //  Check that we have the smallest coding, Unicode and not ucs-4

			pCurrent = p + 4;
		}
	}

	if(ppEnd)
		*ppEnd = pCurrent;

	return c;
}

// This function assumes that there is enough space at p to write the char.
// At most three bytes are needed to write a char16_t value and 6 bytes are
// needed to write a char32_t value.
EASTDC_API char* UTF8WriteChar(char* p, char16_t c)
{
	if(c < 0x80)
	{
		*p++ = (char)(uint8_t)c;
	}
	else if(c < 0x0800)
	{
		*p++ = (char)(uint8_t)((c >> 6) | 0xC0);
		*p++ = (char)(uint8_t)((c & 0x3F) | 0x80);
	}
	else // if(c < 0x00010000)
	{
		*p++ = (char)(uint8_t)((c >> 12) | 0xE0);
		*p++ = (char)(uint8_t)(((c >> 6) & 0x3F) | 0x80);
		*p++ = (char)(uint8_t)((c & 0x3F) | 0x80);
	}
	//else
	//{
	//    *p++ = (char)(uint8_t)((c >> 18) | 0xF0);
	//    *p++ = (char)(uint8_t)(((c >> 12) & 0x3F) | 0x80);
	//    *p++ = (char)(uint8_t)(((c >> 6) & 0x3F) | 0x80);
	//    *p++ = (char)(uint8_t)((c & 0x3F) | 0x80);
	//}

	return p;
}

// This function assumes that there is enough space at p to write the char.
// At most three bytes are needed to write a char32_t value and 6 bytes are
// needed to write a char32_t value.
EASTDC_API char* UTF8WriteChar(char* p, char32_t c)
{
	if((uint32_t)c < 0x80)
	{
		*p++ = (char)(uint8_t)c;
	}
	else if((uint32_t)c < 0x0800)
	{
		*p++ = (char)(uint8_t)((c >> 6) | 0xC0);
		*p++ = (char)(uint8_t)((c & 0x3F) | 0x80);
	}
	else if((uint32_t)c < 0x00010000)
	{
		*p++ = (char)(uint8_t)((c >> 12) | 0xE0);
		*p++ = (char)(uint8_t)(((c >> 6) & 0x3F) | 0x80);
		*p++ = (char)(uint8_t)((c & 0x3F) | 0x80);
	}
	else
	{
		*p++ = (char)(uint8_t)((c >> 18) | 0xF0);
		*p++ = (char)(uint8_t)(((c >> 12) & 0x3F) | 0x80);
		*p++ = (char)(uint8_t)(((c >> 6) & 0x3F) | 0x80);
		*p++ = (char)(uint8_t)((c & 0x3F) | 0x80);
	}

	return p;
}

///////////////////////////////////////////////////////////////////////////////
// MatchPattern
//
// This function is recursively called on substrings. 
// Used by the WildcardMatch function.
//
template <class CharT>
bool MatchPattern(const CharT* pElement, const CharT* pPattern)
{
	if((*pPattern == (CharT)'*') && !pPattern[1])
		return true;                                       // The pattern is set to match everything, so return true.
	else if(!*pElement && *pPattern)
		return false;                                      // The element is empty but the pattern is not, so return false.
	else if(!*pElement)
		return true;                                       // The element and pattern are both empty, so we are done. Return true.
	else
	{
		if(*pPattern == (CharT)'*')
		{
			if(MatchPattern(pElement, pPattern+1))          // What this section does is try to match source segments to
				return true;                                // the '*' portion of the pattern. As many parts of the source that
			else                                            // can be assigned to the '*' portion of the pattern are done. If
				return MatchPattern(pElement+1, pPattern);  // not possible, we pop out of the whole thing.
		}
		else if(*pPattern == (CharT)'?')
			return MatchPattern(pElement+1, pPattern+1);    // The pattern accepts any character here, so move onto the next character.
		else
		{
			if(*pElement == *pPattern)
				return MatchPattern(pElement+1, pPattern+1); // The current element and pattern chars match, so move onto next character.
			else
				return false;                                // The current element char simply doesn't match the pattern char, so return false.
		}
	}
	// return true;   // This should never get executed, but some compilers might not be smart enough to realize it.
}

///////////////////////////////////////////////////////////////////////////////
// WildcardMatch
//
// We go through extra effort below to avoid doing memory allocation in most cases.
//
EASTDC_API bool WildcardMatch(const char* pString, const char* pPattern, bool bCaseSensitive)
{
	if(bCaseSensitive)
		return MatchPattern(pString, pPattern);
	else
	{
		// Do efficient string conversion to lower case...
		char  pStringLBuffer[384];
		char* pStringL;
		char* pStringLAllocated;
		size_t   nStringLLength = Strlen(pString);

		if(nStringLLength >= (sizeof(pStringLBuffer) / sizeof(pStringLBuffer[0]) - 1))
		{
			pStringLAllocated = EASTDC_NEW("EATextUtil/StringAllocated/char[]") char[nStringLLength + 1];
			pStringL          = pStringLAllocated;
		}
		else
		{
			pStringLAllocated = NULL;
			pStringL          = pStringLBuffer;
		}
		Strcpy(pStringL, pString);
		Strlwr(pStringL);

		// Do efficient pattern conversion to lower case...
		char  pPatternLBuffer[32];
		char* pPatternL;
		char* pPatternLAllocated;
		size_t   nPatternLLength = Strlen(pPattern);

		if(nPatternLLength >= (sizeof(pPatternLBuffer) / sizeof(pPatternLBuffer[0]) - 1))
		{
			pPatternLAllocated = EASTDC_NEW("EATextUtil/PatternAllocated/char[]") char[nPatternLLength + 1];
			pPatternL          = pPatternLAllocated;
		}
		else
		{
			pPatternLAllocated = NULL;
			pPatternL          = pPatternLBuffer;
		}
		Strcpy(pPatternL, pPattern);
		Strlwr(pPatternL);

		const bool bResult = MatchPattern(pStringL, pPatternL);

		delete[] pStringLAllocated; // In most cases, this will be NULL and there will be no effect.
		delete[] pPatternLAllocated;

		return bResult;
   }
}

///////////////////////////////////////////////////////////////////////////////
// WildcardMatch
//
// We go through extra effort below to avoid doing memory allocation in most cases.
//
EASTDC_API bool WildcardMatch(const char16_t* pString, const char16_t* pPattern, bool bCaseSensitive)
{
	if(bCaseSensitive)
		return MatchPattern(pString, pPattern);
	else
	{
		// Do efficient string conversion to lower case...
		char16_t  pStringLBuffer[384];
		char16_t* pStringL;
		char16_t* pStringLAllocated;
		size_t    nStringLLength = Strlen(pString);

		if(nStringLLength >= (sizeof(pStringLBuffer) / sizeof(pStringLBuffer[0]) - 1))
		{
			pStringLAllocated = EASTDC_NEW("EATextUtil/StringAllocated/char16[]") char16_t[nStringLLength + 1];
			pStringL          = pStringLAllocated;
		}
		else
		{
			pStringLAllocated = NULL;
			pStringL          = pStringLBuffer;
		}
		Strcpy(pStringL, pString);
		Strlwr(pStringL);

		// Do efficient pattern conversion to lower case...
		char16_t  pPatternLBuffer[32];
		char16_t* pPatternL;
		char16_t* pPatternLAllocated;
		size_t    nPatternLLength = Strlen(pPattern);

		if(nPatternLLength >= (sizeof(pPatternLBuffer) / sizeof(pPatternLBuffer[0]) - 1))
		{
			pPatternLAllocated = EASTDC_NEW("EATextUtil/PatternAllocated/char16[]") char16_t[nPatternLLength + 1];
			pPatternL          = pPatternLAllocated;
		}
		else
		{
			pPatternLAllocated = NULL;
			pPatternL          = pPatternLBuffer;
		}
		Strcpy(pPatternL, pPattern);
		Strlwr(pPatternL);

		const bool bResult = MatchPattern(pStringL, pPatternL);

		delete[] pStringLAllocated; // In most cases, this will be NULL and there will be no effect.
		delete[] pPatternLAllocated;

		return bResult;
	}
}

///////////////////////////////////////////////////////////////////////////////
// WildcardMatch
//
// We go through extra effort below to avoid doing memory allocation in most cases.
//
EASTDC_API bool WildcardMatch(const char32_t* pString, const char32_t* pPattern, bool bCaseSensitive)
{
	if(bCaseSensitive)
		return MatchPattern(pString, pPattern);
	else
	{
		// Do efficient string conversion to lower case...
		char32_t  pStringLBuffer[384];
		char32_t* pStringL;
		char32_t* pStringLAllocated;
		size_t    nStringLLength = Strlen(pString);

		if(nStringLLength >= (sizeof(pStringLBuffer) / sizeof(pStringLBuffer[0]) - 1))
		{
			pStringLAllocated = EASTDC_NEW("EATextUtil/StringAllocated/char32[]") char32_t[nStringLLength + 1];
			pStringL          = pStringLAllocated;
		}
		else
		{
			pStringLAllocated = NULL;
			pStringL          = pStringLBuffer;
		}
		Strcpy(pStringL, pString);
		Strlwr(pStringL);

		// Do efficient pattern conversion to lower case...
		char32_t  pPatternLBuffer[32];
		char32_t* pPatternL;
		char32_t* pPatternLAllocated;
		size_t    nPatternLLength = Strlen(pPattern);

		if(nPatternLLength >= (sizeof(pPatternLBuffer) / sizeof(pPatternLBuffer[0]) - 1))
		{
			pPatternLAllocated = EASTDC_NEW("EATextUtil/PatternAllocated/char32[]") char32_t[nPatternLLength + 1];
			pPatternL          = pPatternLAllocated;
		}
		else
		{
			pPatternLAllocated = NULL;
			pPatternL          = pPatternLBuffer;
		}
		Strcpy(pPatternL, pPattern);
		Strlwr(pPatternL);

		const bool bResult = MatchPattern(pStringL, pPatternL);

		delete[] pStringLAllocated; // In most cases, this will be NULL and there will be no effect.
		delete[] pPatternLAllocated;

		return bResult;
	}
}

//////////////////////////////////////////////////////////////////////////
// GetTextLine
//
EASTDC_API const char* GetTextLine(const char* pText, const char* pTextEnd, const char** ppNewText)
{
	if(pText < pTextEnd)
	{
		while((pText < pTextEnd) && (*pText != '\r') && (*pText != '\n'))
			++pText;

		if(ppNewText)
		{
			*ppNewText = pText;

			if(*ppNewText < pTextEnd)
			{
				if((++*ppNewText < pTextEnd) && (**ppNewText ^ *pText) == ('\r' ^ '\n'))
					++*ppNewText;
			}
		}
	}
	else if(ppNewText)
		*ppNewText = pTextEnd;

	return pText;
}

//////////////////////////////////////////////////////////////////////////
// GetTextLine
//
EASTDC_API const char16_t* GetTextLine(const char16_t* pText, const char16_t* pTextEnd, const char16_t** ppNewText)
{
	if(pText < pTextEnd)
	{
		while((pText < pTextEnd) && (*pText != '\r') && (*pText != '\n'))
			++pText;

		if(ppNewText)
		{
			*ppNewText = pText;

			if(*ppNewText < pTextEnd)
			{
				if((++*ppNewText < pTextEnd) && (**ppNewText ^ *pText) == ('\r' ^ '\n'))
					++*ppNewText;
			}
		}
	}
	else if(ppNewText)
		*ppNewText = pTextEnd;

	return pText;
}

//////////////////////////////////////////////////////////////////////////
// GetTextLine
//
EASTDC_API const char32_t* GetTextLine(const char32_t* pText, const char32_t* pTextEnd, const char32_t** ppNewText)
{
	if(pText < pTextEnd)
	{
		while((pText < pTextEnd) && (*pText != '\r') && (*pText != '\n'))
			++pText;

		if(ppNewText)
		{
			*ppNewText = pText;

			if(*ppNewText < pTextEnd)
			{
				if((++*ppNewText < pTextEnd) && (**ppNewText ^ *pText) == ('\r' ^ '\n'))
					++*ppNewText;
			}
		}
	}
	else if(ppNewText)
		*ppNewText = pTextEnd;

	return pText;
}

EASTDC_API bool ParseDelimitedText(const char* pText, const char* pTextEnd, char cDelimiter, 
								   const char*& pToken, const char*& pTokenEnd, const char** ppNewText)
{
	int  nQuoteLevel     = 0;
	bool bDelimiterFound = false;

	// We remove leading spaces.
	for(pToken = pText; pToken < pTextEnd; ++pToken)
	{
		if((*pToken != ' ') && (*pToken != '\t'))
			break;
	}

	for(pTokenEnd = pToken; pTokenEnd < pTextEnd; ++pTokenEnd)
	{
		const bool bLastCharacter = ((pTokenEnd + 1) == pTextEnd);

		if(cDelimiter == ' ')  // The space char delimiter is a special case that means delimit by whitespace.
			bDelimiterFound = ((*pTokenEnd == ' ') || (*pTokenEnd == '\t'));
		else
			bDelimiterFound = (*pTokenEnd == cDelimiter);

		if(bDelimiterFound || bLastCharacter) // If we found a delimiter or if we are on the last character...
		{
			if(!bDelimiterFound)
				++pTokenEnd;

			const bool bInQuotes = ((nQuoteLevel & 1) != 0);

			if(!bInQuotes || bLastCharacter) // If not within a quoted section...
			{
				if(ppNewText)
					*ppNewText = pTokenEnd;

				if((cDelimiter != ' ') && (pTokenEnd != pTextEnd))
				{
					// Eliminate spaces before the trailing delimiter.
					while((pTokenEnd != pToken) && ((pTokenEnd[-1] == ' ') || (pTokenEnd[-1] == '\t')))
						pTokenEnd--;
				}

				if((pToken != pTextEnd) && (*pToken == '"') && (pTokenEnd[-1] == '"'))
				{
					pToken++;
					pTokenEnd--;
				}

				return true;
			}
		}
		else if(*pTokenEnd == '"')
			nQuoteLevel++;
	}

	if(ppNewText)
		*ppNewText = pTokenEnd;

	return false;
}

//////////////////////////////////////////////////////////////////////////
// ParseDelimitedText
//
// This function takes a line text that has fields separated by delimiters
// and parses the line into the component fields. It is common to read
// command lines like this or to parse ini file settings like this.
//
EASTDC_API bool ParseDelimitedText(const char16_t* pText, const char16_t* pTextEnd, char16_t cDelimiter, 
								   const char16_t*& pToken, const char16_t*& pTokenEnd, const char16_t** ppNewText)
{
	int  nQuoteLevel     = 0;
	bool bDelimiterFound = false;

	// We remove leading spaces.
	for(pToken = pText; pToken < pTextEnd; ++pToken)
	{
		if((*pToken != ' ') && (*pToken != '\t'))
			break;
	}

	for(pTokenEnd = pToken; pTokenEnd < pTextEnd; ++pTokenEnd)
	{
		const bool bLastCharacter = ((pTokenEnd + 1) == pTextEnd);

		if(cDelimiter == ' ')  // The space char delimiter is a special case that means delimit by whitespace.
			bDelimiterFound = ((*pTokenEnd == ' ') || (*pTokenEnd == '\t'));
		else
			bDelimiterFound = (*pTokenEnd == cDelimiter);

		if(bDelimiterFound || bLastCharacter) // If we found a delimiter or if we are on the last character...
		{
			if(!bDelimiterFound)
				++pTokenEnd;

			const bool bInQuotes = ((nQuoteLevel & 1) != 0);

			if(!bInQuotes || bLastCharacter) // If not within a quoted section...
			{
				if(ppNewText)
					*ppNewText = pTokenEnd;

				if((cDelimiter != ' ') && (pTokenEnd != pTextEnd))
				{
					// Eliminate spaces before the trailing delimiter.
					while((pTokenEnd != pToken) && ((pTokenEnd[-1] == ' ') || (pTokenEnd[-1] == '\t')))
						pTokenEnd--;
				}

				if((pToken != pTextEnd) && (*pToken == '"') && (pTokenEnd[-1] == '"'))
				{
					pToken++;
					pTokenEnd--;
				}

				return true;
			}
		}
		else if(*pTokenEnd == '"')
			nQuoteLevel++;
	}

	if(ppNewText)
		*ppNewText = pTokenEnd;

	return false;
}

//////////////////////////////////////////////////////////////////////////
// ParseDelimitedText
//
// This function takes a line text that has fields separated by delimiters
// and parses the line into the component fields. It is common to read
// command lines like this or to parse ini file settings like this.
//
EASTDC_API bool ParseDelimitedText(const char32_t* pText, const char32_t* pTextEnd, char32_t cDelimiter, 
								   const char32_t*& pToken, const char32_t*& pTokenEnd, const char32_t** ppNewText)
{
	int  nQuoteLevel     = 0;
	bool bDelimiterFound = false;

	// We remove leading spaces.
	for(pToken = pText; pToken < pTextEnd; ++pToken)
	{
		if((*pToken != ' ') && (*pToken != '\t'))
			break;
	}

	for(pTokenEnd = pToken; pTokenEnd < pTextEnd; ++pTokenEnd)
	{
		const bool bLastCharacter = ((pTokenEnd + 1) == pTextEnd);

		if(cDelimiter == ' ')  // The space char delimiter is a special case that means delimit by whitespace.
			bDelimiterFound = ((*pTokenEnd == ' ') || (*pTokenEnd == '\t'));
		else
			bDelimiterFound = (*pTokenEnd == cDelimiter);

		if(bDelimiterFound || bLastCharacter) // If we found a delimiter or if we are on the last character...
		{
			if(!bDelimiterFound)
				++pTokenEnd;

			const bool bInQuotes = ((nQuoteLevel & 1) != 0);

			if(!bInQuotes || bLastCharacter) // If not within a quoted section...
			{
				if(ppNewText)
					*ppNewText = pTokenEnd;

				if((cDelimiter != ' ') && (pTokenEnd != pTextEnd))
				{
					// Eliminate spaces before the trailing delimiter.
					while((pTokenEnd != pToken) && ((pTokenEnd[-1] == ' ') || (pTokenEnd[-1] == '\t')))
						pTokenEnd--;
				}

				if((pToken != pTextEnd) && (*pToken == '"') && (pTokenEnd[-1] == '"'))
				{
					pToken++;
					pTokenEnd--;
				}

				return true;
			}
		}
		else if(*pTokenEnd == '"')
			nQuoteLevel++;
	}

	if(ppNewText)
		*ppNewText = pTokenEnd;

	return false;
}

///////////////////////////////////////////////////////////////////////////////
// ConvertBinaryDataToASCIIArray
//
// Since every binary byte converts to exactly 2 ascii bytes, the ASCII
// array  must have space for at least twice the amount of bytes
// as 'nBinaryDataLength' + 1.
//
EASTDC_API void ConvertBinaryDataToASCIIArray(const void* pBinaryData_, size_t nBinaryDataLength, char* pASCIIArray)
{
	const uint8_t* pBinaryData = (uint8_t*)pBinaryData_;
	const uint8_t* pEnd = pBinaryData + nBinaryDataLength;

	while(pBinaryData < pEnd)
	{
		*pASCIIArray = (char)('0' + ((*pBinaryData & 0xf0) >> 4));  // Convert the high byte to a number between 1 and 15.
		if(*pASCIIArray > '9')
			*pASCIIArray += 7; // Convert the ':' to 'A', for example.
		pASCIIArray++;
		*pASCIIArray = (char)('0' + (*pBinaryData & 0x0f));         // Convert the low byte to a number between 1 and 15.
		if(*pASCIIArray > '9')
			*pASCIIArray += 7; // Convert the ':' to 'A', for example.
		pASCIIArray++;
		pBinaryData++;
	}

	*pASCIIArray = '\0';
}

EASTDC_API void ConvertBinaryDataToASCIIArray(const void* pBinaryData_, size_t nBinaryDataLength, char16_t* pASCIIArray)
{
	const uint8_t* pBinaryData = (uint8_t*)pBinaryData_;
	const uint8_t* pEnd = pBinaryData + nBinaryDataLength;

	while(pBinaryData < pEnd)
	{
		*pASCIIArray = (char16_t)('0' + ((*pBinaryData & 0xf0) >> 4));  // Convert the high byte to a number between 1 and 15.
		if(*pASCIIArray > '9')
			*pASCIIArray += 7; // Convert the ':' to 'A', for example.
		pASCIIArray++;
		*pASCIIArray = (char16_t)('0' + (*pBinaryData & 0x0f));         // Convert the low byte to a number between 1 and 15.
		if(*pASCIIArray > '9')
			*pASCIIArray += 7; // Convert the ':' to 'A', for example.
		pASCIIArray++;
		pBinaryData++;
	}

	*pASCIIArray = '\0';
}

EASTDC_API void ConvertBinaryDataToASCIIArray(const void* pBinaryData_, size_t nBinaryDataLength, char32_t* pASCIIArray)
{
	const uint8_t* pBinaryData = (uint8_t*)pBinaryData_;
	const uint8_t* pEnd = pBinaryData + nBinaryDataLength;

	while(pBinaryData < pEnd)
	{
		*pASCIIArray = (char32_t)('0' + ((*pBinaryData & 0xf0) >> 4));  // Convert the high byte to a number between 1 and 15.
		if(*pASCIIArray > '9')
			*pASCIIArray += 7; // Convert the ':' to 'A', for example.
		pASCIIArray++;
		*pASCIIArray = (char32_t)('0' + (*pBinaryData & 0x0f));         // Convert the low byte to a number between 1 and 15.
		if(*pASCIIArray > '9')
			*pASCIIArray += 7; // Convert the ':' to 'A', for example.
		pASCIIArray++;
		pBinaryData++;
	}

	*pASCIIArray = '\0';
}

//////////////////////////////////////////////////////////////////////////////
// ConvertASCIIArrayToBinaryData (8 bit version)
//
// We have a boolean return value because it is possible that the ascii data is
// corrupt. We check for this corruption and return false if so, while converting
// all corrupt bytes to valid ones.
//
EASTDC_API bool ConvertASCIIArrayToBinaryData(const char* pASCIIArray, size_t nASCIIArrayLength, void* pBinaryData)
{
	uint8_t*        pBinaryData8 = (uint8_t*)pBinaryData;
	const char*  pEnd = pASCIIArray + nASCIIArrayLength;
	char         cTemp;
	bool            bReturnValue(true);

	while(pASCIIArray < pEnd)
	{
		*pBinaryData8 = 0;

		for(int j = 4; j >= 0; j -= 4)
		{
			cTemp = *pASCIIArray;

			if(cTemp < '0') // Do some bounds checking.
			{
				cTemp = '0';
				bReturnValue = false;
			}
			else if(cTemp > 'F') // Do some bounds checking.
			{
				if(cTemp >= 'a' && cTemp <= 'f')
					cTemp -= 39; // Convert 'a' to ':'.
				else
				{
					cTemp = '0';
					bReturnValue = false;
				}
			}
			else if(cTemp > '9' && cTemp < 'A') // Do some bounds checking.
			{
				cTemp = '0';
				bReturnValue = false;
			}
			else if(cTemp >= 'A')
				cTemp -= 7;

			*pBinaryData8 = (uint8_t)(*pBinaryData8 + ((cTemp - '0') << j));
			pASCIIArray++;
		}

		pBinaryData8++;
	}

	return bReturnValue;
}

//////////////////////////////////////////////////////////////////////////////
// ConvertASCIIArrayToBinaryData (16 bit version)
//
// We have a boolean return value because it is possible that the ascii data is
// corrupt. We check for this corruption and return false if so, while converting
// all corrupt bytes to valid ones.
//
EASTDC_API bool ConvertASCIIArrayToBinaryData(const char16_t* pASCIIArray, size_t nASCIIArrayLength, void* pBinaryData)
{
	uint8_t*        pBinaryData8 = (uint8_t*)pBinaryData;
	const char16_t* pEnd = pASCIIArray + nASCIIArrayLength;
	char16_t        cTemp;
	bool            bReturnValue(true);

	while(pASCIIArray < pEnd)
	{
		*pBinaryData8 = 0;

		for(int j = 4; j >= 0; j -= 4)
		{
			cTemp = *pASCIIArray;

			if(cTemp < '0') // Do some bounds checking.
			{
				cTemp = '0';
				bReturnValue = false;
			}
			else if(cTemp > 'F') // Do some bounds checking.
			{
				if(cTemp >= 'a' && cTemp <= 'f')
					cTemp -= 39; // Convert 'a' to ':'.
				else
				{
					cTemp = '0';
					bReturnValue = false;
				}
			}
			else if(cTemp > '9' && cTemp < 'A') // Do some bounds checking.
			{
				cTemp = '0';
				bReturnValue = false;
			}
			else if(cTemp >= 'A')
				cTemp -= 7;

			*pBinaryData8 = (uint8_t)(*pBinaryData8 + ((cTemp - '0') << j));
			pASCIIArray++;
		}

		pBinaryData8++;
	}

	return bReturnValue;
}

//////////////////////////////////////////////////////////////////////////////
// ConvertASCIIArrayToBinaryData (32 bit version)
//
// We have a boolean return value because it is possible that the ascii data is
// corrupt. We check for this corruption and return false if so, while converting
// all corrupt bytes to valid ones.
//
EASTDC_API bool ConvertASCIIArrayToBinaryData(const char32_t* pASCIIArray, size_t nASCIIArrayLength, void* pBinaryData)
{
	uint8_t*        pBinaryData8 = (uint8_t*)pBinaryData;
	const char32_t* pEnd = pASCIIArray + nASCIIArrayLength;
	char32_t        cTemp;
	bool            bReturnValue(true);

	while(pASCIIArray < pEnd)
	{
		*pBinaryData8 = 0;

		for(int j = 4; j >= 0; j -= 4)
		{
			cTemp = *pASCIIArray;

			if(cTemp < '0') // Do some bounds checking.
			{
				cTemp = '0';
				bReturnValue = false;
			}
			else if(cTemp > 'F') // Do some bounds checking.
			{
				if(cTemp >= 'a' && cTemp <= 'f')
					cTemp -= 39; // Convert 'a' to ':'.
				else
				{
					cTemp = '0';
					bReturnValue = false;
				}
			}
			else if(cTemp > '9' && cTemp < 'A') // Do some bounds checking.
			{
				cTemp = '0';
				bReturnValue = false;
			}
			else if(cTemp >= 'A')
				cTemp -= 7;

			*pBinaryData8 = (uint8_t)(*pBinaryData8 + ((cTemp - '0') << j));
			pASCIIArray++;
		}

		pBinaryData8++;
	}

	return bReturnValue;
}

//////////////////////////////////////////////////////////////////////////////
// SplitTokenDelimited (8 bit version)
//  
EASTDC_API bool SplitTokenDelimited(const char* pSource, size_t nSourceLength, char cDelimiter, 
									char* pToken, size_t nTokenLength, const char** ppNewSource)
{
	// terminate the token (so it appears empty if we don't find anything)
	if(pToken && nTokenLength)
		*pToken = 0;

	if(pSource && nSourceLength && *pSource)
	{
		// look for the delimiter
		for(size_t i = 0; i < nSourceLength && *pSource; i++)
		{
			const char cTemp(*pSource);

			// update new source pointer if present
			if(ppNewSource)
				(*ppNewSource)++;

			if(cTemp == cDelimiter) // If there is a delimiter match...
				break; // We are done.
			else
			{
				// keep moving characters into the token until we find the delimiter or reached the end of the token string
				if(pToken && ((i + 1) < nTokenLength)) // we need an extra character for terminating null
				{
					*pToken = cTemp;    // add the character
					 pToken++;          // increment the token pointer
					*pToken = 0;        // insert terminating null character
				}

				pSource++; // increment source pointer
			}
		}

		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// SplitTokenDelimited (16 bit version)
//
// Implemented by Blazej Stompel and Paul Pedriana
//
EASTDC_API bool SplitTokenDelimited(const char16_t* pSource, size_t nSourceLength, char16_t cDelimiter, 
									char16_t* pToken, size_t nTokenLength, const char16_t** ppNewSource)
{
	// terminate the token (so it appears empty if we don't find anything)
	if(pToken && nTokenLength)
		*pToken = 0;

	if(pSource && nSourceLength && *pSource)
	{
		// look for the delimiter
		for(size_t i = 0; i < nSourceLength && *pSource; i++)
		{
			const char16_t cTemp(*pSource);

			// update new source pointer if present
			if(ppNewSource)
				(*ppNewSource)++;

			if(cTemp == cDelimiter) // If there is a delimiter match...
				break; // We are done.
			else
			{
				// keep moving characters into the token until we find the delimiter or reached the end of the token string
				if(pToken && ((i + 1) < nTokenLength)) // we need an extra character for terminating null
				{
					*pToken = cTemp;    // add the character
					 pToken++;          // increment the token pointer
					*pToken = 0;        // insert terminating null character
				}

				pSource++; // increment source pointer
			}
		}

		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// SplitTokenDelimited (32 bit version)
//
// Implemented by Blazej Stompel and Paul Pedriana
//
EASTDC_API bool SplitTokenDelimited(const char32_t* pSource, size_t nSourceLength, char32_t cDelimiter, 
									char32_t* pToken, size_t nTokenLength, const char32_t** ppNewSource)
{
	// terminate the token (so it appears empty if we don't find anything)
	if(pToken && nTokenLength)
		*pToken = 0;

	if(pSource && nSourceLength && *pSource)
	{
		// look for the delimiter
		for(size_t i = 0; i < nSourceLength && *pSource; i++)
		{
			const char32_t cTemp(*pSource);

			// update new source pointer if present
			if(ppNewSource)
				(*ppNewSource)++;

			if(cTemp == cDelimiter) // If there is a delimiter match...
				break; // We are done.
			else
			{
				// keep moving characters into the token until we find the delimiter or reached the end of the token string
				if(pToken && ((i + 1) < nTokenLength)) // we need an extra character for terminating null
				{
					*pToken = cTemp;    // add the character
					 pToken++;          // increment the token pointer
					*pToken = 0;        // insert terminating null character
				}

				pSource++; // increment source pointer
			}
		}

		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// SplitTokenSeparated (8 bit version)
//
EASTDC_API bool SplitTokenSeparated(const char* pSource, size_t nSourceLength, char c, 
									char* pToken, size_t nTokenLength, const char** ppNewSource)
{
	// terminate the token (so it appears empty if we don't find anything)

	if(pToken && nTokenLength)
		*pToken = '\0';

	if(pSource)
	{
		// keep track of how many characters we have written to the token buffer
		size_t nTokenIndex = 0;

		// keep track whether we found the token and if we are done reading it
		bool bFoundToken = false;
		bool bReadToken  = false;

		// look for the separators
		for(size_t i = 0; i < nSourceLength; i++)
		{
			// get the character
			const char cTemp(*pSource);

			// quit if we found the terminating null character
			if(cTemp != '\0')
			{
				// is the character not a separator ?
				if(cTemp != c)
				{
					// we have a token
					bFoundToken = true;

					// were we done reading the token ?
					if(bReadToken)
						return true;
					else
					{
						// add the character to the token
						if(pToken && (nTokenIndex + 1) < nTokenLength) // we need an extra character for terminating null
						{
							// add the character
							*pToken = cTemp;

							// increment the token pointer
							pToken++;

							// and index
							nTokenIndex++;

							// insert terminating null character
							*pToken = '\0';
						}
					}
				}
				else
				{
					// the character is a separator - if we found our token then we are done reading it
					if(bFoundToken)
						bReadToken = true;
				}

				// update new source pointer if present
				if(ppNewSource)
					(*ppNewSource)++;

				// increment source pointer
				pSource++;
			}
			else
			{
				// we have reached the end of the string
				break;
			}
		}

		return bFoundToken;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// SplitTokenSeparated (16 bit version)
//
// Implemented by Blazej Stompel
//
// Unit test can be found in Foundation\Test\UnitTests
//
EASTDC_API bool SplitTokenSeparated(const char16_t* pSource, size_t nSourceLength, char16_t c, 
									char16_t* pToken, size_t nTokenLength, const char16_t** ppNewSource)
{
	// terminate the token (so it appears empty if we don't find anything)
	if(pToken && nTokenLength)
		*pToken = '\0';

	if(pSource)
	{
		// keep track of how many characters we have written to the token buffer
		size_t nTokenIndex = 0;

		// keep track whether we found the token and if we are done reading it
		bool bFoundToken = false;
		bool bReadToken  = false;

		// look for the separators
		for(size_t i = 0; i < nSourceLength; i++)
		{
			// get the character
			const char16_t cTemp(*pSource);

			// quit if we found the terminating null character
			if(cTemp != '\0')
			{
				// is the character not a separator ?
				if(cTemp != c)
				{
					// we have a token
					bFoundToken = true;

					// were we done reading the token ?
					if(bReadToken)
						return true;
					else
					{
						// add the character to the token
						if(pToken && (nTokenIndex + 1) < nTokenLength) // we need an extra character for terminating null
						{
							// add the character
							*pToken = cTemp;

							// increment the token pointer
							pToken++;

							// and index
							nTokenIndex++;

							// insert terminating null character
							*pToken = '\0';
						}
					}
				}
				else
				{
					// the character is a separator - if we found our token then we are done reading it
					if(bFoundToken)
						bReadToken = true;
				}

				// update new source pointer if present
				if(ppNewSource)
					(*ppNewSource)++;

				// increment source pointer
				pSource++;
			}
			else
			{
				// we have reached the end of the string
				break;
			}
		}

		return bFoundToken;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////////
// SplitTokenSeparated (32 bit version)
//
// Implemented by Blazej Stompel
//
// Unit test can be found in Foundation\Test\UnitTests
//
EASTDC_API bool SplitTokenSeparated(const char32_t* pSource, size_t nSourceLength, char32_t c, 
									char32_t* pToken, size_t nTokenLength, const char32_t** ppNewSource)
{
	// terminate the token (so it appears empty if we don't find anything)
	if(pToken && nTokenLength)
		*pToken = '\0';

	if(pSource)
	{
		// keep track of how many characters we have written to the token buffer
		size_t nTokenIndex = 0;

		// keep track whether we found the token and if we are done reading it
		bool bFoundToken = false;
		bool bReadToken  = false;

		// look for the separators
		for(size_t i = 0; i < nSourceLength; i++)
		{
			// get the character
			const char32_t cTemp(*pSource);

			// quit if we found the terminating null character
			if(cTemp != '\0')
			{
				// is the character not a separator ?
				if(cTemp != c)
				{
					// we have a token
					bFoundToken = true;

					// were we done reading the token ?
					if(bReadToken)
						return true;
					else
					{
						// add the character to the token
						if(pToken && (nTokenIndex + 1) < nTokenLength) // we need an extra character for terminating null
						{
							// add the character
							*pToken = cTemp;

							// increment the token pointer
							pToken++;

							// and index
							nTokenIndex++;

							// insert terminating null character
							*pToken = '\0';
						}
					}
				}
				else
				{
					// the character is a separator - if we found our token then we are done reading it
					if(bFoundToken)
						bReadToken = true;
				}

				// update new source pointer if present
				if(ppNewSource)
					(*ppNewSource)++;

				// increment source pointer
				pSource++;
			}
			else
			{
				// we have reached the end of the string
				break;
			}
		}

		return bFoundToken;
	}

	return false;
}

///////////////////////////////////////////////////////////////////////////////
// Boyer-Moore string search
//
// This is the "turbo" implementation defined at http://www-igm.univ-mlv.fr/~lecroq/string/node14.html#SECTION00140.
// Boyer-Moore is a very fast string search compared to most others, including
// those in the STL. However, you need to be searching a string of at least 100
// chars and have a search pattern of at least 3 characters for the speed to show,
// as Boyer-Moore has a startup precalculation that costs some cycles. 
// This startup precalculation is proportional to the size of your search pattern
// and the size of the alphabet in use. Thus, doing Boyer-Moore searches on the 
// entire Unicode alphabet is going to incur a fairly expensive precalculation cost.
//

// This is a private function used by BoyerMooreSearch.
// 
static void BoyerMooreBadCharacterCalc(const char* pPattern, int nPatternLength, 
									   int* pAlphabetBuffer, int nAlphabetBufferSize)
{
	int i;
	 
	for(i = 0; i < nAlphabetBufferSize; ++i)
		pAlphabetBuffer[i] = nPatternLength;

	for(i = 0; i < (nPatternLength - 1); ++i)
		pAlphabetBuffer[(int)pPattern[i]] = (nPatternLength - i) - 1;
}

// This is a private function used by BoyerMooreSearch.
// 
static void BoyerMooreGoodSuffixCalc(const char* pPattern, int nPatternLength, 
									 int* pPatternBuffer1, int* pPatternBuffer2)
{
	int i;
	int j = 0;
	int f = 0;
	int g = nPatternLength - 1;

	pPatternBuffer2[nPatternLength - 1] = nPatternLength;

	for(i = nPatternLength - 2; i >= 0; --i)
	{
		if((i > g) && pPatternBuffer2[((i + nPatternLength) - 1) - f] < (i - g))
			pPatternBuffer2[i] = pPatternBuffer2[((i + nPatternLength) - 1) - f];
		else 
		{
			if(i < g)
				g = i;

			f = i;

			while((g >= 0) && (pPattern[g] == pPattern[((g + nPatternLength) - 1) - f]))
				--g;

			pPatternBuffer2[i] = f - g;
		}
	}

	for(i = 0; i < nPatternLength; ++i)
		pPatternBuffer1[i] = nPatternLength;

	for(i = nPatternLength - 1; i >= -1; --i)
	{
		if((i == -1) || (pPatternBuffer2[i] == (i + 1)))
		{
			for(; j < (nPatternLength - 1) - i; ++j)
			{
				if(pPatternBuffer1[j] == nPatternLength)
					pPatternBuffer1[j] = (nPatternLength - 1) - i;
			}
		}
	}

	for(i = 0; i <= nPatternLength - 2; ++i)
		pPatternBuffer1[(nPatternLength - 1) - pPatternBuffer2[i]] = (nPatternLength - 1) - i;
}

// Argument specification.
//
// patternBuffer1 is a user-supplied buffer and must be at least as long as the search pattern.
// patternBuffer2 is a user-supplied buffer and must be at least as long as the search pattern.
// alphabetBuffer is a user-supplied buffer and must be at least as long as the highest character value used in the searched string and search pattern.
//
EASTDC_API int BoyerMooreSearch(const char* pPattern, int nPatternLength, const char* pSearchString, int nSearchStringLength, 
								int* pPatternBuffer1, int* pPatternBuffer2, int* pAlphabetBuffer, int nAlphabetBufferSize)
{
	// Do precalculations
	BoyerMooreGoodSuffixCalc(pPattern, nPatternLength, pPatternBuffer1, pPatternBuffer2);
	BoyerMooreBadCharacterCalc(pPattern, nPatternLength, pAlphabetBuffer, nAlphabetBufferSize);

	// Do search
	for(int j = 0, shift = nPatternLength, u = 0; j <= (nSearchStringLength - nPatternLength); j += shift)
	{
		int i = nPatternLength - 1;

		while((i >= 0) && (pPattern[i] == pSearchString[i + j]))
		{
			--i;

			if((u != 0) && (i == (nPatternLength - 1) - shift))
				i -= u;
		}

		if(i < 0)
		{
			return j;

			// Only used if we were iterating multiple found items:
			//shift = pPatternBuffer1[0];
			//u     = nPatternLength - shift;
		}
		else
		{
			const int v          = nPatternLength - 1 - i;
			const int turboShift = u - v;
			const int bcShift    = pAlphabetBuffer[(int)pSearchString[i + j]] - nPatternLength + 1 + i;
			shift                = EATEXTUTIL_MAX(turboShift, bcShift);
			shift                = EATEXTUTIL_MAX(shift, pPatternBuffer1[i]);

			if(shift == pPatternBuffer1[i])
				u = EATEXTUTIL_MIN(nPatternLength - shift, v);
			else
			{
				if(turboShift < bcShift)
					shift = EATEXTUTIL_MAX(shift, u + 1);
				u = 0;
			}
		}
	}

	return nPatternLength;
}

#undef EATEXTUTIL_MIN
#undef EATEXTUTIL_MAX

} // namespace StdC
} // namespace EA


//
//  SprintfLocal.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"

#include <EAStdC/internal/Config.h>
#include <EAStdC/internal/SprintfCore.h>
#include <EAStdC/EAString.h>
#include <eathread/eathread_storage.h>
#include <string.h>


namespace EA
{
namespace StdC
{
namespace SprintfLocal
{

/////////////// Writers ///////////////

int StringWriter8(const char8_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext8, WriteFunctionState /*wfs*/)
{
    using namespace SprintfLocal;

    SnprintfContext8* const pSnprintfContext8 = (SnprintfContext8*)pContext8;

    if(nCount && !pSnprintfContext8->mbMaxCountReached) // If there is anything to write and if we haven't already exhausted the limit for this context...
    {
        if(nCount > (pSnprintfContext8->mnMaxCount - pSnprintfContext8->mnCount)) // If nCount results in an exhausting of the limit...
        {
            pSnprintfContext8->mbMaxCountReached = true; // Note that it is possible due to non-breakable multi-byte sequences that mnCount will be < mnMaxCount.

            // We must check for (UTF8) MBCS sequences here. We cannot write a
            // partial multi-byte sequence, but can only write a contiguous sequence.
            const size_t nRoom = pSnprintfContext8->mnMaxCount - pSnprintfContext8->mnCount;
            size_t i = 0;

            while (i < nCount)
            {
                size_t nClusterSize;

                if((uint8_t)pData[i] < 0xc2)
                    nClusterSize = 1;
                else if((uint8_t)pData[i] < 0xe0)
                    nClusterSize = 2;
                else if((uint8_t)pData[i] < 0xf0)
                    nClusterSize = 3;
                else
                    break; // Unknown size. Fail the cluster.

                if (i + nClusterSize > nRoom)
                    break; // Out of room in our destination buffer.

                i += nClusterSize;
            }

            nCount = i;
        }

        memcpy(pSnprintfContext8->mpDestination + pSnprintfContext8->mnCount, pData, nCount * sizeof(*pData));
        pSnprintfContext8->mnCount += nCount;

        return (int)(unsigned)nCount;
    }

    return 0;
}

int StringWriter16(const char16_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext16, WriteFunctionState /*wfs*/)
{
    using namespace SprintfLocal;

    SnprintfContext16* const pSnprintfContext16 = (SnprintfContext16*)pContext16;

    if(nCount > (pSnprintfContext16->mnMaxCount - pSnprintfContext16->mnCount))  // If nCount results in an exhausting of the limit...
        nCount = pSnprintfContext16->mnMaxCount - pSnprintfContext16->mnCount;

    memcpy(pSnprintfContext16->mpDestination + pSnprintfContext16->mnCount, pData, nCount * sizeof(char16_t));
    pSnprintfContext16->mnCount += nCount;

    return (int)(unsigned)nCount;
}

int StringWriter32(const char32_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext32, WriteFunctionState /*wfs*/)
{
    using namespace SprintfLocal;

    SnprintfContext32* const pSnprintfContext32 = (SnprintfContext32*)pContext32;

    if(nCount > (pSnprintfContext32->mnMaxCount - pSnprintfContext32->mnCount))  // If nCount results in an exhausting of the limit...
        nCount = pSnprintfContext32->mnMaxCount - pSnprintfContext32->mnCount;

    memcpy(pSnprintfContext32->mpDestination + pSnprintfContext32->mnCount, pData, nCount * sizeof(char32_t));
    pSnprintfContext32->mnCount += nCount;

    return (int)(unsigned)nCount;
}

int FILEWriter8(const char8_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext8, WriteFunctionState /*wfs*/)
{
    FILE* const pFile = (FILE*)pContext8;
    const size_t nResult = fwrite(pData, sizeof(char8_t), nCount, pFile); // It's OK if nCount == 0.
    if(nResult == nCount)
        return (int)(unsigned)nResult;
    return -1;
}

int FILEWriter16(const char16_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext16, WriteFunctionState /*wfs*/)
{
    FILE* const pFile = (FILE*)pContext16;
    const size_t nResult = fwrite(pData, sizeof(char16_t), nCount, pFile); // It's OK if nCount == 0.
    if(nResult == nCount)
        return (int)(unsigned)nResult;
    return -1;
}

int FILEWriter32(const char32_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT pContext32, WriteFunctionState /*wfs*/)
{
    FILE* const pFile = (FILE*)pContext32;
    const size_t nResult = fwrite(pData, sizeof(char32_t), nCount, pFile); // It's OK if nCount == 0.
    if(nResult == nCount)
        return (int)(unsigned)nResult;
    return -1;
}


/////////////// Platform log ///////////////

struct WriteInfo8
{
    char8_t mBuffer[512];
    size_t  mPosition;

    WriteInfo8() { mBuffer[0] = 0; mPosition = 0; }
};

struct WriteInfo8Key
{
    EAThreadLocalStorageData mTLSData;
    int                      mbInitialized;
};

static WriteInfo8Key sWriteInfo8Key;


// Per-thread line buffer for PlatformLogWriter; the key is made on first use.
static WriteInfo8* GetWriteInfo8(bool bCreate)
{
    if(!sWriteInfo8Key.mbInitialized)
    {
        sWriteInfo8Key.mTLSData.mResult = pthread_key_create(&sWriteInfo8Key.mTLSData.mKey, NULL);
        sWriteInfo8Key.mbInitialized = 1;
        __sync_synchronize();
    }

    if(sWriteInfo8Key.mTLSData.mResult != 0)
        return NULL;

    WriteInfo8* pWriteInfo = (WriteInfo8*)pthread_getspecific(sWriteInfo8Key.mTLSData.mKey);

    if(!pWriteInfo && bCreate)
    {
        pWriteInfo = new WriteInfo8;
        pthread_setspecific(sWriteInfo8Key.mTLSData.mKey, pWriteInfo);
    }

    return pWriteInfo;
}


///////////////////////////////////////////////////////////////////////////////
// PlatformLogWriter
//
int PlatformLogWriter(const char8_t* EA_RESTRICT pData, size_t nCount, void* EA_RESTRICT /*pContext8*/, WriteFunctionState /*wfs*/)
{
    const size_t kBufferSizeActual = 512 - 1; // -1 because we need to save space for a terminating 0 char.
    WriteInfo8* const pWriteInfo = GetWriteInfo8(true);

    if(!pWriteInfo)
    {
        char8_t buffer[512];
        const size_t n = (nCount < kBufferSizeActual) ? nCount : kBufferSizeActual;

        memcpy(buffer, pData, n);
        buffer[n] = 0;

        return (int)nCount;
    }

    for(size_t i = 0; i < nCount; i++)
    {
        pWriteInfo->mBuffer[pWriteInfo->mPosition] = pData[i];

        if((pData[i] == '\n') || (pWriteInfo->mPosition == kBufferSizeActual)) // If the user is requesting a newline or if we have exhausted the most we can write in a single line...
        {
            if(pWriteInfo->mPosition == kBufferSizeActual)
                pWriteInfo->mPosition++;

            if(pWriteInfo->mPosition < 512)
            {
                pWriteInfo->mBuffer[pWriteInfo->mPosition] = 0;
                pWriteInfo->mPosition  = 0;
                pWriteInfo->mBuffer[0] = 0;
            }
        }
        else
            pWriteInfo->mPosition++;
    }

    return (int)nCount;
}


///////////////////////////////////////////////////////////////////////////////
// EASprintfInit
//
void EASprintfInit()
{
    GetWriteInfo8(false);
}


///////////////////////////////////////////////////////////////////////////////
// EASprintfShutdown
//
void EASprintfShutdown()
{
    if(sWriteInfo8Key.mbInitialized && (sWriteInfo8Key.mTLSData.mResult == 0))
        pthread_key_delete(sWriteInfo8Key.mTLSData.mKey);
}

/////////////// Format parsing ///////////////

const char8_t* ReadFormat8(const char8_t* EA_RESTRICT pFormat, SprintfLocal::FormatData* EA_RESTRICT pFormatData, va_list* EA_RESTRICT pArguments)
{
    using namespace SprintfLocal;

    const char8_t*   pFormatCurrent = pFormat;
    Alignment      alignmentNonZeroFill = kAlignmentLeft; // We have a chicken and egg problem in that the zero-fill alignment may or may not be ignored. So we save the value here for what the alignment would be if zero-fill needs to be ignored.
    FormatData     fd;
    char8_t          c;

    // Check for "%%". This is a quick test for early exit.
    if((c = *++pFormatCurrent) == '%')    // If the user specified "%%"...
    {
        fd.mnType = '%';
        *pFormatData = fd;    // pFormatData->mnType = '%'; Consider instead using just this line of code.
        return pFormatCurrent + 1;
    }

    // Check for flags field
    for(; ; (c = *++pFormatCurrent)) // Check for one or more flags ('-', '+', ' ', '#', or '0')
    {
        switch(c)
        {
            case '-': // '-' controls alignment, not the +/- sign before numbers.
                fd.mAlignment = kAlignmentLeft;
                break;

            case '+':
                fd.mSign = kSignMinusPlus;
                break;

            case ' ':    // The C99 language states (7.19.6.1.6): "If the space and + flags both appear, the space flag is ignored."
                if(fd.mSign != kSignMinusPlus)
                   fd.mSign  = kSignSpace;
                break;

            case '#':    // The C99 standard states (7.19.6.1.6): The result is converted to an "alternative form."
                fd.mbAlternativeForm = true; 
                break;

            case '\'':   // Non-standard but common extension. e.g. http://developer.apple.com/library/mac/#documentation/Darwin/Reference/ManPages/man3/printf.3.html
                fd.mbDisplayThousands = true;
                break;

            case '0':    // The C99 standard states (7.19.6.1.6): If the 0 and - flags both appear, the 0 flag is ignored. For d, i, o, u, x, and X conversions, if a precision is specified, the 0 flag is ignored. For other conversions, the behavior is undefined.
                if(fd.mAlignment != kAlignmentLeft)     // Note that '0' is a flag (which can appear in any order) and not part of the number. This is a common misconception.
                {
                    if(fd.mAlignment != kAlignmentZeroFill) // The C99 standard says that for string fields, 0 fill means space fill.
                        alignmentNonZeroFill = fd.mAlignment;
                    fd.mAlignment  = kAlignmentZeroFill;
                }
                break;

            default:
                goto EndFlagCheck; // C/C++ unfortunately don't provide an efficient mechanism to break from multiple loops other than 'goto'. We could avoid the goto with alternative logic, but that would be less efficient.
        }
    }
    EndFlagCheck:

    // Check for width field. 
    // The C99 standard states (7.19.6.1.5): A field width, or precision, or both, may be 
    // indicated by an asterisk. In this case, an int argument supplies the field width or 
    // precision. The arguments specifying field width, or precision, or both, shall appear 
    // (in that order) before the argument (if any) to be converted. A negative field 
    // width argument is taken as a - flag followed by a positive field width. 
    // A negative precision argument is taken as if the precision were omitted.
    if(c == '*')
    {
        fd.mnWidth = va_arg(*pArguments, int);
        if(fd.mnWidth < 0)
        {
            fd.mAlignment = kAlignmentLeft; // Pretend that a '-' flag was applied, as specified by the standard.
            fd.mnWidth    = -fd.mnWidth;
        }
        c = *++pFormatCurrent;
    }
    else
    {
        // Read the width numerical value. We don't do error checking here as it 
        // would incur a performance penalty that just isn't worth it to us.
        while(((unsigned)(c - '0')) < 10)    // Don't call isdigit() here because that might cause a data cache miss.
        {
            fd.mnWidth = (int)((fd.mnWidth * 10) + (c - '0')); // Consider if there is any way to make this loop more 
            c = *++pFormatCurrent;                             // efficient by reducing multiplies, etc.
        }
    }

    if(fd.mnWidth > kMaxWidth)
    {
        // Note that we leave fd.mnType as zero, indicating an error.
        *pFormatData = fd; // pFormatData->mnType = 0; Consider instead using just this line of code.
        return pFormatCurrent + 1;
    }

    // Check for precision field.
    // An optional precision that gives the minimum number of digits to appear for the 
    // d, i, o, u, x, and X conversions, the number of digits to appear after the decimal-point
    // character for a, A, e, E, f, and F conversions, the maximum number of significant
    // digits for the g and G conversions, or the maximum number of bytes to be written for
    // s conversions. The precision takes the form of a period (.) followed either by an
    // asterisk * (described later) or by an optional decimal integer; if only the period 
    // is specified, the precision is taken as zero. If a precision appears with any other
    // conversion specifier, the behavior is undefined.
    if(c == (char8_t)pFormatData->mDecimalPoint) // If precision is specified...
    {
        if((c = *++pFormatCurrent) == '*') // If the precision is set as a value passed in as an argument...
        {
            fd.mnPrecision = va_arg(*pArguments, int);
            if(fd.mnPrecision < 0)
                fd.mnPrecision = 0;
            c = *++pFormatCurrent;
        }
        else
        {
            fd.mnPrecision = 0;
            while(((unsigned)(c - '0')) < 10) // Don't call isdigit() here because that might cause a data cache miss.
            {
                // Consider doing error checking 
                fd.mnPrecision = (int)((fd.mnPrecision * 10) + (c - '0'));
                c = *++pFormatCurrent;
            }
        }
    }

    // Check for length modifier field. C99 standard section 7.19.6.1.7.
    // We support the following modifiers, which include non-standard integer size-specific modifiers.
    //     hh, h, l, ll, I8, I16, I32, I64, I128
    bool bModifierPresent = true; // True until proven false below.

    switch(c)
    {
        case 'h':
            if(pFormatCurrent[1] == 'h') // If the user specified %hh ...
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a signed char or unsigned char argument (the argument will have been promoted according to the integer promotions, but its value shall be converted to signed char or unsigned char before printing); or that a following n conversion specifier applies to a pointer to a signed char argument.
                fd.mModifier = kModifierChar;
                c = *++pFormatCurrent;
            }
            else // Else the user specified just %h
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a short int or unsigned short int argument (the argument will have been promoted according to the integer promotions, but its value shall be converted to short int or unsigned short int before printing); or that a following n conversion specifier applies to a pointer to a short int argument.
                fd.mModifier = kModifierShort;
            }
            break;

        case 'l': // Check for ell (not one).
            if(pFormatCurrent[1] == 'l') // If the user specified %ll ...
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a long long int or unsigned long long int argument; or that a following n conversion specifier applies to a pointer to a long long int argument.
                fd.mModifier = kModifierLongLong;
                c = *++pFormatCurrent;
            }
            else // Else the user specified just %l
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a long int or unsigned long int argument; that a following n conversion specifier applies to a pointer to a long int argument; that a following c conversion specifier applies to a wint_t argument; that a following s conversion specifier applies to a pointer to a wchar_t argument; or has no effect on a following a, A, e, E, f, F, g, or G conversion specifier.
                fd.mModifier = kModifierLong;
            }
            break;

        case 'q': 
            // BSD-based OS's use %q to indicate "quad int", which is the same as "long long". We need to support it because iPhone's C99 headers define PRId64 as "qd". 
            fd.mModifier = kModifierLongLong;
            break;

        case 'j':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to an intmax_t or uintmax_t argument; or that a following n conversion specifier applies to a pointer to an intmax_t argument.
            fd.mModifier = kModifierMax_t;
            break;

        case 'z':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a size_t or the corresponding signed integer type argument; or that a following n conversion specifier applies to a pointer to a signed integer type corresponding to size_t argument.
            fd.mModifier = kModifierSize_t;
            break;

        case 't':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a ptrdiff_t or the corresponding unsigned integer type argument; or that a following n conversion specifier applies to a pointer to a ptrdiff_t argument.
            fd.mModifier = kModifierPtrdiff_t;
            break;

        case 'L':
            // Specifies that a following a, A, e, E, f, F, g, or G conversion specifier applies to a long double argument.
            fd.mModifier = kModifierLongDouble;
            break;

        case 'I':
            if(pFormatCurrent[1] == '8') // If the user specified %I8 ...
            {
                fd.mModifier = kModifierInt8;
                c = *++pFormatCurrent; // Account for the '8' part of I8. We'll account for the 'I' part below for all formats.
            }
            else if((pFormatCurrent[1] == '1') && (pFormatCurrent[2] == '6'))
            {
                fd.mModifier = kModifierInt16;                    
                c = *(pFormatCurrent += 2);
            }
            else if((pFormatCurrent[1] == '3') && (pFormatCurrent[2] == '2'))
            {
                fd.mModifier = kModifierInt32;                    
                c = *(pFormatCurrent += 2);
            }
            else if((pFormatCurrent[1] == '6') && (pFormatCurrent[2] == '4'))
            {
                fd.mModifier = kModifierInt64;                    
                c = *(pFormatCurrent += 2); // Account for the '64' part of I64. We'll account for the 'I' part below for all formats.
            }
            else if((pFormatCurrent[1] == '1') && (pFormatCurrent[2] == '2') && (pFormatCurrent[3] == '8'))
            {
                fd.mModifier = kModifierInt128;                    
                c = *(pFormatCurrent += 3);
            }
            else // Else the specified modifier was invalid.
            {
                // Note that we leave fd.mnType as zero, indicating an error.
                *pFormatData = fd; // pFormatData->mnType = kFormatError; // Consider instead using just this line of code.
                return pFormatCurrent + 1;
            }
            break;

        default:
            bModifierPresent = false;
    }

    if(bModifierPresent)
        c = *++pFormatCurrent; // Move the pointer past the format (e.g. the 'f' in "%3.1f")

    // Read the conversion type. This must be present.
    fd.mnType = (int)c;

    switch(c)
    {
        case 'b': // unsigned binary. This is a convenient extension that we add.
        case 'd': // signed
        case 'i': // signed
        case 'u': // unsigned
        case 'o': // unsigned
        case 'x': // unsigned
        case 'X': // unsigned
            if(fd.mnPrecision == kNoPrecision)
                fd.mnPrecision = 1;
            else if(fd.mAlignment == kAlignmentZeroFill)
                fd.mAlignment = kAlignmentRight;
            break;

        case 'g':
        case 'G':
            if(fd.mnPrecision == 0) // For %g, if the precision is zero, it is taken as 1.
               fd.mnPrecision = 1;
            // fall through
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'a':  // See the C99 standard, section 7.19.6.1.8, for details on 'a' formatting.
        case 'A':
            if(fd.mnPrecision == kNoPrecision)
               fd.mnPrecision = 6;    // The C99 standard explicitly states that this defaults to 6.
            break;

        case 'p':
            if(sizeof(void*) == 2)
                fd.mModifier = kModifierInt16;
            else if(sizeof(void*) == 4)
                fd.mModifier = kModifierInt32;
            else
                fd.mModifier = kModifierInt64;
            fd.mnPrecision = sizeof(void*) / 4;  // This is 8 for a 32 bit pointer, 16 for a 64 bit pointer.
            fd.mnType      = 'x';

            // For the "alternative form" of x (or X) conversion, a nonzero result has 0x (or 0X) prefixed to it.
            // So if the user uses %#p, then the user gets something like 0x12345678, whereas otherwise the 
            // user gets just 12345678.

            break;

        case 'c': // We accept %hc, %c, %lc, %I8c, %I16c, %I32c (regular, regular, wide, char, char16_t, char32_t)
        case 'C': // We accept %hC, %C, %lC, %I8C, %I16C, %I32C (regular, wide,    wide, char, char16_t, char32_t)
        case 's': // We accept %hs, %s, %ls, %I8s, %I16s, %I32s (regular, regular, wide, char, char16_t, char32_t)
        case 'S': // We accept %hS, %S, %lS, %I8s, %I16s, %I32s (regular, wide,    wide, char, char16_t, char32_t)
            // If the user specified zero-fill above, then it is a mistake and we 
            // need to use spaces instead. So we restore the fallback alignment.
            if(fd.mAlignment == kAlignmentZeroFill)
                fd.mAlignment = alignmentNonZeroFill;

            // Microsoft's library goes against the standard: %s is 
            // interpreted to mean char string but instead is interpreted 
            // to be either char or wchar_t depending on what the output
            // text format is. This is non-standard but has the convenience
            // of allowing users to migrate between char and wchar_t usage
            // more easily. So we allow EASPRINTF_MS_STYLE_S_FORMAT to control this.
            if(fd.mModifier == kModifierShort)
                fd.mModifier = kModifierChar;
            else if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierNone) // If the user hasn't already specified, for example %I16.
            {
                #if EASPRINTF_MS_STYLE_S_FORMAT
                    if((c == 's') || (c == 'c'))
                        fd.mModifier = (sizeof(*pFormat) == sizeof(char)) ? kModifierChar : kModifierWChar;

                    else
                        fd.mModifier = (sizeof(*pFormat) == sizeof(char)) ? kModifierWChar : kModifierChar;
                #else
                    if((c == 's') || (c == 'c'))
                        fd.mModifier = kModifierChar;
                    else
                        fd.mModifier = kModifierWChar;
                #endif
            }
            //else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            //{
            //    EA_FAIL_MSG("Printf: Invalid %s modifier");
            //}
            break;

        case 'n':
            // The argument shall be a pointer to signed integer into which is written the 
            // number of characters written to the output stream so far by this call to printf. 
            // No argument is converted, but one is consumed. If the conversion specification 
            // includes any flags, a field width, or a precision, the behavior is undefined.

            // We don't really have anything to do here, as this function is merely reading
            // the format and not acting on it. The caller will act on this appropriately.
            break;
    }

    // If the field width is too long and it's not a string field...
    if((fd.mnPrecision > kMaxPrecision) && (fd.mnPrecision != kNoPrecision) && ((fd.mnType != 's') && (fd.mnType != 'S')))
        fd.mnType = kFormatError;

    // Note that at his point we haven't read the argument corresponding to the formatted value. 
    // We save this for the parent function, as otherwise we'd need some kind of union here to
    // hold all value types.
    *pFormatData = fd;
    return pFormatCurrent + 1;
}

char8_t* WriteLong8(const SprintfLocal::FormatData& fd, long lValue, char8_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    unsigned long       ulValue = (unsigned long)lValue;
    unsigned int  nBase;
    unsigned int  nShift = 0;
    unsigned int  nAnd = 0;
    Sign          sign = kSignNone;
    char8_t*        pCurrent = pBufferEnd;
    int           nDigitCount = 0;
    int           nDigitCountSum = fd.mnPrecision;
    bool          bNegative = false;

    *--pCurrent = 0;

    if((lValue > 0) || (fd.mnPrecision > 0) || fd.mbAlternativeForm)
    {
        // Do initial setup. 
        switch(fd.mnType)
        {
            case 'b': // Binary (this is non-standard, though many would like it to be so)
                nBase  = 2;
                nShift = 0x01;
                nAnd   = 0x01;
                break;

            case 'o': // Octal
                nBase  = 8;
                nShift = 0x03;
                nAnd   = 0x07;
                break;

            case 'd': // Decimal (signed)
            case 'i': // i and d are defined by the standard to be the same.
            default:
                nBase = 10;
                sign  = fd.mSign;
                if(lValue < 0)
                {
                    ulValue   = (unsigned long)-lValue;
                    bNegative = true;
                }
                break;

            case 'u': // Decimal (unsigned)
                nBase = 10;
                break;

            case 'x': // Hexidecimal
            case 'X':
                nBase  = 16;
                nShift = 0x04;
                nAnd   = 0x0f;
                break;
        }

        // Write the individual digits.
        // To do: Use the optimization in EAString.cpp's X64toaCommon10 function 
        // to significantly improve writing base 10 strings. 
        // Optimization: Replace the % and / below with >> and & for cases where
        // we can do this (i.e. nBase = even power of two).
        do
        {
            int nDigit;

            if(nBase == 10)
            {
                nDigit = (int)(ulValue % nBase);
                ulValue /= nBase;
            }
            else // Else take faster pathway.
            {
                nDigit = (int)(ulValue & nAnd);
                ulValue >>= nShift;
            }

            if(nDigit < 10)
                nDigit = '0' + nDigit;
            else
            {
                nDigit -= 10;
                if(fd.mnType == 'x')
                    nDigit = 'a' + nDigit;
                else
                    nDigit = 'A' + nDigit;
            }

            *--pCurrent = (char8_t)nDigit;
            ++nDigitCount;

            if((nBase == 10) && (fd.mbDisplayThousands) && (ulValue > 0) && (((nDigitCount + 1) % 4) == 0))
            {
                *--pCurrent = (char8_t)fd.mThousandsSeparator;
                ++nDigitCount; // Even though the thousands separator isn't strictly a digit, it counts towards the space used by the number, which is what matters here.
            }
        } while(ulValue > 0);

        // For octal mode, the standard specifies that when 'alternative form' is enabled, 
        // the number is prefixed with a zero. This is like how the C language interprets 
        // integers that begin with zero as octal. 
        if((nBase == 8) && fd.mbAlternativeForm && (*pCurrent != (char8_t)'0'))
        {
            *--pCurrent = (char8_t)'0';
            ++nDigitCount;
        }

        // Calculate any leading zeroes required by the 'zero fill' alignment option.
        if(fd.mAlignment == kAlignmentZeroFill) // If we are to precede the number with zeroes...
        {
            if(bNegative || (sign != kSignNone))
                nDigitCountSum = fd.mnWidth - 1; // Take into account the leading sign that we'll need to write.
            else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
                nDigitCountSum = fd.mnWidth - 2; // Take into account the leading "0x" that we'll need to write.
            else
                nDigitCountSum = fd.mnWidth;
        }

        // Write in any leading zeroes as required by the precision specifier(or the zero fill alignment option). 
        while(nDigitCount < nDigitCountSum)
        {
            *--pCurrent = (char8_t)'0';
            ++nDigitCount;
        }

        // Potentially add the sign prefix, which might be either nothing, '-', '+', or ' '.
        if(nBase == 10) // Signs can only apply to decimal types.
        {
            if((fd.mnType == 'd') || (fd.mnType == 'i')) // The standard seems to say that only signed decimal types can have signs.
            {
                if(bNegative)
                    *--pCurrent = (char8_t)'-';
                else if(fd.mSign == kSignMinusPlus)
                    *--pCurrent = (char8_t)'+';
                else if(fd.mSign == kSignSpace)
                    *--pCurrent = (char8_t)' ';
            }
        }
        else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
        {
            // Add the leading 0x, 0X, 0b, or 0B (for our binary extension).
            *--pCurrent = (char8_t)fd.mnType;
            *--pCurrent = (char8_t)'0';
        }
    }

    return pCurrent;
}

char8_t* WriteLongLong8(const SprintfLocal::FormatData& fd, long long lValue, char8_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    unsigned long long       ulValue = (unsigned long long)lValue;
    unsigned int  nBase;
    unsigned int  nShift = 0;
    unsigned int  nAnd = 0;
    Sign          sign = kSignNone;
    char8_t*        pCurrent = pBufferEnd;
    int           nDigitCount = 0;
    int           nDigitCountSum = fd.mnPrecision;
    bool          bNegative = false;

    *--pCurrent = 0;

    if((lValue > 0) || (fd.mnPrecision > 0) || fd.mbAlternativeForm)
    {
        // Do initial setup. 
        switch(fd.mnType)
        {
            case 'b': // Binary (this is non-standard, though many would like it to be so)
                nBase  = 2;
                nShift = 0x01;
                nAnd   = 0x01;
                break;

            case 'o': // Octal
                nBase  = 8;
                nShift = 0x03;
                nAnd   = 0x07;
                break;

            case 'd': // Decimal (signed)
            case 'i': // i and d are defined by the standard to be the same.
            default:
                nBase = 10;
                sign  = fd.mSign;
                if(lValue < 0)
                {
                    ulValue   = (unsigned long long)-lValue;
                    bNegative = true;
                }
                break;

            case 'u': // Decimal (unsigned)
                nBase = 10;
                break;

            case 'x': // Hexidecimal
            case 'X':
                nBase  = 16;
                nShift = 0x04;
                nAnd   = 0x0f;
                break;
        }

        // Write the individual digits.
        // To do: Use the optimization in EAString.cpp's X64toaCommon10 function 
        // to significantly improve writing base 10 strings. 
        // Optimization: Replace the % and / below with >> and & for cases where
        // we can do this (i.e. nBase = even power of two).
        do
        {
            int nDigit;

            if(nBase == 10)
            {
                nDigit = (int)(ulValue % nBase);
                ulValue /= nBase;
            }
            else // Else take faster pathway.
            {
                nDigit = (int)(ulValue & nAnd);
                ulValue >>= nShift;
            }

            if(nDigit < 10)
                nDigit = '0' + nDigit;
            else
            {
                nDigit -= 10;
                if(fd.mnType == 'x')
                    nDigit = 'a' + nDigit;
                else
                    nDigit = 'A' + nDigit;
            }

            *--pCurrent = (char8_t)nDigit;
            ++nDigitCount;

            if((nBase == 10) && (fd.mbDisplayThousands) && (ulValue > 0) && (((nDigitCount + 1) % 4) == 0))
            {
                *--pCurrent = (char8_t)fd.mThousandsSeparator;
                ++nDigitCount; // Even though the thousands separator isn't strictly a digit, it counts towards the space used by the number, which is what matters here.
            }
        } while(ulValue > 0);

        // For octal mode, the standard specifies that when 'alternative form' is enabled, 
        // the number is prefixed with a zero. This is like how the C language interprets 
        // integers that begin with zero as octal. 
        if((nBase == 8) && fd.mbAlternativeForm && (*pCurrent != (char8_t)'0'))
        {
            *--pCurrent = (char8_t)'0';
            ++nDigitCount;
        }

        // Calculate any leading zeroes required by the 'zero fill' alignment option.
        if(fd.mAlignment == kAlignmentZeroFill) // If we are to precede the number with zeroes...
        {
            if(bNegative || (sign != kSignNone))
                nDigitCountSum = fd.mnWidth - 1; // Take into account the leading sign that we'll need to write.
            else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
                nDigitCountSum = fd.mnWidth - 2; // Take into account the leading "0x" that we'll need to write.
            else
                nDigitCountSum = fd.mnWidth;
        }

        // Write in any leading zeroes as required by the precision specifier(or the zero fill alignment option). 
        while(nDigitCount < nDigitCountSum)
        {
            *--pCurrent = (char8_t)'0';
            ++nDigitCount;
        }

        // Potentially add the sign prefix, which might be either nothing, '-', '+', or ' '.
        if(nBase == 10) // Signs can only apply to decimal types.
        {
            if((fd.mnType == 'd') || (fd.mnType == 'i')) // The standard seems to say that only signed decimal types can have signs.
            {
                if(bNegative)
                    *--pCurrent = (char8_t)'-';
                else if(fd.mSign == kSignMinusPlus)
                    *--pCurrent = (char8_t)'+';
                else if(fd.mSign == kSignSpace)
                    *--pCurrent = (char8_t)' ';
            }
        }
        else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
        {
            // Add the leading 0x, 0X, 0b, or 0B (for our binary extension).
            *--pCurrent = (char8_t)fd.mnType;
            *--pCurrent = (char8_t)'0';
        }
    }

    return pCurrent;
}

char8_t* WriteDouble8(const SprintfLocal::FormatData& fd, double dValue, char8_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    // Check for nan or inf strings.
    if(IsNaN(dValue))
    {
        *--pBufferEnd = 0;
        if(fd.mnType >= 'a') // If type is f, e, g, a, and not F, E, G, A.
        {
            *--pBufferEnd = 'n';
            *--pBufferEnd = 'a';
            *--pBufferEnd = 'n';
        }
        else
        {
            *--pBufferEnd = 'N';
            *--pBufferEnd = 'A';
            *--pBufferEnd = 'N';
        }
        if(IsNeg(dValue))
            *--pBufferEnd = '-';
        return pBufferEnd;
    }
    else if(IsInf(dValue))
    {
        *--pBufferEnd = 0;
        if(fd.mnType >= 'a') // If type is f, e, g, a, and not F, E, G, A.
        {
            *--pBufferEnd = 'f';
            *--pBufferEnd = 'n';
            *--pBufferEnd = 'i';
        }
        else
        {
            *--pBufferEnd = 'F';
            *--pBufferEnd = 'N';
            *--pBufferEnd = 'I';
        }
        if(IsNeg(dValue))
            *--pBufferEnd = '-';
        return pBufferEnd;
    }

    // Regular processing.
    int       nType = fd.mnType;
    int       nPrecision = fd.mnPrecision;
    bool      bStripTrailingZeroes = false;      // If true, then don't write useless trailing zeroes, a with the three at the end of: "1.23000"
    bool      bStripPointlessDecimal = false;    // If true, then don't write a decimal point that has no digits after it, as with: "13."
    char8_t*    pResult = NULL;

    *--pBufferEnd = 0;

    if (nPrecision <= kConversionBufferSize) // If there is enough space for the data...
    {
        int      nDecimalPoint, nSign, nExponent;
        char8_t    pBufferCvt[kFcvtBufMaxSize]; pBufferCvt[0] = 0;
        int      nBufferLength;
        char8_t*   pCurrent = pBufferEnd;

        switch(nType)
        {
            default :
            case 'g':
            case 'G':
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted in
                // style f or e (or in style F or E in the case of a G conversion specifier), with
                // the precision specifying the number of significant digits. If the precision is
                // zero, it is taken as 1. The style used depends on the value converted; style e
                // (or E) is used only if the exponent resulting from such a conversion is less
                // than -4 or greater than or equal to the precision. Trailing zeros are removed
                // from the fractional portion of the result unless the # flag is specified; a
                // decimal-point character appears only if it is followed by a digit.
                // 
                // A double argument representing an infinity or NaN is converted in the style
                // of an f or F conversion specifier.

                // %g differs from %e how we pass nPrecision to EcvtBuf.
                EcvtBuf(dValue, nPrecision, &nDecimalPoint, &nSign, pBufferCvt);
                nExponent = nDecimalPoint - 1; // Exponent can be a positive, zero, or negative value.

                if(!fd.mbAlternativeForm)
                    bStripTrailingZeroes = true;
                bStripPointlessDecimal = true;

                if(!((nExponent < -4) || (nExponent >= nPrecision)))
                {
                    if(!true)
                    {
                        if(nExponent >= 0) // If there are any digits to the left of the decimal...
                            nPrecision -= (nExponent + 1);
                    }
                    goto FType;
                }

                if(nType == 'g')
                    nType = 'e';
                else
                    nType = 'E';
                goto EContinuation;
            } // case g:

            case 'e':
            case 'E':
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted in the
                // style [-]d.ddd edd, where there is one digit (which is nonzero if the
                // argument is nonzero) before the decimal-point character and the number of
                // digits after it is equal to the precision; if the precision is missing, it is 
                // taken as 6; if the precision is zero and the # flag is not specified, no decimal-point
                // character appears. The value is rounded to the appropriate number of digits.
                // The E conversion specifier produces a number with E instead of e
                // introducing the exponent. The exponent always contains at least two digits,
                // and only as many more digits as necessary to represent the exponent. If the
                // value is zero, the exponent is zero.
                // 
                // A double argument representing an infinity or NaN is converted in the style
                // of an f or F conversion specifier.

                EcvtBuf(dValue, nPrecision + 1, &nDecimalPoint, &nSign, pBufferCvt);
                nExponent = nDecimalPoint - 1; // Exponent can be a positive, zero, or negative value.
                if(dValue == 0) // Should we instead compare dValue to a very small value?
                    nExponent = 0; // In this case we are working with the value 0, which is always displayed as 0.???e+00

            EContinuation:
                nBufferLength = (int)Strlen(pBufferCvt);

                // Write the exponent digits, at least two of them.
                int nExponentAbs = abs(nExponent);
                while(nExponentAbs > 0)
                {
                    *--pCurrent = (char8_t)('0' + (nExponentAbs % 10));
                    nExponentAbs /= 10;
                }
                if(pCurrent >= (pBufferEnd - 1)) // The C99 standard states that at least two digits are present in the exponent, even if they are either or both zeroes.
                    *--pCurrent = '0';
                if(pCurrent >= (pBufferEnd - 1))
                    *--pCurrent = '0';

                // Write the decimal point sign, always + or -.
                if(nExponent >= 0)
                    *--pCurrent = '+';
                else
                    *--pCurrent = '-';

                // Write 'e' or 'E'.
                *--pCurrent = (char8_t)nType;

                // Write all digits but the first one.
                for(char8_t* pTemp = pBufferCvt + nBufferLength; pTemp > pBufferCvt + 1; )
                {
                    const char8_t c = *--pTemp;

                    if(c != '0') // As we move right to left, as soon as we encounter a non-'0', we are done with trialing zeroes.
                        bStripTrailingZeroes = false;
                    if((c != '0') || !bStripTrailingZeroes)
                        *--pCurrent = c;
                }

                // Write the decimal point.
                if((*pCurrent != (char8_t)nType) || !bStripPointlessDecimal) // If bStripPointlessDecimal is true, then draw decimal only if there are digits after it.
                {
                    if((nBufferLength > 1) || fd.mbAlternativeForm) // If the 'alternative form' is set, then always show a decimal.
                        *--pCurrent = (char8_t)fd.mDecimalPoint;
                }

                // Write the first digit.
                *--pCurrent = pBufferCvt[0];
                break;
            } // case e:

            case 'f':
            case 'F':
            FType:
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted to
                // decimal notation in the style [-]ddd.ddd, where the number of digits after
                // the decimal-point character is equal to the precision specification. 
                // If the precision is missing, it is taken as 6; if the precision is zero 
                // and the # flag is not specified, no decimal-point character appears. 
                // If a decimal-point character appears, at least one digit appears before it. 
                // The value is rounded to the appropriate number of digits.
                //
                // A double argument representing an infinity is converted in one of the 
                // styles [-]inf or [-]infinity  which style is implementation-defined. 
                // A double argument representing a NaN is converted in one of the styles
                // [-]nan or [-]nan(n-char-sequence)  which style, and the meaning of
                // any n-char-sequence, is implementation-defined. The F conversion specifier
                // produces INF, INFINITY, or NAN instead of inf, infinity, or nan,
                // respectively.)

                FcvtBuf(dValue, nPrecision, &nDecimalPoint, &nSign, pBufferCvt);
                nBufferLength = (int)Strlen(pBufferCvt);

                // If the 'alternative form' is set, then always show a decimal.
                if(fd.mbAlternativeForm && (nDecimalPoint >= nBufferLength) && !bStripPointlessDecimal)
                    *--pCurrent = (char8_t)fd.mDecimalPoint;

                // Write the values that are after the decimal point.
                const char8_t* const pDecimalPoint = pBufferCvt + nDecimalPoint - 1;
                const char8_t*       pCurrentSource = pBufferCvt + nBufferLength - 1;

                if((pCurrentSource - pDecimalPoint) > nPrecision) // If dValue is very small, this may be true.
                    pCurrentSource = pDecimalPoint + nPrecision;

                while(pCurrentSource > pDecimalPoint)
                {
                    char8_t c;

                    if((pCurrentSource >= pBufferCvt) && (pCurrentSource <= (pBufferCvt + nBufferLength)))
                        c = *pCurrentSource;
                    else
                        c = '0';

                    if(c != '0') // As we move right to left, as soon as we encounter a non-'0', we are done with trialing zeroes.
                        bStripTrailingZeroes = false;

                    if((c != '0') || !bStripTrailingZeroes)
                        *--pCurrent = c;
                    --pCurrentSource;
                }

                // Write the decimal point.
                if(*pCurrent || !bStripPointlessDecimal) // If bStripPointlessDecimal is true, then draw decimal only if there is something after it.
                {
                    if(nDecimalPoint < nBufferLength) // The standard specifies to not write the decimal point if the precision is zero. 
                        *--pCurrent = (char8_t)fd.mDecimalPoint;
                }

                // Write the values that are before the decimal point.
                if(nDecimalPoint > 0) // If there is any integral part to this number...
                {
                    int nDigitCount = 0;
                    pCurrentSource = pBufferCvt + nDecimalPoint;

                    while(pCurrentSource > pBufferCvt)
                    {
                        *--pCurrent = *--pCurrentSource;
                        ++nDigitCount;

                        if((fd.mbDisplayThousands) && (pCurrentSource > pBufferCvt) && ((nDigitCount % 3) == 0))
                            *--pCurrent = (char8_t)fd.mThousandsSeparator;
                    }
                }
                else
                    *--pCurrent = '0'; // Write the "0" before the decimal point, as in "0.1234".
                break;
            } // case f:
        } // switch

        // Write a sign character.
        if(nSign)
            *--pCurrent = '-';
        else if(fd.mSign == kSignMinusPlus)
            *--pCurrent = '+';
        else if(fd.mSign == kSignSpace)
            *--pCurrent = ' ';

        // Write leading spaces.
        if(fd.mAlignment == kAlignmentRight)
        {
            // Write in any leading spaces as required by the width specifier (or the zero fill alignment option). 
            int nWidth = (int)(intptr_t)(pBufferEnd - pCurrent);

            while(nWidth < fd.mnWidth)
            {
                *--pCurrent = (char8_t)' ';
                ++nWidth;
            }
        }

        pResult = pCurrent;
    }

    return pResult;
}

int VprintfCore(WriteFunction8 pWriteFunction8, void* EA_RESTRICT pWriteFunctionContext8, const char8_t* EA_RESTRICT pFormat, va_list arguments)
{
    const char8_t*    pFormatCurrent = pFormat;   // Current position within entire format string.
    const char8_t*    pFormatSpec;                // Current format specification (e.g. "%3.2f").
    FormatData         fd;
    int                nWriteCount;
    int                nWriteCountSum = 0;
    int                nWriteCountCurrent;
    char8_t           pBuffer[kConversionBufferSize + 1]; // The +1 isn't necessary but placates code analysis tools.
    char8_t* const    pBufferEnd = pBuffer + kConversionBufferSize;
    const char8_t*    pBufferData = NULL;         // Where within pBuffer the data we are interested in begins.
    long               lValue = 0;
    unsigned long      ulValue = 0;
    long long          llValue = 0;
    unsigned long long ullValue = 0;

    pWriteFunction8(NULL, 0, pWriteFunctionContext8, kWFSBegin);

    // We walk through the format string and echo characters to the output until we
    // come across a % specifier, at which point we process it and then move on as before.
    while(*pFormatCurrent)
    {
        // Find the next format specification (or end of the string).
        pFormatSpec = pFormatCurrent;
        while(*pFormatSpec && (*pFormatSpec != '%'))
            ++pFormatSpec;

        // Write out non-formatted text
        nWriteCount = (int)(pFormatSpec - pFormatCurrent);
        if(nWriteCount)
        {
            if(pWriteFunction8(pFormatCurrent, (size_t)nWriteCount, pWriteFunctionContext8, kWFSIntermediate) == -1)
                goto FunctionError; // This is an error; not the same as running out of space.
            nWriteCountSum += nWriteCount;
            pFormatCurrent = pFormatSpec;
        }

        if(*pFormatSpec)
        {
            pFormatCurrent = ReadFormat8(pFormatSpec, &fd, &arguments);

            switch(fd.mnType)
            {
                case 'd':    // These are signed values.
                case 'i':    // The standard specifies that 'd' and 'i' are identical.
                {
                    if(fd.mModifier == kModifierLongLong)
                        llValue = va_arg(arguments, long long); // If the user didn't pass a long long, unexpected behaviour will occur.
                    else if((fd.mModifier == kModifierLong) || (fd.mModifier == kModifierLongDouble)) // It is questionable whether we should allow %Ld here as we do. The standard doesn't define this behaviour.
                        lValue = va_arg(arguments, long);
                    else if(fd.mModifier == kModifierInt64)
                    {
                        if(sizeof(int64_t) == sizeof(long))
                        {
                            // fd.mModifier == kModifierLong; -- Not necessary, as the logic below doesn't need this.
                            lValue = va_arg(arguments, long);
                        }
                        else if(sizeof(int64_t) == sizeof(long long))
                        {
                            fd.mModifier = kModifierLongLong;
                            llValue = va_arg(arguments, long long);
                        }
                    }
                    else if(fd.mModifier == kModifierInt128)
                    {
                        if(sizeof(int64_t) < sizeof(long long)) // If long long is 128 bits... (we don't test sizeof(int128_t) because there may be no such thing. Hopefully there is no int96_t.
                            llValue = va_arg(arguments, long long);
                        else
                        {
                            // The user wants to print a 128 bit value but there is no built-in type to support this.
                            // For the time being, we simply use only 64 bits of data.
                            llValue = va_arg(arguments, long long);
                            llValue = va_arg(arguments, long long);
                        }
                    }
                    else // else we have kModifierChar, kModifierShort, kModifierInt8, kModifierInt16, kModifierInt32.
                    {
                        lValue = va_arg(arguments, int);
                        if((fd.mModifier == kModifierShort) || (fd.mModifier == kModifierInt16))
                            lValue = (long)(signed short)lValue; // We carefully do our casting here in order to preserve intent.
                        else if((fd.mModifier == kModifierChar) || (fd.mModifier == kModifierInt8))
                            lValue = (long)(signed char)lValue;  // We carefully do our casting here in order to preserve intent.
                    }

                    if(fd.mModifier == kModifierLongLong)
                    {
                        pBufferData = WriteLongLong8(fd, llValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }
                    else
                    {
                        pBufferData = WriteLong8(fd, lValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 'b': // 'b' means binary. This is a convenient extension that we provide.
                case 'o': // These are unsigned values.
                case 'u':
                case 'x':
                case 'X':
                {
                    if(fd.mModifier == kModifierLong)
                        ulValue = va_arg(arguments, unsigned long);
                    else if(fd.mModifier == kModifierLongLong)
                        ullValue = va_arg(arguments, unsigned long long);
                    else if(fd.mModifier == kModifierInt64)
                    {
                        if(sizeof(uint64_t) == sizeof(unsigned long))
                        {
                            // fd.mModifier == kModifierLong; -- Not necessary, as the logic below doesn't need this.
                            ulValue = va_arg(arguments, unsigned long);
                        }
                        else if(sizeof(uint64_t) == sizeof(unsigned long long))
                        {
                            fd.mModifier = kModifierLongLong;
                            ullValue = va_arg(arguments, unsigned long long);
                        }
                    }
                    else if(fd.mModifier == kModifierInt128)
                    {
                        if(sizeof(uint64_t) < sizeof(unsigned long long)) // If long long is 128 bits... (we don't test sizeof(int128_t) because there may be no such thing. Hopefully there is no int96_t.
                            ullValue = va_arg(arguments, unsigned long long);
                        else
                        {
                            // The user wants to print a 128 bit value but there is no built-in type to support this.
                            // For the time being, we simply use only 64 bits of data.
                            #ifdef EA_SYSTEM_BIG_ENDIAN
                                     (void)va_arg(arguments, unsigned long long);
                                ullValue = va_arg(arguments, unsigned long long);
                            #else
                                ullValue = va_arg(arguments, unsigned long long);
                                     (void)va_arg(arguments, unsigned long long);
                            #endif
                        }
                    }
                    else // else we have kModifierChar, kModifierShort, kModifierInt8, kModifierInt16, kModifierInt32.
                    {
                        ulValue = va_arg(arguments, unsigned int);
                        if((fd.mModifier == kModifierShort) || (fd.mModifier == kModifierInt16))
                            ulValue = (unsigned long)(unsigned short)ulValue; // We carefully do our casting here in order to preserve intent.
                        else if((fd.mModifier == kModifierChar) || (fd.mModifier == kModifierInt8))
                            ulValue = (unsigned long)(unsigned char)ulValue;  // We carefully do our casting here in order to preserve intent.
                    }

                    // Now do the actual writing of the data.
                    if(fd.mModifier == kModifierLongLong)
                    {
                        pBufferData = WriteLongLong8(fd, (long long)ullValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }
                    else
                    {
                        pBufferData = WriteLong8(fd, (long)ulValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 'e':
                case 'E':
                case 'f':
                case 'F':
                case 'g':
                case 'G':
                case 'a': // See the C99 standard, section 7.19.6.1.8, for details on 'a' formatting.
                case 'A':
                {
                    // Since on most systems long double is the same as double, it's really no big deal to just work
                    // with long double, much like we do with long int instead of int above.
                    double dValue;

                    if(fd.mModifier == kModifierLongDouble)
                    {
                        dValue = va_arg(arguments, double);
                    }
                    else
                    {
                        dValue = va_arg(arguments, double);
                    }

                    pBufferData = WriteDouble8(fd, dValue, pBufferEnd);

                    if(!pBufferData)
                        goto FormatError;

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 's':
                case 'S':
                {
                    int stringTypeSize;

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:         // If the user specified %I8s or %I8S
                        case kModifierChar:         // If the user specified %hs or %hS or kModifierWChar was chosen implicitly for other reasons.
                            stringTypeSize = 1;
                            break;

                        case kModifierInt16:        // If the user specified %I16s or %I16S
                            stringTypeSize = 2;
                            break;

                        case kModifierInt32:        // If the user specified %I32s or %I32S
                            stringTypeSize = 4;
                            break;

                        case kModifierWChar:        // If the user specified %ls or %lS or kModifierWChar was chosen implicitly for other reasons.
                            stringTypeSize = sizeof(wchar_t);
                            break;

                        default:                    // If the user specified %I64s or %I64S or another invalid size.
                            goto FormatError;
                    }

                    switch(stringTypeSize)
                    {
                        case 1:
                        {
                            pBufferData = va_arg(arguments, char8_t*);

                            if(!pBufferData)
                                pBufferData = kStringNull8;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char8_t*       pBufferCurrent = pBufferData;
                                const char8_t* const pBufferMax = pBufferData + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char8_t* pBufferCurrent = pBufferData;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData);
                            }
                            break;
                        } // case 1

                        case 2:
                        {
                            const char16_t* pBufferData16 = va_arg(arguments, char16_t*);

                            if(!pBufferData16)
                                pBufferData16 = kStringNull16;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char16_t*       pBufferCurrent = pBufferData16;
                                const char16_t* const pBufferMax = pBufferData16 + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData16);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char16_t* pBufferCurrent = pBufferData16;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData16);
                            }

                            if(nWriteCount >= kConversionBufferSize)
                                goto FormatError;

                            nWriteCount = Strlcpy(pBuffer, pBufferData16, kConversionBufferSize, (unsigned)nWriteCount);
                            pBufferData = pBuffer;
                            break;
                        } // case 2

                        case 4:
                        {
                            const char32_t* pBufferData32 = va_arg(arguments, char32_t*);

                            if(!pBufferData32)
                                pBufferData32 = kStringNull32;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char32_t*       pBufferCurrent = pBufferData32;
                                const char32_t* const pBufferMax = pBufferData32 + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData32);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char32_t* pBufferCurrent = pBufferData32;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData32);
                            }

                            if(nWriteCount >= kConversionBufferSize)
                                goto FormatError;

                            nWriteCount = Strlcpy(pBuffer, pBufferData32, kConversionBufferSize, (unsigned)nWriteCount);
                            pBufferData = pBuffer;
                            break;
                        } // case 4

                    } // switch(stringTypeSize)

                    break;
                } // case 's'

                case 'n': // %n %hn %ln %lln %I64n %I32n %I16n, %I8n, %jn, %tn, %zn etc.
                {
                    // In this case, we write the number of chars written so far to the passed in argument.
                    void* pCountBufferData = va_arg(arguments, void*);

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:
                        case kModifierChar:
                            *(char*)pCountBufferData = (char)nWriteCountSum;
                            break;

                        case kModifierInt16:
                        case kModifierShort:
                            *(int16_t*)pCountBufferData = (int16_t)nWriteCountSum;
                            break;

                        case kModifierInt32:
                            *(int32_t*)pCountBufferData = (int32_t)nWriteCountSum;
                            break;

                        case kModifierInt64:
                            *(int64_t*)pCountBufferData = (int32_t)nWriteCountSum;
                            break;

                        case kModifierLong:
                            *(long*)pCountBufferData = (long)nWriteCountSum;
                            break;

                        case kModifierLongLong:
                            *(long long*)pCountBufferData = (long long)nWriteCountSum;
                            break;

                        case kModifierPtrdiff_t:
                            *(ptrdiff_t*)pCountBufferData = (ptrdiff_t)nWriteCountSum;
                            break;

                        case kModifierSize_t:
                            *(size_t*)pCountBufferData = (size_t)nWriteCountSum;
                            break;

                        case kModifierMax_t:
                            *(intmax_t*)pCountBufferData = (intmax_t)nWriteCountSum;
                            break;

                        case kModifierNone:
                        default:
                            *(int*)pCountBufferData = (int)nWriteCountSum;
                            break;
                    }
                    continue; // Intentionally continue instead break.
                } // case 'n'

                case 'c':
                case 'C':
                {
                    int charTypeSize;

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:         // If the user specified %I8c or %I8c
                        case kModifierChar:         // If the user specified %hc or %hC or kModifierWChar was chosen implicitly for other reasons.
                            charTypeSize = 1;
                            break;

                        case kModifierInt16:        // If the user specified %I16c or %I16C
                            charTypeSize = 2;
                            break;

                        case kModifierInt32:        // If the user specified %I32c or %I32C
                            charTypeSize = 4;
                            break;

                        case kModifierWChar:        // If the user specified %lc or %lC or kModifierWChar was chosen implicitly for other reasons.
                            charTypeSize = sizeof(wchar_t);
                            break;

                        default:                    // If the user specified %I64c or %I64C or another invalid size.
                            goto FormatError;
                    }

                    // In some cases, we are losing data here or doing an improper or incomplete encoding conversion.
                    switch(charTypeSize)
                    {
                        case 1:
                        {
                            const char8_t c8 = (char8_t)va_arg(arguments, int); // We make the assumption here that sizeof(char16_t) is <= sizeof(int) and thus that a char16_t argument was promoted to int.
                            pBuffer[0] = (char8_t)(uint8_t)c8;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }

                        case 2:
                        {
                            const char16_t c16 = (char16_t)va_arg(arguments, unsigned int);
                            pBuffer[0] = (char8_t)c16;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }

                        case 4:
                        {
                            const char32_t c32 = (char32_t)va_arg(arguments, unsigned int);
                            pBuffer[0] = (char8_t)c32;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }
                    }

                    break;
                } // case 'c'

                case '%':
                {
                    // In this case we just write a single '%' char to the output.
                    pBuffer[0] = '%';
                    pBufferData = pBuffer;
                    nWriteCount = 1;
                    break;
                }

                case kFormatError:
                default:
                FormatError:
                    // We do what many printf implementations do here and simply print out the text
                    // as-is -- as if there wasn't any formatting specifier. This at least lets the
                    // user see what was (incorrectly) specified.
                    nWriteCount = (int)(pFormatCurrent - pFormatSpec);
                    nWriteCountSum += nWriteCount;

                    if(nWriteCount && (pWriteFunction8(pFormatSpec, (size_t)nWriteCount, pWriteFunctionContext8, kWFSIntermediate) == -1))
                        goto FunctionError; // This is an error; not the same as running out of space.
                    continue; // Try to continue displaying further data.
            }

            nWriteCountCurrent = nWriteCount; // We will write at least as much nWriteCount, possibly more if the format specified a specific width.

            // If the formatted data is right aligned, prefix the output with the appropriate data.
            if(fd.mAlignment != kAlignmentLeft)
            {
                char8_t nFill;

                if(fd.mAlignment == kAlignmentZeroFill)
                {
                    nFill = '0';

                    if(pBufferData && ((*pBufferData == '+') || (*pBufferData == '-') || (*pBufferData == ' ')))
                    {    // Skip zero fill for leading sign character.
                        if(pWriteFunction8(pBufferData, 1, pWriteFunctionContext8, kWFSIntermediate) == -1)
                            goto FunctionError; // This is an error; not the same as running out of space.
                        --nWriteCount;
                        ++pBufferData;
                    }
                }
                else
                    nFill = ' ';

                while(nWriteCountCurrent < fd.mnWidth)
                {
                    if(pWriteFunction8(&nFill, 1, pWriteFunctionContext8, kWFSIntermediate) == -1)
                        goto FunctionError; // This is an error; not the same as running out of space.
                    ++nWriteCountCurrent;
                }
            }

            if(nWriteCount && (pWriteFunction8(pBufferData, (size_t)nWriteCount, pWriteFunctionContext8, kWFSIntermediate) == -1))
                goto FunctionError; // This is an error; not the same as running out of space.

            // If the formatted data is left aligned, suffix the output with the appropriate data.
            if(fd.mAlignment == kAlignmentLeft)
            {
                const char8_t nSpace = ' ';

                while(nWriteCountCurrent < fd.mnWidth)
                {
                    if(pWriteFunction8(&nSpace, 1, pWriteFunctionContext8, kWFSIntermediate) == -1)
                        goto FunctionError; // This is an error; not the same as running out of space.
                    ++nWriteCountCurrent;
                }
            }

            nWriteCountSum += nWriteCountCurrent;

        } // if(*pFormatSpec)

    } // while(*pFormatCurrent)

    pWriteFunction8(NULL, 0, pWriteFunctionContext8, kWFSEnd);
    return nWriteCountSum;

FunctionError:
    pWriteFunction8(NULL, 0, pWriteFunctionContext8, kWFSEnd);
    return -1;
}

const char16_t* ReadFormat16(const char16_t* EA_RESTRICT pFormat, SprintfLocal::FormatData* EA_RESTRICT pFormatData, va_list* EA_RESTRICT pArguments)
{
    using namespace SprintfLocal;

    const char16_t*   pFormatCurrent = pFormat;
    Alignment      alignmentNonZeroFill = kAlignmentLeft; // We have a chicken and egg problem in that the zero-fill alignment may or may not be ignored. So we save the value here for what the alignment would be if zero-fill needs to be ignored.
    FormatData     fd;
    char16_t          c;

    // Check for "%%". This is a quick test for early exit.
    if((c = *++pFormatCurrent) == '%')    // If the user specified "%%"...
    {
        fd.mnType = '%';
        *pFormatData = fd;    // pFormatData->mnType = '%'; Consider instead using just this line of code.
        return pFormatCurrent + 1;
    }

    // Check for flags field
    for(; ; (c = *++pFormatCurrent)) // Check for one or more flags ('-', '+', ' ', '#', or '0')
    {
        switch(c)
        {
            case '-': // '-' controls alignment, not the +/- sign before numbers.
                fd.mAlignment = kAlignmentLeft;
                break;

            case '+':
                fd.mSign = kSignMinusPlus;
                break;

            case ' ':    // The C99 language states (7.19.6.1.6): "If the space and + flags both appear, the space flag is ignored."
                if(fd.mSign != kSignMinusPlus)
                   fd.mSign  = kSignSpace;
                break;

            case '#':    // The C99 standard states (7.19.6.1.6): The result is converted to an "alternative form."
                fd.mbAlternativeForm = true; 
                break;

            case '\'':   // Non-standard but common extension. e.g. http://developer.apple.com/library/mac/#documentation/Darwin/Reference/ManPages/man3/printf.3.html
                fd.mbDisplayThousands = true;
                break;

            case '0':    // The C99 standard states (7.19.6.1.6): If the 0 and - flags both appear, the 0 flag is ignored. For d, i, o, u, x, and X conversions, if a precision is specified, the 0 flag is ignored. For other conversions, the behavior is undefined.
                if(fd.mAlignment != kAlignmentLeft)     // Note that '0' is a flag (which can appear in any order) and not part of the number. This is a common misconception.
                {
                    if(fd.mAlignment != kAlignmentZeroFill) // The C99 standard says that for string fields, 0 fill means space fill.
                        alignmentNonZeroFill = fd.mAlignment;
                    fd.mAlignment  = kAlignmentZeroFill;
                }
                break;

            default:
                goto EndFlagCheck; // C/C++ unfortunately don't provide an efficient mechanism to break from multiple loops other than 'goto'. We could avoid the goto with alternative logic, but that would be less efficient.
        }
    }
    EndFlagCheck:

    // Check for width field. 
    // The C99 standard states (7.19.6.1.5): A field width, or precision, or both, may be 
    // indicated by an asterisk. In this case, an int argument supplies the field width or 
    // precision. The arguments specifying field width, or precision, or both, shall appear 
    // (in that order) before the argument (if any) to be converted. A negative field 
    // width argument is taken as a - flag followed by a positive field width. 
    // A negative precision argument is taken as if the precision were omitted.
    if(c == '*')
    {
        fd.mnWidth = va_arg(*pArguments, int);
        if(fd.mnWidth < 0)
        {
            fd.mAlignment = kAlignmentLeft; // Pretend that a '-' flag was applied, as specified by the standard.
            fd.mnWidth    = -fd.mnWidth;
        }
        c = *++pFormatCurrent;
    }
    else
    {
        // Read the width numerical value. We don't do error checking here as it 
        // would incur a performance penalty that just isn't worth it to us.
        while(((unsigned)(c - '0')) < 10)    // Don't call isdigit() here because that might cause a data cache miss.
        {
            fd.mnWidth = (int)((fd.mnWidth * 10) + (c - '0')); // Consider if there is any way to make this loop more 
            c = *++pFormatCurrent;                             // efficient by reducing multiplies, etc.
        }
    }

    if(fd.mnWidth > kMaxWidth)
    {
        // Note that we leave fd.mnType as zero, indicating an error.
        *pFormatData = fd; // pFormatData->mnType = 0; Consider instead using just this line of code.
        return pFormatCurrent + 1;
    }

    // Check for precision field.
    // An optional precision that gives the minimum number of digits to appear for the 
    // d, i, o, u, x, and X conversions, the number of digits to appear after the decimal-point
    // character for a, A, e, E, f, and F conversions, the maximum number of significant
    // digits for the g and G conversions, or the maximum number of bytes to be written for
    // s conversions. The precision takes the form of a period (.) followed either by an
    // asterisk * (described later) or by an optional decimal integer; if only the period 
    // is specified, the precision is taken as zero. If a precision appears with any other
    // conversion specifier, the behavior is undefined.
    if(c == (char16_t)pFormatData->mDecimalPoint) // If precision is specified...
    {
        if((c = *++pFormatCurrent) == '*') // If the precision is set as a value passed in as an argument...
        {
            fd.mnPrecision = va_arg(*pArguments, int);
            if(fd.mnPrecision < 0)
                fd.mnPrecision = 0;
            c = *++pFormatCurrent;
        }
        else
        {
            fd.mnPrecision = 0;
            while(((unsigned)(c - '0')) < 10) // Don't call isdigit() here because that might cause a data cache miss.
            {
                // Consider doing error checking 
                fd.mnPrecision = (int)((fd.mnPrecision * 10) + (c - '0'));
                c = *++pFormatCurrent;
            }
        }
    }

    // Check for length modifier field. C99 standard section 7.19.6.1.7.
    // We support the following modifiers, which include non-standard integer size-specific modifiers.
    //     hh, h, l, ll, I8, I16, I32, I64, I128
    bool bModifierPresent = true; // True until proven false below.

    switch(c)
    {
        case 'h':
            if(pFormatCurrent[1] == 'h') // If the user specified %hh ...
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a signed char or unsigned char argument (the argument will have been promoted according to the integer promotions, but its value shall be converted to signed char or unsigned char before printing); or that a following n conversion specifier applies to a pointer to a signed char argument.
                fd.mModifier = kModifierChar;
                c = *++pFormatCurrent;
            }
            else // Else the user specified just %h
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a short int or unsigned short int argument (the argument will have been promoted according to the integer promotions, but its value shall be converted to short int or unsigned short int before printing); or that a following n conversion specifier applies to a pointer to a short int argument.
                fd.mModifier = kModifierShort;
            }
            break;

        case 'l': // Check for ell (not one).
            if(pFormatCurrent[1] == 'l') // If the user specified %ll ...
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a long long int or unsigned long long int argument; or that a following n conversion specifier applies to a pointer to a long long int argument.
                fd.mModifier = kModifierLongLong;
                c = *++pFormatCurrent;
            }
            else // Else the user specified just %l
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a long int or unsigned long int argument; that a following n conversion specifier applies to a pointer to a long int argument; that a following c conversion specifier applies to a wint_t argument; that a following s conversion specifier applies to a pointer to a wchar_t argument; or has no effect on a following a, A, e, E, f, F, g, or G conversion specifier.
                fd.mModifier = kModifierLong;
            }
            break;

        case 'q': 
            // BSD-based OS's use %q to indicate "quad int", which is the same as "long long". We need to support it because iPhone's C99 headers define PRId64 as "qd". 
            fd.mModifier = kModifierLongLong;
            break;

        case 'j':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to an intmax_t or uintmax_t argument; or that a following n conversion specifier applies to a pointer to an intmax_t argument.
            fd.mModifier = kModifierMax_t;
            break;

        case 'z':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a size_t or the corresponding signed integer type argument; or that a following n conversion specifier applies to a pointer to a signed integer type corresponding to size_t argument.
            fd.mModifier = kModifierSize_t;
            break;

        case 't':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a ptrdiff_t or the corresponding unsigned integer type argument; or that a following n conversion specifier applies to a pointer to a ptrdiff_t argument.
            fd.mModifier = kModifierPtrdiff_t;
            break;

        case 'L':
            // Specifies that a following a, A, e, E, f, F, g, or G conversion specifier applies to a long double argument.
            fd.mModifier = kModifierLongDouble;
            break;

        case 'I':
            if(pFormatCurrent[1] == '8') // If the user specified %I8 ...
            {
                fd.mModifier = kModifierInt8;
                c = *++pFormatCurrent; // Account for the '8' part of I8. We'll account for the 'I' part below for all formats.
            }
            else if((pFormatCurrent[1] == '1') && (pFormatCurrent[2] == '6'))
            {
                fd.mModifier = kModifierInt16;                    
                c = *(pFormatCurrent += 2);
            }
            else if((pFormatCurrent[1] == '3') && (pFormatCurrent[2] == '2'))
            {
                fd.mModifier = kModifierInt32;                    
                c = *(pFormatCurrent += 2);
            }
            else if((pFormatCurrent[1] == '6') && (pFormatCurrent[2] == '4'))
            {
                fd.mModifier = kModifierInt64;                    
                c = *(pFormatCurrent += 2); // Account for the '64' part of I64. We'll account for the 'I' part below for all formats.
            }
            else if((pFormatCurrent[1] == '1') && (pFormatCurrent[2] == '2') && (pFormatCurrent[3] == '8'))
            {
                fd.mModifier = kModifierInt128;                    
                c = *(pFormatCurrent += 3);
            }
            else // Else the specified modifier was invalid.
            {
                // Note that we leave fd.mnType as zero, indicating an error.
                *pFormatData = fd; // pFormatData->mnType = kFormatError; // Consider instead using just this line of code.
                return pFormatCurrent + 1;
            }
            break;

        default:
            bModifierPresent = false;
    }

    if(bModifierPresent)
        c = *++pFormatCurrent; // Move the pointer past the format (e.g. the 'f' in "%3.1f")

    // Read the conversion type. This must be present.
    fd.mnType = (int)c;

    switch(c)
    {
        case 'b': // unsigned binary. This is a convenient extension that we add.
        case 'd': // signed
        case 'i': // signed
        case 'u': // unsigned
        case 'o': // unsigned
        case 'x': // unsigned
        case 'X': // unsigned
            if(fd.mnPrecision == kNoPrecision)
                fd.mnPrecision = 1;
            else if(fd.mAlignment == kAlignmentZeroFill)
                fd.mAlignment = kAlignmentRight;
            break;

        case 'g':
        case 'G':
            if(fd.mnPrecision == 0) // For %g, if the precision is zero, it is taken as 1.
               fd.mnPrecision = 1;
            // fall through
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'a':  // See the C99 standard, section 7.19.6.1.8, for details on 'a' formatting.
        case 'A':
            if(fd.mnPrecision == kNoPrecision)
               fd.mnPrecision = 6;    // The C99 standard explicitly states that this defaults to 6.
            break;

        case 'p':
            if(sizeof(void*) == 2)
                fd.mModifier = kModifierInt16;
            else if(sizeof(void*) == 4)
                fd.mModifier = kModifierInt32;
            else
                fd.mModifier = kModifierInt64;
            fd.mnPrecision = sizeof(void*) / 4;  // This is 8 for a 32 bit pointer, 16 for a 64 bit pointer.
            fd.mnType      = 'x';

            // For the "alternative form" of x (or X) conversion, a nonzero result has 0x (or 0X) prefixed to it.
            // So if the user uses %#p, then the user gets something like 0x12345678, whereas otherwise the 
            // user gets just 12345678.

            break;

        case 'c': // We accept %hc, %c, %lc, %I8c, %I16c, %I32c (regular, regular, wide, char, char16_t, char32_t)
        case 'C': // We accept %hC, %C, %lC, %I8C, %I16C, %I32C (regular, wide,    wide, char, char16_t, char32_t)
        case 's': // We accept %hs, %s, %ls, %I8s, %I16s, %I32s (regular, regular, wide, char, char16_t, char32_t)
        case 'S': // We accept %hS, %S, %lS, %I8s, %I16s, %I32s (regular, wide,    wide, char, char16_t, char32_t)
            // If the user specified zero-fill above, then it is a mistake and we 
            // need to use spaces instead. So we restore the fallback alignment.
            if(fd.mAlignment == kAlignmentZeroFill)
                fd.mAlignment = alignmentNonZeroFill;

            // Microsoft's library goes against the standard: %s is 
            // interpreted to mean char string but instead is interpreted 
            // to be either char or wchar_t depending on what the output
            // text format is. This is non-standard but has the convenience
            // of allowing users to migrate between char and wchar_t usage
            // more easily. So we allow EASPRINTF_MS_STYLE_S_FORMAT to control this.
            if(fd.mModifier == kModifierShort)
                fd.mModifier = kModifierChar;
            else if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierNone) // If the user hasn't already specified, for example %I16.
            {
                #if EASPRINTF_MS_STYLE_S_FORMAT
                    if(c == 's')
                        fd.mModifier = kModifierWChar;
                    else
                        fd.mModifier = kModifierChar;
                #else
                    if((c == 's') || (c == 'c'))
                        fd.mModifier = kModifierChar;
                    else
                        fd.mModifier = kModifierWChar;
                #endif
            }
            //else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            //{
            //    EA_FAIL_MSG("Printf: Invalid %s modifier");
            //}
            break;

        case 'n':
            // The argument shall be a pointer to signed integer into which is written the 
            // number of characters written to the output stream so far by this call to printf. 
            // No argument is converted, but one is consumed. If the conversion specification 
            // includes any flags, a field width, or a precision, the behavior is undefined.

            // We don't really have anything to do here, as this function is merely reading
            // the format and not acting on it. The caller will act on this appropriately.
            break;
    }

    // If the field width is too long and it's not a string field...
    if((fd.mnPrecision > kMaxPrecision) && (fd.mnPrecision != kNoPrecision) && ((fd.mnType != 's') && (fd.mnType != 'S')))
        fd.mnType = kFormatError;

    // Note that at his point we haven't read the argument corresponding to the formatted value. 
    // We save this for the parent function, as otherwise we'd need some kind of union here to
    // hold all value types.
    *pFormatData = fd;
    return pFormatCurrent + 1;
}

char16_t* WriteLong16(const SprintfLocal::FormatData& fd, long lValue, char16_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    unsigned long       ulValue = (unsigned long)lValue;
    unsigned int  nBase;
    unsigned int  nShift = 0;
    unsigned int  nAnd = 0;
    Sign          sign = kSignNone;
    char16_t*        pCurrent = pBufferEnd;
    int           nDigitCount = 0;
    int           nDigitCountSum = fd.mnPrecision;
    bool          bNegative = false;

    *--pCurrent = 0;

    if((lValue > 0) || (fd.mnPrecision > 0) || fd.mbAlternativeForm)
    {
        // Do initial setup. 
        switch(fd.mnType)
        {
            case 'b': // Binary (this is non-standard, though many would like it to be so)
                nBase  = 2;
                nShift = 0x01;
                nAnd   = 0x01;
                break;

            case 'o': // Octal
                nBase  = 8;
                nShift = 0x03;
                nAnd   = 0x07;
                break;

            case 'd': // Decimal (signed)
            case 'i': // i and d are defined by the standard to be the same.
            default:
                nBase = 10;
                sign  = fd.mSign;
                if(lValue < 0)
                {
                    ulValue   = (unsigned long)-lValue;
                    bNegative = true;
                }
                break;

            case 'u': // Decimal (unsigned)
                nBase = 10;
                break;

            case 'x': // Hexidecimal
            case 'X':
                nBase  = 16;
                nShift = 0x04;
                nAnd   = 0x0f;
                break;
        }

        // Write the individual digits.
        // To do: Use the optimization in EAString.cpp's X64toaCommon10 function 
        // to significantly improve writing base 10 strings. 
        // Optimization: Replace the % and / below with >> and & for cases where
        // we can do this (i.e. nBase = even power of two).
        do
        {
            int nDigit;

            if(nBase == 10)
            {
                nDigit = (int)(ulValue % nBase);
                ulValue /= nBase;
            }
            else // Else take faster pathway.
            {
                nDigit = (int)(ulValue & nAnd);
                ulValue >>= nShift;
            }

            if(nDigit < 10)
                nDigit = '0' + nDigit;
            else
            {
                nDigit -= 10;
                if(fd.mnType == 'x')
                    nDigit = 'a' + nDigit;
                else
                    nDigit = 'A' + nDigit;
            }

            *--pCurrent = (char16_t)nDigit;
            ++nDigitCount;

            if((nBase == 10) && (fd.mbDisplayThousands) && (ulValue > 0) && (((nDigitCount + 1) % 4) == 0))
            {
                *--pCurrent = (char16_t)fd.mThousandsSeparator;
                ++nDigitCount; // Even though the thousands separator isn't strictly a digit, it counts towards the space used by the number, which is what matters here.
            }
        } while(ulValue > 0);

        // For octal mode, the standard specifies that when 'alternative form' is enabled, 
        // the number is prefixed with a zero. This is like how the C language interprets 
        // integers that begin with zero as octal. 
        if((nBase == 8) && fd.mbAlternativeForm && (*pCurrent != (char16_t)'0'))
        {
            *--pCurrent = (char16_t)'0';
            ++nDigitCount;
        }

        // Calculate any leading zeroes required by the 'zero fill' alignment option.
        if(fd.mAlignment == kAlignmentZeroFill) // If we are to precede the number with zeroes...
        {
            if(bNegative || (sign != kSignNone))
                nDigitCountSum = fd.mnWidth - 1; // Take into account the leading sign that we'll need to write.
            else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
                nDigitCountSum = fd.mnWidth - 2; // Take into account the leading "0x" that we'll need to write.
            else
                nDigitCountSum = fd.mnWidth;
        }

        // Write in any leading zeroes as required by the precision specifier(or the zero fill alignment option). 
        while(nDigitCount < nDigitCountSum)
        {
            *--pCurrent = (char16_t)'0';
            ++nDigitCount;
        }

        // Potentially add the sign prefix, which might be either nothing, '-', '+', or ' '.
        if(nBase == 10) // Signs can only apply to decimal types.
        {
            if((fd.mnType == 'd') || (fd.mnType == 'i')) // The standard seems to say that only signed decimal types can have signs.
            {
                if(bNegative)
                    *--pCurrent = (char16_t)'-';
                else if(fd.mSign == kSignMinusPlus)
                    *--pCurrent = (char16_t)'+';
                else if(fd.mSign == kSignSpace)
                    *--pCurrent = (char16_t)' ';
            }
        }
        else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
        {
            // Add the leading 0x, 0X, 0b, or 0B (for our binary extension).
            *--pCurrent = (char16_t)fd.mnType;
            *--pCurrent = (char16_t)'0';
        }
    }

    return pCurrent;
}

char16_t* WriteLongLong16(const SprintfLocal::FormatData& fd, long long lValue, char16_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    unsigned long long       ulValue = (unsigned long long)lValue;
    unsigned int  nBase;
    unsigned int  nShift = 0;
    unsigned int  nAnd = 0;
    Sign          sign = kSignNone;
    char16_t*        pCurrent = pBufferEnd;
    int           nDigitCount = 0;
    int           nDigitCountSum = fd.mnPrecision;
    bool          bNegative = false;

    *--pCurrent = 0;

    if((lValue > 0) || (fd.mnPrecision > 0) || fd.mbAlternativeForm)
    {
        // Do initial setup. 
        switch(fd.mnType)
        {
            case 'b': // Binary (this is non-standard, though many would like it to be so)
                nBase  = 2;
                nShift = 0x01;
                nAnd   = 0x01;
                break;

            case 'o': // Octal
                nBase  = 8;
                nShift = 0x03;
                nAnd   = 0x07;
                break;

            case 'd': // Decimal (signed)
            case 'i': // i and d are defined by the standard to be the same.
            default:
                nBase = 10;
                sign  = fd.mSign;
                if(lValue < 0)
                {
                    ulValue   = (unsigned long long)-lValue;
                    bNegative = true;
                }
                break;

            case 'u': // Decimal (unsigned)
                nBase = 10;
                break;

            case 'x': // Hexidecimal
            case 'X':
                nBase  = 16;
                nShift = 0x04;
                nAnd   = 0x0f;
                break;
        }

        // Write the individual digits.
        // To do: Use the optimization in EAString.cpp's X64toaCommon10 function 
        // to significantly improve writing base 10 strings. 
        // Optimization: Replace the % and / below with >> and & for cases where
        // we can do this (i.e. nBase = even power of two).
        do
        {
            int nDigit;

            if(nBase == 10)
            {
                nDigit = (int)(ulValue % nBase);
                ulValue /= nBase;
            }
            else // Else take faster pathway.
            {
                nDigit = (int)(ulValue & nAnd);
                ulValue >>= nShift;
            }

            if(nDigit < 10)
                nDigit = '0' + nDigit;
            else
            {
                nDigit -= 10;
                if(fd.mnType == 'x')
                    nDigit = 'a' + nDigit;
                else
                    nDigit = 'A' + nDigit;
            }

            *--pCurrent = (char16_t)nDigit;
            ++nDigitCount;

            if((nBase == 10) && (fd.mbDisplayThousands) && (ulValue > 0) && (((nDigitCount + 1) % 4) == 0))
            {
                *--pCurrent = (char16_t)fd.mThousandsSeparator;
                ++nDigitCount; // Even though the thousands separator isn't strictly a digit, it counts towards the space used by the number, which is what matters here.
            }
        } while(ulValue > 0);

        // For octal mode, the standard specifies that when 'alternative form' is enabled, 
        // the number is prefixed with a zero. This is like how the C language interprets 
        // integers that begin with zero as octal. 
        if((nBase == 8) && fd.mbAlternativeForm && (*pCurrent != (char16_t)'0'))
        {
            *--pCurrent = (char16_t)'0';
            ++nDigitCount;
        }

        // Calculate any leading zeroes required by the 'zero fill' alignment option.
        if(fd.mAlignment == kAlignmentZeroFill) // If we are to precede the number with zeroes...
        {
            if(bNegative || (sign != kSignNone))
                nDigitCountSum = fd.mnWidth - 1; // Take into account the leading sign that we'll need to write.
            else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
                nDigitCountSum = fd.mnWidth - 2; // Take into account the leading "0x" that we'll need to write.
            else
                nDigitCountSum = fd.mnWidth;
        }

        // Write in any leading zeroes as required by the precision specifier(or the zero fill alignment option). 
        while(nDigitCount < nDigitCountSum)
        {
            *--pCurrent = (char16_t)'0';
            ++nDigitCount;
        }

        // Potentially add the sign prefix, which might be either nothing, '-', '+', or ' '.
        if(nBase == 10) // Signs can only apply to decimal types.
        {
            if((fd.mnType == 'd') || (fd.mnType == 'i')) // The standard seems to say that only signed decimal types can have signs.
            {
                if(bNegative)
                    *--pCurrent = (char16_t)'-';
                else if(fd.mSign == kSignMinusPlus)
                    *--pCurrent = (char16_t)'+';
                else if(fd.mSign == kSignSpace)
                    *--pCurrent = (char16_t)' ';
            }
        }
        else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
        {
            // Add the leading 0x, 0X, 0b, or 0B (for our binary extension).
            *--pCurrent = (char16_t)fd.mnType;
            *--pCurrent = (char16_t)'0';
        }
    }

    return pCurrent;
}

char16_t* WriteDouble16(const SprintfLocal::FormatData& fd, double dValue, char16_t* pBufferEnd)
{
    using namespace SprintfLocal;

    // Check for nan or inf strings.
    if(IsNaN(dValue))
    {
        *--pBufferEnd = 0;
        if(fd.mnType >= 'a') // If type is f, e, g, a, and not F, E, G, A.
        {
            *--pBufferEnd = 'n';
            *--pBufferEnd = 'a';
            *--pBufferEnd = 'n';
        }
        else
        {
            *--pBufferEnd = 'N';
            *--pBufferEnd = 'A';
            *--pBufferEnd = 'N';
        }
        if(IsNeg(dValue))
            *--pBufferEnd = '-';
        return pBufferEnd;
    }
    else if(IsInf(dValue))
    {
        *--pBufferEnd = 0;
        if(fd.mnType >= 'a') // If type is f, e, g, a, and not F, E, G, A.
        {
            *--pBufferEnd = 'f';
            *--pBufferEnd = 'n';
            *--pBufferEnd = 'i';
        }
        else
        {
            *--pBufferEnd = 'F';
            *--pBufferEnd = 'N';
            *--pBufferEnd = 'I';
        }
        if(IsNeg(dValue))
            *--pBufferEnd = '-';
        return pBufferEnd;
    }

    // Regular processing.
    int       nType = fd.mnType;
    int       nPrecision = fd.mnPrecision;
    bool      bStripTrailingZeroes = false;      // If true, then don't write useless trailing zeroes, a with the three at the end of: "1.23000"
    bool      bStripPointlessDecimal = false;    // If true, then don't write a decimal point that has no digits after it, as with: "13."
    char16_t*    pResult = NULL;

    *--pBufferEnd = 0;

    if (fd.mnPrecision <= kConversionBufferSize) // If there is enough space for the data...
    {
        int      nDecimalPoint, nSign, nExponent;
        char16_t    pBufferCvt[kFcvtBufMaxSize]; pBufferCvt[0] = 0;
        int      nBufferLength;
        char16_t*   pCurrent = pBufferEnd;

        switch(fd.mnType)
        {
            default :
            case 'g':
            case 'G':
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted in
                // style f or e (or in style F or E in the case of a G conversion specifier), with
                // the precision specifying the number of significant digits. If the precision is
                // zero, it is taken as 1. The style used depends on the value converted; style e
                // (or E) is used only if the exponent resulting from such a conversion is less
                // than -4 or greater than or equal to the precision. Trailing zeros are removed
                // from the fractional portion of the result unless the # flag is specified; a
                // decimal-point character appears only if it is followed by a digit.
                // 
                // A double argument representing an infinity or NaN is converted in the style
                // of an f or F conversion specifier.

                // %g differs from %e how we pass nPrecision to EcvtBuf.
                EcvtBuf(dValue, nPrecision, &nDecimalPoint, &nSign, pBufferCvt);
                nExponent = nDecimalPoint - 1; // Exponent can be a positive, zero, or negative value.

                if(!fd.mbAlternativeForm)
                    bStripTrailingZeroes = true;
                bStripPointlessDecimal = true;

                if(!((nExponent < -4) || (nExponent >= nPrecision)))
                {
                    if(!false)
                    {
                        if(nExponent >= 0) // If there are any digits to the left of the decimal...
                            nPrecision -= (nExponent + 1);
                    }
                    goto FType;
                }

                if(nType == 'g')
                    nType = 'e';
                else
                    nType = 'E';
                goto EContinuation;
            } // case g:

            case 'e':
            case 'E':
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted in the
                // style [-]d.ddd edd, where there is one digit (which is nonzero if the
                // argument is nonzero) before the decimal-point character and the number of
                // digits after it is equal to the precision; if the precision is missing, it is 
                // taken as 6; if the precision is zero and the # flag is not specified, no decimal-point
                // character appears. The value is rounded to the appropriate number of digits.
                // The E conversion specifier produces a number with E instead of e
                // introducing the exponent. The exponent always contains at least two digits,
                // and only as many more digits as necessary to represent the exponent. If the
                // value is zero, the exponent is zero.
                // 
                // A double argument representing an infinity or NaN is converted in the style
                // of an f or F conversion specifier.

                EcvtBuf(dValue, nPrecision + 1, &nDecimalPoint, &nSign, pBufferCvt);
                nExponent = nDecimalPoint - 1; // Exponent can be a positive, zero, or negative value.
                if(dValue == 0) // Should we instead compare dValue to a very small value?
                    nExponent = 0; // In this case we are working with the value 0, which is always displayed as 0.???e+00

            EContinuation:
                nBufferLength = (int)Strlen(pBufferCvt);

                // Write the exponent digits, at least two of them.
                int nExponentAbs = abs(nExponent);
                while(nExponentAbs > 0)
                {
                    *--pCurrent = (char16_t)('0' + (nExponentAbs % 10));
                    nExponentAbs /= 10;
                }
                if(pCurrent >= (pBufferEnd - 1)) // The C99 standard states that at least two digits are present in the exponent, even if they are either or both zeroes.
                    *--pCurrent = '0';
                if(pCurrent >= (pBufferEnd - 1))
                    *--pCurrent = '0';

                // Write the decimal point sign, always + or -.
                if(nExponent >= 0)
                    *--pCurrent = '+';
                else
                    *--pCurrent = '-';

                // Write 'e' or 'E'.
                *--pCurrent = (char16_t)nType;

                // Write all digits but the first one.
                for(char16_t* pTemp = pBufferCvt + nBufferLength; pTemp > pBufferCvt + 1; )
                {
                    const char16_t c = *--pTemp;

                    if(c != '0') // As we move right to left, as soon as we encounter a non-'0', we are done with trialing zeroes.
                        bStripTrailingZeroes = false;
                    if((c != '0') || !bStripTrailingZeroes)
                        *--pCurrent = c;
                }

                // Write the decimal point.
                if((*pCurrent != (char16_t)nType) || !bStripPointlessDecimal) // If bStripPointlessDecimal is true, then draw decimal only if there are digits after it.
                {
                    if((nBufferLength > 1) || fd.mbAlternativeForm) // If the 'alternative form' is set, then always show a decimal.
                        *--pCurrent = (char16_t)fd.mDecimalPoint;
                }

                // Write the first digit.
                *--pCurrent = pBufferCvt[0];
                break;
            } // case e:

            case 'f':
            case 'F':
            FType:
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted to
                // decimal notation in the style [-]ddd.ddd, where the number of digits after
                // the decimal-point character is equal to the precision specification. 
                // If the precision is missing, it is taken as 6; if the precision is zero 
                // and the # flag is not specified, no decimal-point character appears. 
                // If a decimal-point character appears, at least one digit appears before it. 
                // The value is rounded to the appropriate number of digits.
                //
                // A double argument representing an infinity is converted in one of the 
                // styles [-]inf or [-]infinity  which style is implementation-defined. 
                // A double argument representing a NaN is converted in one of the styles
                // [-]nan or [-]nan(n-char-sequence)  which style, and the meaning of
                // any n-char-sequence, is implementation-defined. The F conversion specifier
                // produces INF, INFINITY, or NAN instead of inf, infinity, or nan,
                // respectively.)

                FcvtBuf(dValue, nPrecision, &nDecimalPoint, &nSign, pBufferCvt);
                nBufferLength = (int)Strlen(pBufferCvt);

                // If the 'alternative form' is set, then always show a decimal.
                if(fd.mbAlternativeForm && (nDecimalPoint >= nBufferLength) && !bStripPointlessDecimal)
                    *--pCurrent = (char16_t)fd.mDecimalPoint;

                // Write the values that are after the decimal point.
                const char16_t* const pDecimalPoint = pBufferCvt + nDecimalPoint - 1;
                const char16_t*       pCurrentSource = pBufferCvt + nBufferLength - 1;

                if((pCurrentSource - pDecimalPoint) > nPrecision) // If dValue is very small, this may be true.
                    pCurrentSource = pDecimalPoint + nPrecision;

                while(pCurrentSource > pDecimalPoint)
                {
                    char16_t c;

                    if((pCurrentSource >= pBufferCvt) && (pCurrentSource <= (pBufferCvt + nBufferLength)))
                        c = *pCurrentSource;
                    else
                        c = '0';

                    if(c != '0') // As we move right to left, as soon as we encounter a non-'0', we are done with trialing zeroes.
                        bStripTrailingZeroes = false;

                    if((c != '0') || !bStripTrailingZeroes)
                        *--pCurrent = c;
                    --pCurrentSource;
                }

                // Write the decimal point.
                if(*pCurrent || !bStripPointlessDecimal) // If bStripPointlessDecimal is true, then draw decimal only if there is something after it.
                {
                    if(nDecimalPoint < nBufferLength) // The standard specifies to not write the decimal point if the precision is zero. 
                        *--pCurrent = (char16_t)fd.mDecimalPoint;
                }

                // Write the values that are before the decimal point.
                if(nDecimalPoint > 0) // If there is any integral part to this number...
                {
                    int nDigitCount = 0;
                    pCurrentSource = pBufferCvt + nDecimalPoint;

                    while(pCurrentSource > pBufferCvt)
                    {
                        *--pCurrent = *--pCurrentSource;
                        ++nDigitCount;

                        if((fd.mbDisplayThousands) && (pCurrentSource > pBufferCvt) && ((nDigitCount % 3) == 0))
                            *--pCurrent = (char16_t)fd.mThousandsSeparator;
                    }
                }
                else
                    *--pCurrent = '0'; // Write the "0" before the decimal point, as in "0.1234".
                break;
            } // case f:
        } // switch

        // Write a sign character.
        if(nSign)
            *--pCurrent = '-';
        else if(fd.mSign == kSignMinusPlus)
            *--pCurrent = '+';
        else if(fd.mSign == kSignSpace)
            *--pCurrent = ' ';

        // Write leading spaces.
        if(fd.mAlignment == kAlignmentRight)
        {
            // Write in any leading spaces as required by the width specifier (or the zero fill alignment option). 
            int nWidth = (int)(intptr_t)(pBufferEnd - pCurrent);

            while(nWidth < fd.mnWidth)
            {
                *--pCurrent = (char16_t)' ';
                ++nWidth;
            }
        }

        pResult = pCurrent;
    }

    return pResult;
}

int VprintfCore(WriteFunction16 pWriteFunction16, void* EA_RESTRICT pWriteFunctionContext16, const char16_t* EA_RESTRICT pFormat, va_list arguments)
{
    const char16_t*    pFormatCurrent = pFormat;   // Current position within entire format string.
    const char16_t*    pFormatSpec;                // Current format specification (e.g. "%3.2f").
    FormatData         fd;
    int                nWriteCount;
    int                nWriteCountSum = 0;
    int                nWriteCountCurrent;
    char16_t           pBuffer[kConversionBufferSize + 1]; // The +1 isn't necessary but placates code analysis tools.
    char16_t* const    pBufferEnd = pBuffer + kConversionBufferSize;
    const char16_t*    pBufferData = NULL;         // Where within pBuffer the data we are interested in begins.
    long               lValue = 0;
    unsigned long      ulValue = 0;
    long long          llValue = 0;
    unsigned long long ullValue = 0;

    pWriteFunction16(NULL, 0, pWriteFunctionContext16, kWFSBegin);

    // We walk through the format string and echo characters to the output until we
    // come across a % specifier, at which point we process it and then move on as before.
    while(*pFormatCurrent)
    {
        // Find the next format specification (or end of the string).
        pFormatSpec = pFormatCurrent;
        while(*pFormatSpec && (*pFormatSpec != '%'))
            ++pFormatSpec;

        // Write out non-formatted text
        nWriteCount = (int)(pFormatSpec - pFormatCurrent);
        if(nWriteCount)
        {
            if(pWriteFunction16(pFormatCurrent, (size_t)nWriteCount, pWriteFunctionContext16, kWFSIntermediate) == -1)
                goto FunctionError; // This is an error; not the same as running out of space.
            nWriteCountSum += nWriteCount;
            pFormatCurrent = pFormatSpec;
        }

        if(*pFormatSpec)
        {
            pFormatCurrent = ReadFormat16(pFormatSpec, &fd, &arguments);

            switch(fd.mnType)
            {
                case 'd':    // These are signed values.
                case 'i':    // The standard specifies that 'd' and 'i' are identical.
                {
                    if(fd.mModifier == kModifierLongLong)
                        llValue = va_arg(arguments, long long); // If the user didn't pass a long long, unexpected behaviour will occur.
                    else if((fd.mModifier == kModifierLong) || (fd.mModifier == kModifierLongDouble)) // It is questionable whether we should allow %Ld here as we do. The standard doesn't define this behaviour.
                        lValue = va_arg(arguments, long);
                    else if(fd.mModifier == kModifierInt64)
                    {
                        if(sizeof(int64_t) == sizeof(long))
                        {
                            // fd.mModifier == kModifierLong; -- Not necessary, as the logic below doesn't need this.
                            lValue = va_arg(arguments, long);
                        }
                        else if(sizeof(int64_t) == sizeof(long long))
                        {
                            fd.mModifier = kModifierLongLong;
                            llValue = va_arg(arguments, long long);
                        }
                    }
                    else if(fd.mModifier == kModifierInt128)
                    {
                        if(sizeof(int64_t) < sizeof(long long)) // If long long is 128 bits... (we don't test sizeof(int128_t) because there may be no such thing. Hopefully there is no int96_t.
                            llValue = va_arg(arguments, long long);
                        else
                        {
                            // The user wants to print a 128 bit value but there is no built-in type to support this.
                            // For the time being, we simply use only 64 bits of data.
                            llValue = va_arg(arguments, long long);
                            llValue = va_arg(arguments, long long);
                        }
                    }
                    else // else we have kModifierChar, kModifierShort, kModifierInt8, kModifierInt16, kModifierInt32.
                    {
                        lValue = va_arg(arguments, int);
                        if((fd.mModifier == kModifierShort) || (fd.mModifier == kModifierInt16))
                            lValue = (long)(signed short)lValue; // We carefully do our casting here in order to preserve intent.
                        else if((fd.mModifier == kModifierChar) || (fd.mModifier == kModifierInt8))
                            lValue = (long)(signed char)lValue;  // We carefully do our casting here in order to preserve intent.
                    }

                    if(fd.mModifier == kModifierLongLong)
                    {
                        pBufferData = WriteLongLong16(fd, llValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }
                    else
                    {
                        pBufferData = WriteLong16(fd, lValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 'b': // 'b' means binary. This is a convenient extension that we provide.
                case 'o': // These are unsigned values.
                case 'u':
                case 'x':
                case 'X':
                {
                    if(fd.mModifier == kModifierLong)
                        ulValue = va_arg(arguments, unsigned long);
                    else if(fd.mModifier == kModifierLongLong)
                        ullValue = va_arg(arguments, unsigned long long);
                    else if(fd.mModifier == kModifierInt64)
                    {
                        if(sizeof(uint64_t) == sizeof(unsigned long))
                        {
                            // fd.mModifier == kModifierLong; -- Not necessary, as the logic below doesn't need this.
                            ulValue = va_arg(arguments, unsigned long);
                        }
                        else if(sizeof(uint64_t) == sizeof(unsigned long long))
                        {
                            fd.mModifier = kModifierLongLong;
                            ullValue = va_arg(arguments, unsigned long long);
                        }
                    }
                    else if(fd.mModifier == kModifierInt128)
                    {
                        if(sizeof(uint64_t) < sizeof(unsigned long long)) // If long long is 128 bits... (we don't test sizeof(int128_t) because there may be no such thing. Hopefully there is no int96_t.
                            ullValue = va_arg(arguments, unsigned long long);
                        else
                        {
                            // The user wants to print a 128 bit value but there is no built-in type to support this.
                            // For the time being, we simply use only 64 bits of data.
                            #ifdef EA_SYSTEM_BIG_ENDIAN
                                     (void)va_arg(arguments, unsigned long long);
                                ullValue = va_arg(arguments, unsigned long long);
                            #else
                                ullValue = va_arg(arguments, unsigned long long);
                                     (void)va_arg(arguments, unsigned long long);
                            #endif
                        }
                    }
                    else // else we have kModifierChar, kModifierShort, kModifierInt8, kModifierInt16, kModifierInt32.
                    {
                        ulValue = va_arg(arguments, unsigned int);
                        if((fd.mModifier == kModifierShort) || (fd.mModifier == kModifierInt16))
                            ulValue = (unsigned long)(unsigned short)ulValue; // We carefully do our casting here in order to preserve intent.
                        else if((fd.mModifier == kModifierChar) || (fd.mModifier == kModifierInt8))
                            ulValue = (unsigned long)(unsigned char)ulValue;  // We carefully do our casting here in order to preserve intent.
                    }

                    // Now do the actual writing of the data.
                    if(fd.mModifier == kModifierLongLong)
                    {
                        pBufferData = WriteLongLong16(fd, (long long)ullValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }
                    else
                    {
                        pBufferData = WriteLong16(fd, (long)ulValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 'e':
                case 'E':
                case 'f':
                case 'F':
                case 'g':
                case 'G':
                case 'a': // See the C99 standard, section 7.19.6.1.8, for details on 'a' formatting.
                case 'A':
                {
                    // Since on most systems long double is the same as double, it's really no big deal to just work
                    // with long double, much like we do with long int instead of int above.
                    double dValue;

                    if(fd.mModifier == kModifierLongDouble)
                    {
                        dValue = va_arg(arguments, double);
                    }
                    else
                    {
                        dValue = va_arg(arguments, double);
                    }

                    pBufferData = WriteDouble16(fd, dValue, pBufferEnd);

                    if(!pBufferData)
                        goto FormatError;

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 's':
                case 'S':
                {
                    int stringTypeSize;

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:         // If the user specified %I8s or %I8S
                        case kModifierChar:         // If the user specified %hs or %hS or kModifierWChar was chosen implicitly for other reasons.
                            stringTypeSize = 1;
                            break;

                        case kModifierInt16:        // If the user specified %I16s or %I16S
                            stringTypeSize = 2;
                            break;

                        case kModifierInt32:        // If the user specified %I32s or %I32S
                            stringTypeSize = 4;
                            break;

                        case kModifierWChar:        // If the user specified %ls or %lS or kModifierWChar was chosen implicitly for other reasons.
                            stringTypeSize = sizeof(wchar_t);
                            break;

                        default:                    // If the user specified %I64s or %I64S or another invalid size.
                            goto FormatError;
                    }

                    switch(stringTypeSize)
                    {
                        case 1:
                        {
                            const char8_t* pBufferData8 = va_arg(arguments, char8_t*);

                            if(!pBufferData8)
                                pBufferData8 = kStringNull8;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char8_t*       pBufferCurrent = pBufferData8;
                                const char8_t* const pBufferMax = pBufferData8 + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData8);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char8_t* pBufferCurrent = pBufferData8;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData8);
                            }

                            if(nWriteCount >= kConversionBufferSize)
                                goto FormatError;

                            nWriteCount = Strlcpy(pBuffer, pBufferData8, kConversionBufferSize, (unsigned)nWriteCount);

                            if(nWriteCount < 0)
                            {
                                pBuffer[0] = 0;
                                goto FormatError;
                            }

                            pBufferData = pBuffer;
                            break;
                        } // case 1

                        case 2:
                        {
                            pBufferData = va_arg(arguments, char16_t*);

                            if(!pBufferData)
                                pBufferData = kStringNull16;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char16_t*       pBufferCurrent = pBufferData;
                                const char16_t* const pBufferMax = pBufferData + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char16_t* pBufferCurrent = pBufferData;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData);
                            }
                            break;
                        } // case 2

                        case 4:
                        {
                            const char32_t* pBufferData32 = va_arg(arguments, char32_t*);

                            if(!pBufferData32)
                                pBufferData32 = kStringNull32;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char32_t*       pBufferCurrent = pBufferData32;
                                const char32_t* const pBufferMax = pBufferData32 + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData32);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char32_t* pBufferCurrent = pBufferData32;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData32);
                            }

                            if(nWriteCount >= kConversionBufferSize)
                                goto FormatError;

                            nWriteCount = Strlcpy(pBuffer, pBufferData32, kConversionBufferSize, (unsigned)nWriteCount);

                            if(nWriteCount < 0)
                            {
                                pBuffer[0] = 0;
                                goto FormatError;
                            }

                            pBufferData = pBuffer;
                            break;
                        } // case 4

                    } // switch(stringTypeSize)

                    break;
                } // case 's'

                case 'n': // %n %hn %ln %lln %I64n %I32n %I16n, %I8n, %jn, %tn, %zn etc.
                {
                    // In this case, we write the number of chars written so far to the passed in argument.
                    void* pCountBufferData = va_arg(arguments, void*);

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:
                        case kModifierChar:
                            *(char*)pCountBufferData = (char)nWriteCountSum;
                            break;

                        case kModifierInt16:
                        case kModifierShort:
                            *(int16_t*)pCountBufferData = (int16_t)nWriteCountSum;
                            break;

                        case kModifierInt32:
                            *(int32_t*)pCountBufferData = (int32_t)nWriteCountSum;
                            break;

                        case kModifierInt64:
                            *(int64_t*)pCountBufferData = (int32_t)nWriteCountSum;
                            break;

                        case kModifierLong:
                            *(long*)pCountBufferData = (long)nWriteCountSum;
                            break;

                        case kModifierLongLong:
                            *(long long*)pCountBufferData = (long long)nWriteCountSum;
                            break;

                        case kModifierPtrdiff_t:
                            *(ptrdiff_t*)pCountBufferData = (ptrdiff_t)nWriteCountSum;
                            break;

                        case kModifierSize_t:
                            *(size_t*)pCountBufferData = (size_t)nWriteCountSum;
                            break;

                        case kModifierMax_t:
                            *(intmax_t*)pCountBufferData = (intmax_t)nWriteCountSum;
                            break;

                        case kModifierNone:
                        default:
                            *(int*)pCountBufferData = (int)nWriteCountSum;
                            break;
                    }
                    continue; // Intentionally continue instead break.
                } // case 'n'

                case 'c':
                case 'C':
                {
                    int charTypeSize;

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:         // If the user specified %I8c or %I8c
                        case kModifierChar:         // If the user specified %hc or %hC or kModifierWChar was chosen implicitly for other reasons.
                            charTypeSize = 1;
                            break;

                        case kModifierInt16:        // If the user specified %I16c or %I16C
                            charTypeSize = 2;
                            break;

                        case kModifierInt32:        // If the user specified %I32c or %I32C
                            charTypeSize = 4;
                            break;

                        case kModifierWChar:        // If the user specified %lc or %lC or kModifierWChar was chosen implicitly for other reasons.
                            charTypeSize = sizeof(wchar_t);
                            break;

                        default:                    // If the user specified %I64c or %I64C or another invalid size.
                            goto FormatError;
                    }

                    // In some cases, we are losing data here or doing an improper or incomplete encoding conversion.
                    switch(charTypeSize)
                    {
                        case 1:
                        {
                            const char8_t c8 = (char8_t)va_arg(arguments, int); // We make the assumption here that sizeof(char16_t) is <= sizeof(int) and thus that a char16_t argument was promoted to int.
                            pBuffer[0] = (char16_t)(uint8_t)c8;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }

                        case 2:
                        {
                            const char16_t c16 = (char16_t)va_arg(arguments, unsigned int);
                            pBuffer[0] = (char16_t)c16;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }

                        case 4:
                        {
                            const char32_t c32 = (char32_t)va_arg(arguments, unsigned int);
                            pBuffer[0] = (char16_t)c32;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }
                    }

                    break;
                } // case 'c'

                case '%':
                {
                    // In this case we just write a single '%' char to the output.
                    pBuffer[0] = '%';
                    pBufferData = pBuffer;
                    nWriteCount = 1;
                    break;
                }

                case kFormatError:
                default:
                FormatError:
                    // We do what many printf implementations do here and simply print out the text
                    // as-is -- as if there wasn't any formatting specifier. This at least lets the
                    // user see what was (incorrectly) specified.
                    nWriteCount = (int)(pFormatCurrent - pFormatSpec);
                    nWriteCountSum += nWriteCount;

                    if(nWriteCount && (pWriteFunction16(pFormatSpec, (size_t)nWriteCount, pWriteFunctionContext16, kWFSIntermediate) == -1))
                        goto FunctionError; // This is an error; not the same as running out of space.
                    continue; // Try to continue displaying further data.
            }

            nWriteCountCurrent = nWriteCount; // We will write at least as much nWriteCount, possibly more if the format specified a specific width.

            // If the formatted data is right aligned, prefix the output with the appropriate data.
            if(fd.mAlignment != kAlignmentLeft)
            {
                char16_t nFill;

                if(fd.mAlignment == kAlignmentZeroFill)
                {
                    nFill = '0';

                    if(pBufferData && ((*pBufferData == '+') || (*pBufferData == '-') || (*pBufferData == ' ')))
                    {    // Skip zero fill for leading sign character.
                        if(pWriteFunction16(pBufferData, 1, pWriteFunctionContext16, kWFSIntermediate) == -1)
                            goto FunctionError; // This is an error; not the same as running out of space.
                        --nWriteCount;
                        ++pBufferData;
                    }
                }
                else
                    nFill = ' ';

                while(nWriteCountCurrent < fd.mnWidth)
                {
                    if(pWriteFunction16(&nFill, 1, pWriteFunctionContext16, kWFSIntermediate) == -1)
                        goto FunctionError; // This is an error; not the same as running out of space.
                    ++nWriteCountCurrent;
                }
            }

            if(nWriteCount && (pWriteFunction16(pBufferData, (size_t)nWriteCount, pWriteFunctionContext16, kWFSIntermediate) == -1))
                goto FunctionError; // This is an error; not the same as running out of space.

            // If the formatted data is left aligned, suffix the output with the appropriate data.
            if(fd.mAlignment == kAlignmentLeft)
            {
                const char16_t nSpace = ' ';

                while(nWriteCountCurrent < fd.mnWidth)
                {
                    if(pWriteFunction16(&nSpace, 1, pWriteFunctionContext16, kWFSIntermediate) == -1)
                        goto FunctionError; // This is an error; not the same as running out of space.
                    ++nWriteCountCurrent;
                }
            }

            nWriteCountSum += nWriteCountCurrent;

        } // if(*pFormatSpec)

    } // while(*pFormatCurrent)

    pWriteFunction16(NULL, 0, pWriteFunctionContext16, kWFSEnd);
    return nWriteCountSum;

FunctionError:
    pWriteFunction16(NULL, 0, pWriteFunctionContext16, kWFSEnd);
    return -1;
}

const char32_t* ReadFormat32(const char32_t* EA_RESTRICT pFormat, SprintfLocal::FormatData* EA_RESTRICT pFormatData, va_list* EA_RESTRICT pArguments)
{
    using namespace SprintfLocal;

    const char32_t*   pFormatCurrent = pFormat;
    Alignment      alignmentNonZeroFill = kAlignmentLeft; // We have a chicken and egg problem in that the zero-fill alignment may or may not be ignored. So we save the value here for what the alignment would be if zero-fill needs to be ignored.
    FormatData     fd;
    char32_t          c;

    // Check for "%%". This is a quick test for early exit.
    if((c = *++pFormatCurrent) == '%')    // If the user specified "%%"...
    {
        fd.mnType = '%';
        *pFormatData = fd;    // pFormatData->mnType = '%'; Consider instead using just this line of code.
        return pFormatCurrent + 1;
    }

    // Check for flags field
    for(; ; (c = *++pFormatCurrent)) // Check for one or more flags ('-', '+', ' ', '#', or '0')
    {
        switch(c)
        {
            case '-': // '-' controls alignment, not the +/- sign before numbers.
                fd.mAlignment = kAlignmentLeft;
                break;

            case '+':
                fd.mSign = kSignMinusPlus;
                break;

            case ' ':    // The C99 language states (7.19.6.1.6): "If the space and + flags both appear, the space flag is ignored."
                if(fd.mSign != kSignMinusPlus)
                   fd.mSign  = kSignSpace;
                break;

            case '#':    // The C99 standard states (7.19.6.1.6): The result is converted to an "alternative form."
                fd.mbAlternativeForm = true; 
                break;

            case '\'':   // Non-standard but common extension. e.g. http://developer.apple.com/library/mac/#documentation/Darwin/Reference/ManPages/man3/printf.3.html
                fd.mbDisplayThousands = true;
                break;

            case '0':    // The C99 standard states (7.19.6.1.6): If the 0 and - flags both appear, the 0 flag is ignored. For d, i, o, u, x, and X conversions, if a precision is specified, the 0 flag is ignored. For other conversions, the behavior is undefined.
                if(fd.mAlignment != kAlignmentLeft)     // Note that '0' is a flag (which can appear in any order) and not part of the number. This is a common misconception.
                {
                    if(fd.mAlignment != kAlignmentZeroFill) // The C99 standard says that for string fields, 0 fill means space fill.
                        alignmentNonZeroFill = fd.mAlignment;
                    fd.mAlignment  = kAlignmentZeroFill;
                }
                break;

            default:
                goto EndFlagCheck; // C/C++ unfortunately don't provide an efficient mechanism to break from multiple loops other than 'goto'. We could avoid the goto with alternative logic, but that would be less efficient.
        }
    }
    EndFlagCheck:

    // Check for width field. 
    // The C99 standard states (7.19.6.1.5): A field width, or precision, or both, may be 
    // indicated by an asterisk. In this case, an int argument supplies the field width or 
    // precision. The arguments specifying field width, or precision, or both, shall appear 
    // (in that order) before the argument (if any) to be converted. A negative field 
    // width argument is taken as a - flag followed by a positive field width. 
    // A negative precision argument is taken as if the precision were omitted.
    if(c == '*')
    {
        fd.mnWidth = va_arg(*pArguments, int);
        if(fd.mnWidth < 0)
        {
            fd.mAlignment = kAlignmentLeft; // Pretend that a '-' flag was applied, as specified by the standard.
            fd.mnWidth    = -fd.mnWidth;
        }
        c = *++pFormatCurrent;
    }
    else
    {
        // Read the width numerical value. We don't do error checking here as it 
        // would incur a performance penalty that just isn't worth it to us.
        while(((unsigned)(c - '0')) < 10)    // Don't call isdigit() here because that might cause a data cache miss.
        {
            fd.mnWidth = (int)((fd.mnWidth * 10) + (c - '0')); // Consider if there is any way to make this loop more 
            c = *++pFormatCurrent;                             // efficient by reducing multiplies, etc.
        }
    }

    if(fd.mnWidth > kMaxWidth)
    {
        // Note that we leave fd.mnType as zero, indicating an error.
        *pFormatData = fd; // pFormatData->mnType = 0; Consider instead using just this line of code.
        return pFormatCurrent + 1;
    }

    // Check for precision field.
    // An optional precision that gives the minimum number of digits to appear for the 
    // d, i, o, u, x, and X conversions, the number of digits to appear after the decimal-point
    // character for a, A, e, E, f, and F conversions, the maximum number of significant
    // digits for the g and G conversions, or the maximum number of bytes to be written for
    // s conversions. The precision takes the form of a period (.) followed either by an
    // asterisk * (described later) or by an optional decimal integer; if only the period 
    // is specified, the precision is taken as zero. If a precision appears with any other
    // conversion specifier, the behavior is undefined.
    if(c == (char32_t)pFormatData->mDecimalPoint) // If precision is specified...
    {
        if((c = *++pFormatCurrent) == '*') // If the precision is set as a value passed in as an argument...
        {
            fd.mnPrecision = va_arg(*pArguments, int);
            if(fd.mnPrecision < 0)
                fd.mnPrecision = 0;
            c = *++pFormatCurrent;
        }
        else
        {
            fd.mnPrecision = 0;
            while(((unsigned)(c - '0')) < 10) // Don't call isdigit() here because that might cause a data cache miss.
            {
                // Consider doing error checking 
                fd.mnPrecision = (int)((fd.mnPrecision * 10) + (c - '0'));
                c = *++pFormatCurrent;
            }
        }
    }

    // Check for length modifier field. C99 standard section 7.19.6.1.7.
    // We support the following modifiers, which include non-standard integer size-specific modifiers.
    //     hh, h, l, ll, I8, I16, I32, I64, I128
    bool bModifierPresent = true; // True until proven false below.

    switch(c)
    {
        case 'h':
            if(pFormatCurrent[1] == 'h') // If the user specified %hh ...
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a signed char or unsigned char argument (the argument will have been promoted according to the integer promotions, but its value shall be converted to signed char or unsigned char before printing); or that a following n conversion specifier applies to a pointer to a signed char argument.
                fd.mModifier = kModifierChar;
                c = *++pFormatCurrent;
            }
            else // Else the user specified just %h
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a short int or unsigned short int argument (the argument will have been promoted according to the integer promotions, but its value shall be converted to short int or unsigned short int before printing); or that a following n conversion specifier applies to a pointer to a short int argument.
                fd.mModifier = kModifierShort;
            }
            break;

        case 'l': // Check for ell (not one).
            if(pFormatCurrent[1] == 'l') // If the user specified %ll ...
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a long long int or unsigned long long int argument; or that a following n conversion specifier applies to a pointer to a long long int argument.
                fd.mModifier = kModifierLongLong;
                c = *++pFormatCurrent;
            }
            else // Else the user specified just %l
            {
                // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a long int or unsigned long int argument; that a following n conversion specifier applies to a pointer to a long int argument; that a following c conversion specifier applies to a wint_t argument; that a following s conversion specifier applies to a pointer to a wchar_t argument; or has no effect on a following a, A, e, E, f, F, g, or G conversion specifier.
                fd.mModifier = kModifierLong;
            }
            break;

        case 'q': 
            // BSD-based OS's use %q to indicate "quad int", which is the same as "long long". We need to support it because iPhone's C99 headers define PRId64 as "qd". 
            fd.mModifier = kModifierLongLong;
            break;

        case 'j':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to an intmax_t or uintmax_t argument; or that a following n conversion specifier applies to a pointer to an intmax_t argument.
            fd.mModifier = kModifierMax_t;
            break;

        case 'z':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a size_t or the corresponding signed integer type argument; or that a following n conversion specifier applies to a pointer to a signed integer type corresponding to size_t argument.
            fd.mModifier = kModifierSize_t;
            break;

        case 't':
            // Specifies that a following d, i, o, u, x, or X conversion specifier applies to a ptrdiff_t or the corresponding unsigned integer type argument; or that a following n conversion specifier applies to a pointer to a ptrdiff_t argument.
            fd.mModifier = kModifierPtrdiff_t;
            break;

        case 'L':
            // Specifies that a following a, A, e, E, f, F, g, or G conversion specifier applies to a long double argument.
            fd.mModifier = kModifierLongDouble;
            break;

        case 'I':
            if(pFormatCurrent[1] == '8') // If the user specified %I8 ...
            {
                fd.mModifier = kModifierInt8;
                c = *++pFormatCurrent; // Account for the '8' part of I8. We'll account for the 'I' part below for all formats.
            }
            else if((pFormatCurrent[1] == '1') && (pFormatCurrent[2] == '6'))
            {
                fd.mModifier = kModifierInt16;                    
                c = *(pFormatCurrent += 2);
            }
            else if((pFormatCurrent[1] == '3') && (pFormatCurrent[2] == '2'))
            {
                fd.mModifier = kModifierInt32;                    
                c = *(pFormatCurrent += 2);
            }
            else if((pFormatCurrent[1] == '6') && (pFormatCurrent[2] == '4'))
            {
                fd.mModifier = kModifierInt64;                    
                c = *(pFormatCurrent += 2); // Account for the '64' part of I64. We'll account for the 'I' part below for all formats.
            }
            else if((pFormatCurrent[1] == '1') && (pFormatCurrent[2] == '2') && (pFormatCurrent[3] == '8'))
            {
                fd.mModifier = kModifierInt128;                    
                c = *(pFormatCurrent += 3);
            }
            else // Else the specified modifier was invalid.
            {
                // Note that we leave fd.mnType as zero, indicating an error.
                *pFormatData = fd; // pFormatData->mnType = kFormatError; // Consider instead using just this line of code.
                return pFormatCurrent + 1;
            }
            break;

        default:
            bModifierPresent = false;
    }

    if(bModifierPresent)
        c = *++pFormatCurrent; // Move the pointer past the format (e.g. the 'f' in "%3.1f")

    // Read the conversion type. This must be present.
    fd.mnType = (int)c;

    switch(c)
    {
        case 'b': // unsigned binary. This is a convenient extension that we add.
        case 'd': // signed
        case 'i': // signed
        case 'u': // unsigned
        case 'o': // unsigned
        case 'x': // unsigned
        case 'X': // unsigned
            if(fd.mnPrecision == kNoPrecision)
                fd.mnPrecision = 1;
            else if(fd.mAlignment == kAlignmentZeroFill)
                fd.mAlignment = kAlignmentRight;
            break;

        case 'g':
        case 'G':
            if(fd.mnPrecision == 0) // For %g, if the precision is zero, it is taken as 1.
               fd.mnPrecision = 1;
            // fall through
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'a':  // See the C99 standard, section 7.19.6.1.8, for details on 'a' formatting.
        case 'A':
            if(fd.mnPrecision == kNoPrecision)
               fd.mnPrecision = 6;    // The C99 standard explicitly states that this defaults to 6.
            break;

        case 'p':
            if(sizeof(void*) == 2)
                fd.mModifier = kModifierInt16;
            else if(sizeof(void*) == 4)
                fd.mModifier = kModifierInt32;
            else
                fd.mModifier = kModifierInt64;
            fd.mnPrecision = sizeof(void*) / 4;  // This is 8 for a 32 bit pointer, 16 for a 64 bit pointer.
            fd.mnType      = 'x';

            // For the "alternative form" of x (or X) conversion, a nonzero result has 0x (or 0X) prefixed to it.
            // So if the user uses %#p, then the user gets something like 0x12345678, whereas otherwise the 
            // user gets just 12345678.

            break;

        case 'c': // We accept %hc, %c, %lc, %I8c, %I16c, %I32c (regular, regular, wide, char, char16_t, char32_t)
        case 'C': // We accept %hC, %C, %lC, %I8C, %I16C, %I32C (regular, wide,    wide, char, char16_t, char32_t)
        case 's': // We accept %hs, %s, %ls, %I8s, %I16s, %I32s (regular, regular, wide, char, char16_t, char32_t)
        case 'S': // We accept %hS, %S, %lS, %I8s, %I16s, %I32s (regular, wide,    wide, char, char16_t, char32_t)
            // If the user specified zero-fill above, then it is a mistake and we 
            // need to use spaces instead. So we restore the fallback alignment.
            if(fd.mAlignment == kAlignmentZeroFill)
                fd.mAlignment = alignmentNonZeroFill;

            // Microsoft's library goes against the standard: %s is 
            // interpreted to mean char string but instead is interpreted 
            // to be either char or wchar_t depending on what the output
            // text format is. This is non-standard but has the convenience
            // of allowing users to migrate between char and wchar_t usage
            // more easily. So we allow EASPRINTF_MS_STYLE_S_FORMAT to control this.
            if(fd.mModifier == kModifierShort)
                fd.mModifier = kModifierChar;
            else if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierNone) // If the user hasn't already specified, for example %I16.
            {
                #if EASPRINTF_MS_STYLE_S_FORMAT
                    if(c == 's')
                        fd.mModifier = kModifierWChar;
                    else
                        fd.mModifier = kModifierChar;
                #else
                    if((c == 's') || (c == 'c'))
                        fd.mModifier = kModifierChar;
                    else
                        fd.mModifier = kModifierWChar;
                #endif
            }
            //else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            //{
            //    EA_FAIL_MSG("Printf: Invalid %s modifier");
            //}
            break;

        case 'n':
            // The argument shall be a pointer to signed integer into which is written the 
            // number of characters written to the output stream so far by this call to printf. 
            // No argument is converted, but one is consumed. If the conversion specification 
            // includes any flags, a field width, or a precision, the behavior is undefined.

            // We don't really have anything to do here, as this function is merely reading
            // the format and not acting on it. The caller will act on this appropriately.
            break;
    }

    // If the field width is too long and it's not a string field...
    if((fd.mnPrecision > kMaxPrecision) && (fd.mnPrecision != kNoPrecision) && ((fd.mnType != 's') && (fd.mnType != 'S')))
        fd.mnType = kFormatError;

    // Note that at his point we haven't read the argument corresponding to the formatted value. 
    // We save this for the parent function, as otherwise we'd need some kind of union here to
    // hold all value types.
    *pFormatData = fd;
    return pFormatCurrent + 1;
}

char32_t* WriteLong32(const SprintfLocal::FormatData& fd, long lValue, char32_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    unsigned long       ulValue = (unsigned long)lValue;
    unsigned int  nBase;
    unsigned int  nShift = 0;
    unsigned int  nAnd = 0;
    Sign          sign = kSignNone;
    char32_t*        pCurrent = pBufferEnd;
    int           nDigitCount = 0;
    int           nDigitCountSum = fd.mnPrecision;
    bool          bNegative = false;

    *--pCurrent = 0;

    if((lValue > 0) || (fd.mnPrecision > 0) || fd.mbAlternativeForm)
    {
        // Do initial setup. 
        switch(fd.mnType)
        {
            case 'b': // Binary (this is non-standard, though many would like it to be so)
                nBase  = 2;
                nShift = 0x01;
                nAnd   = 0x01;
                break;

            case 'o': // Octal
                nBase  = 8;
                nShift = 0x03;
                nAnd   = 0x07;
                break;

            case 'd': // Decimal (signed)
            case 'i': // i and d are defined by the standard to be the same.
            default:
                nBase = 10;
                sign  = fd.mSign;
                if(lValue < 0)
                {
                    ulValue   = (unsigned long)-lValue;
                    bNegative = true;
                }
                break;

            case 'u': // Decimal (unsigned)
                nBase = 10;
                break;

            case 'x': // Hexidecimal
            case 'X':
                nBase  = 16;
                nShift = 0x04;
                nAnd   = 0x0f;
                break;
        }

        // Write the individual digits.
        // To do: Use the optimization in EAString.cpp's X64toaCommon10 function 
        // to significantly improve writing base 10 strings. 
        // Optimization: Replace the % and / below with >> and & for cases where
        // we can do this (i.e. nBase = even power of two).
        do
        {
            int nDigit;

            if(nBase == 10)
            {
                nDigit = (int)(ulValue % nBase);
                ulValue /= nBase;
            }
            else // Else take faster pathway.
            {
                nDigit = (int)(ulValue & nAnd);
                ulValue >>= nShift;
            }

            if(nDigit < 10)
                nDigit = '0' + nDigit;
            else
            {
                nDigit -= 10;
                if(fd.mnType == 'x')
                    nDigit = 'a' + nDigit;
                else
                    nDigit = 'A' + nDigit;
            }

            *--pCurrent = (char32_t)nDigit;
            ++nDigitCount;

            if((nBase == 10) && (fd.mbDisplayThousands) && (ulValue > 0) && (((nDigitCount + 1) % 4) == 0))
            {
                *--pCurrent = (char32_t)fd.mThousandsSeparator;
                ++nDigitCount; // Even though the thousands separator isn't strictly a digit, it counts towards the space used by the number, which is what matters here.
            }
        } while(ulValue > 0);

        // For octal mode, the standard specifies that when 'alternative form' is enabled, 
        // the number is prefixed with a zero. This is like how the C language interprets 
        // integers that begin with zero as octal. 
        if((nBase == 8) && fd.mbAlternativeForm && (*pCurrent != (char32_t)'0'))
        {
            *--pCurrent = (char32_t)'0';
            ++nDigitCount;
        }

        // Calculate any leading zeroes required by the 'zero fill' alignment option.
        if(fd.mAlignment == kAlignmentZeroFill) // If we are to precede the number with zeroes...
        {
            if(bNegative || (sign != kSignNone))
                nDigitCountSum = fd.mnWidth - 1; // Take into account the leading sign that we'll need to write.
            else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
                nDigitCountSum = fd.mnWidth - 2; // Take into account the leading "0x" that we'll need to write.
            else
                nDigitCountSum = fd.mnWidth;
        }

        // Write in any leading zeroes as required by the precision specifier(or the zero fill alignment option). 
        while(nDigitCount < nDigitCountSum)
        {
            *--pCurrent = (char32_t)'0';
            ++nDigitCount;
        }

        // Potentially add the sign prefix, which might be either nothing, '-', '+', or ' '.
        if(nBase == 10) // Signs can only apply to decimal types.
        {
            if((fd.mnType == 'd') || (fd.mnType == 'i')) // The standard seems to say that only signed decimal types can have signs.
            {
                if(bNegative)
                    *--pCurrent = (char32_t)'-';
                else if(fd.mSign == kSignMinusPlus)
                    *--pCurrent = (char32_t)'+';
                else if(fd.mSign == kSignSpace)
                    *--pCurrent = (char32_t)' ';
            }
        }
        else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
        {
            // Add the leading 0x, 0X, 0b, or 0B (for our binary extension).
            *--pCurrent = (char32_t)fd.mnType;
            *--pCurrent = (char32_t)'0';
        }
    }

    return pCurrent;
}

char32_t* WriteLongLong32(const SprintfLocal::FormatData& fd, long long lValue, char32_t* EA_RESTRICT pBufferEnd)
{
    using namespace SprintfLocal;

    unsigned long long       ulValue = (unsigned long long)lValue;
    unsigned int  nBase;
    unsigned int  nShift = 0;
    unsigned int  nAnd = 0;
    Sign          sign = kSignNone;
    char32_t*        pCurrent = pBufferEnd;
    int           nDigitCount = 0;
    int           nDigitCountSum = fd.mnPrecision;
    bool          bNegative = false;

    *--pCurrent = 0;

    if((lValue > 0) || (fd.mnPrecision > 0) || fd.mbAlternativeForm)
    {
        // Do initial setup. 
        switch(fd.mnType)
        {
            case 'b': // Binary (this is non-standard, though many would like it to be so)
                nBase  = 2;
                nShift = 0x01;
                nAnd   = 0x01;
                break;

            case 'o': // Octal
                nBase  = 8;
                nShift = 0x03;
                nAnd   = 0x07;
                break;

            case 'd': // Decimal (signed)
            case 'i': // i and d are defined by the standard to be the same.
            default:
                nBase = 10;
                sign  = fd.mSign;
                if(lValue < 0)
                {
                    ulValue   = (unsigned long long)-lValue;
                    bNegative = true;
                }
                break;

            case 'u': // Decimal (unsigned)
                nBase = 10;
                break;

            case 'x': // Hexidecimal
            case 'X':
                nBase  = 16;
                nShift = 0x04;
                nAnd   = 0x0f;
                break;
        }

        // Write the individual digits.
        // To do: Use the optimization in EAString.cpp's X64toaCommon10 function 
        // to significantly improve writing base 10 strings. 
        // Optimization: Replace the % and / below with >> and & for cases where
        // we can do this (i.e. nBase = even power of two).
        do
        {
            int nDigit;

            if(nBase == 10)
            {
                nDigit = (int)(ulValue % nBase);
                ulValue /= nBase;
            }
            else // Else take faster pathway.
            {
                nDigit = (int)(ulValue & nAnd);
                ulValue >>= nShift;
            }

            if(nDigit < 10)
                nDigit = '0' + nDigit;
            else
            {
                nDigit -= 10;
                if(fd.mnType == 'x')
                    nDigit = 'a' + nDigit;
                else
                    nDigit = 'A' + nDigit;
            }

            *--pCurrent = (char32_t)nDigit;
            ++nDigitCount;

            if((nBase == 10) && (fd.mbDisplayThousands) && (ulValue > 0) && (((nDigitCount + 1) % 4) == 0))
            {
                *--pCurrent = (char32_t)fd.mThousandsSeparator;
                ++nDigitCount; // Even though the thousands separator isn't strictly a digit, it counts towards the space used by the number, which is what matters here.
            }
        } while(ulValue > 0);

        // For octal mode, the standard specifies that when 'alternative form' is enabled, 
        // the number is prefixed with a zero. This is like how the C language interprets 
        // integers that begin with zero as octal. 
        if((nBase == 8) && fd.mbAlternativeForm && (*pCurrent != (char32_t)'0'))
        {
            *--pCurrent = (char32_t)'0';
            ++nDigitCount;
        }

        // Calculate any leading zeroes required by the 'zero fill' alignment option.
        if(fd.mAlignment == kAlignmentZeroFill) // If we are to precede the number with zeroes...
        {
            if(bNegative || (sign != kSignNone))
                nDigitCountSum = fd.mnWidth - 1; // Take into account the leading sign that we'll need to write.
            else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
                nDigitCountSum = fd.mnWidth - 2; // Take into account the leading "0x" that we'll need to write.
            else
                nDigitCountSum = fd.mnWidth;
        }

        // Write in any leading zeroes as required by the precision specifier(or the zero fill alignment option). 
        while(nDigitCount < nDigitCountSum)
        {
            *--pCurrent = (char32_t)'0';
            ++nDigitCount;
        }

        // Potentially add the sign prefix, which might be either nothing, '-', '+', or ' '.
        if(nBase == 10) // Signs can only apply to decimal types.
        {
            if((fd.mnType == 'd') || (fd.mnType == 'i')) // The standard seems to say that only signed decimal types can have signs.
            {
                if(bNegative)
                    *--pCurrent = (char32_t)'-';
                else if(fd.mSign == kSignMinusPlus)
                    *--pCurrent = (char32_t)'+';
                else if(fd.mSign == kSignSpace)
                    *--pCurrent = (char32_t)' ';
            }
        }
        else if(fd.mbAlternativeForm && ((nBase == 2) || (nBase == 16)))
        {
            // Add the leading 0x, 0X, 0b, or 0B (for our binary extension).
            *--pCurrent = (char32_t)fd.mnType;
            *--pCurrent = (char32_t)'0';
        }
    }

    return pCurrent;
}

char32_t* WriteDouble32(const SprintfLocal::FormatData& fd, double dValue, char32_t* pBufferEnd)
{
    using namespace SprintfLocal;

    // Check for nan or inf strings.
    if(IsNaN(dValue))
    {
        *--pBufferEnd = 0;
        if(fd.mnType >= 'a') // If type is f, e, g, a, and not F, E, G, A.
        {
            *--pBufferEnd = 'n';
            *--pBufferEnd = 'a';
            *--pBufferEnd = 'n';
        }
        else
        {
            *--pBufferEnd = 'N';
            *--pBufferEnd = 'A';
            *--pBufferEnd = 'N';
        }
        if(IsNeg(dValue))
            *--pBufferEnd = '-';
        return pBufferEnd;
    }
    else if(IsInf(dValue))
    {
        *--pBufferEnd = 0;
        if(fd.mnType >= 'a') // If type is f, e, g, a, and not F, E, G, A.
        {
            *--pBufferEnd = 'f';
            *--pBufferEnd = 'n';
            *--pBufferEnd = 'i';
        }
        else
        {
            *--pBufferEnd = 'F';
            *--pBufferEnd = 'N';
            *--pBufferEnd = 'I';
        }
        if(IsNeg(dValue))
            *--pBufferEnd = '-';
        return pBufferEnd;
    }

    // Regular processing.
    int       nType = fd.mnType;
    int       nPrecision = fd.mnPrecision;
    bool      bStripTrailingZeroes = false;      // If true, then don't write useless trailing zeroes, a with the three at the end of: "1.23000"
    bool      bStripPointlessDecimal = false;    // If true, then don't write a decimal point that has no digits after it, as with: "13."
    char32_t*    pResult = NULL;

    *--pBufferEnd = 0;

    if (fd.mnPrecision <= kConversionBufferSize) // If there is enough space for the data...
    {
        int      nDecimalPoint, nSign, nExponent;
        char32_t    pBufferCvt[kFcvtBufMaxSize]; pBufferCvt[0] = 0;
        int      nBufferLength;
        char32_t*   pCurrent = pBufferEnd;

        switch(fd.mnType)
        {
            default :
            case 'g':
            case 'G':
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted in
                // style f or e (or in style F or E in the case of a G conversion specifier), with
                // the precision specifying the number of significant digits. If the precision is
                // zero, it is taken as 1. The style used depends on the value converted; style e
                // (or E) is used only if the exponent resulting from such a conversion is less
                // than -4 or greater than or equal to the precision. Trailing zeros are removed
                // from the fractional portion of the result unless the # flag is specified; a
                // decimal-point character appears only if it is followed by a digit.
                // 
                // A double argument representing an infinity or NaN is converted in the style
                // of an f or F conversion specifier.

                // %g differs from %e how we pass nPrecision to EcvtBuf.
                EcvtBuf(dValue, nPrecision, &nDecimalPoint, &nSign, pBufferCvt);
                nExponent = nDecimalPoint - 1; // Exponent can be a positive, zero, or negative value.

                if(!fd.mbAlternativeForm)
                    bStripTrailingZeroes = true;
                bStripPointlessDecimal = true;

                if(!((nExponent < -4) || (nExponent >= nPrecision)))
                {
                    if(!false)
                    {
                        if(nExponent >= 0) // If there are any digits to the left of the decimal...
                            nPrecision -= (nExponent + 1);
                    }
                    goto FType;
                }

                if(nType == 'g')
                    nType = 'e';
                else
                    nType = 'E';
                goto EContinuation;
            } // case g:

            case 'e':
            case 'E':
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted in the
                // style [-]d.ddd edd, where there is one digit (which is nonzero if the
                // argument is nonzero) before the decimal-point character and the number of
                // digits after it is equal to the precision; if the precision is missing, it is 
                // taken as 6; if the precision is zero and the # flag is not specified, no decimal-point
                // character appears. The value is rounded to the appropriate number of digits.
                // The E conversion specifier produces a number with E instead of e
                // introducing the exponent. The exponent always contains at least two digits,
                // and only as many more digits as necessary to represent the exponent. If the
                // value is zero, the exponent is zero.
                // 
                // A double argument representing an infinity or NaN is converted in the style
                // of an f or F conversion specifier.

                EcvtBuf(dValue, nPrecision + 1, &nDecimalPoint, &nSign, pBufferCvt);
                nExponent = nDecimalPoint - 1; // Exponent can be a positive, zero, or negative value.
                if(dValue == 0) // Should we instead compare dValue to a very small value?
                    nExponent = 0; // In this case we are working with the value 0, which is always displayed as 0.???e+00

            EContinuation:
                nBufferLength = (int)Strlen(pBufferCvt);

                // Write the exponent digits, at least two of them.
                int nExponentAbs = abs(nExponent);
                while(nExponentAbs > 0)
                {
                    *--pCurrent = (char32_t)('0' + (nExponentAbs % 10));
                    nExponentAbs /= 10;
                }
                if(pCurrent >= (pBufferEnd - 1)) // The C99 standard states that at least two digits are present in the exponent, even if they are either or both zeroes.
                    *--pCurrent = '0';
                if(pCurrent >= (pBufferEnd - 1))
                    *--pCurrent = '0';

                // Write the decimal point sign, always + or -.
                if(nExponent >= 0)
                    *--pCurrent = '+';
                else
                    *--pCurrent = '-';

                // Write 'e' or 'E'.
                *--pCurrent = (char32_t)nType;

                // Write all digits but the first one.
                for(char32_t* pTemp = pBufferCvt + nBufferLength; pTemp > pBufferCvt + 1; )
                {
                    const char32_t c = *--pTemp;

                    if(c != '0') // As we move right to left, as soon as we encounter a non-'0', we are done with trialing zeroes.
                        bStripTrailingZeroes = false;
                    if((c != '0') || !bStripTrailingZeroes)
                        *--pCurrent = c;
                }

                // Write the decimal point.
                if((*pCurrent != (char32_t)nType) || !bStripPointlessDecimal) // If bStripPointlessDecimal is true, then draw decimal only if there are digits after it.
                {
                    if((nBufferLength > 1) || fd.mbAlternativeForm) // If the 'alternative form' is set, then always show a decimal.
                        *--pCurrent = (char32_t)fd.mDecimalPoint;
                }

                // Write the first digit.
                *--pCurrent = pBufferCvt[0];
                break;
            } // case e:

            case 'f':
            case 'F':
            FType:
            {
                // From section 7.19.6.1.8:
                // A double argument representing a floating-point number is converted to
                // decimal notation in the style [-]ddd.ddd, where the number of digits after
                // the decimal-point character is equal to the precision specification. 
                // If the precision is missing, it is taken as 6; if the precision is zero 
                // and the # flag is not specified, no decimal-point character appears. 
                // If a decimal-point character appears, at least one digit appears before it. 
                // The value is rounded to the appropriate number of digits.
                //
                // A double argument representing an infinity is converted in one of the 
                // styles [-]inf or [-]infinity  which style is implementation-defined. 
                // A double argument representing a NaN is converted in one of the styles
                // [-]nan or [-]nan(n-char-sequence)  which style, and the meaning of
                // any n-char-sequence, is implementation-defined. The F conversion specifier
                // produces INF, INFINITY, or NAN instead of inf, infinity, or nan,
                // respectively.)

                FcvtBuf(dValue, nPrecision, &nDecimalPoint, &nSign, pBufferCvt);
                nBufferLength = (int)Strlen(pBufferCvt);

                // If the 'alternative form' is set, then always show a decimal.
                if(fd.mbAlternativeForm && (nDecimalPoint >= nBufferLength) && !bStripPointlessDecimal)
                    *--pCurrent = (char32_t)fd.mDecimalPoint;

                // Write the values that are after the decimal point.
                const char32_t* const pDecimalPoint = pBufferCvt + nDecimalPoint - 1;
                const char32_t*       pCurrentSource = pBufferCvt + nBufferLength - 1;

                if((pCurrentSource - pDecimalPoint) > nPrecision) // If dValue is very small, this may be true.
                    pCurrentSource = pDecimalPoint + nPrecision;

                while(pCurrentSource > pDecimalPoint)
                {
                    char32_t c;

                    if((pCurrentSource >= pBufferCvt) && (pCurrentSource <= (pBufferCvt + nBufferLength)))
                        c = *pCurrentSource;
                    else
                        c = '0';

                    if(c != '0') // As we move right to left, as soon as we encounter a non-'0', we are done with trialing zeroes.
                        bStripTrailingZeroes = false;

                    if((c != '0') || !bStripTrailingZeroes)
                        *--pCurrent = c;
                    --pCurrentSource;
                }

                // Write the decimal point.
                if(*pCurrent || !bStripPointlessDecimal) // If bStripPointlessDecimal is true, then draw decimal only if there is something after it.
                {
                    if(nDecimalPoint < nBufferLength) // The standard specifies to not write the decimal point if the precision is zero. 
                        *--pCurrent = (char32_t)fd.mDecimalPoint;
                }

                // Write the values that are before the decimal point.
                if(nDecimalPoint > 0) // If there is any integral part to this number...
                {
                    int nDigitCount = 0;
                    pCurrentSource = pBufferCvt + nDecimalPoint;

                    while(pCurrentSource > pBufferCvt)
                    {
                        *--pCurrent = *--pCurrentSource;
                        ++nDigitCount;

                        if((fd.mbDisplayThousands) && (pCurrentSource > pBufferCvt) && ((nDigitCount % 3) == 0))
                            *--pCurrent = (char32_t)fd.mThousandsSeparator;
                    }
                }
                else
                    *--pCurrent = '0'; // Write the "0" before the decimal point, as in "0.1234".
                break;
            } // case f:
        } // switch

        // Write a sign character.
        if(nSign)
            *--pCurrent = '-';
        else if(fd.mSign == kSignMinusPlus)
            *--pCurrent = '+';
        else if(fd.mSign == kSignSpace)
            *--pCurrent = ' ';

        // Write leading spaces.
        if(fd.mAlignment == kAlignmentRight)
        {
            // Write in any leading spaces as required by the width specifier (or the zero fill alignment option). 
            int nWidth = (int)(intptr_t)(pBufferEnd - pCurrent);

            while(nWidth < fd.mnWidth)
            {
                *--pCurrent = (char32_t)' ';
                ++nWidth;
            }
        }

        pResult = pCurrent;
    }

    return pResult;
}

int VprintfCore(WriteFunction32 pWriteFunction32, void* EA_RESTRICT pWriteFunctionContext32, const char32_t* EA_RESTRICT pFormat, va_list arguments)
{
    const char32_t*    pFormatCurrent = pFormat;   // Current position within entire format string.
    const char32_t*    pFormatSpec;                // Current format specification (e.g. "%3.2f").
    FormatData         fd;
    int                nWriteCount;
    int                nWriteCountSum = 0;
    int                nWriteCountCurrent;
    char32_t           pBuffer[kConversionBufferSize + 1]; // The +1 isn't necessary but placates code analysis tools.
    char32_t* const    pBufferEnd = pBuffer + kConversionBufferSize;
    const char32_t*    pBufferData = NULL;         // Where within pBuffer the data we are interested in begins.
    long               lValue = 0;
    unsigned long      ulValue = 0;
    long long          llValue = 0;
    unsigned long long ullValue = 0;

    pWriteFunction32(NULL, 0, pWriteFunctionContext32, kWFSBegin);

    // We walk through the format string and echo characters to the output until we
    // come across a % specifier, at which point we process it and then move on as before.
    while(*pFormatCurrent)
    {
        // Find the next format specification (or end of the string).
        pFormatSpec = pFormatCurrent;
        while(*pFormatSpec && (*pFormatSpec != '%'))
            ++pFormatSpec;

        // Write out non-formatted text
        nWriteCount = (int)(pFormatSpec - pFormatCurrent);
        if(nWriteCount)
        {
            if(pWriteFunction32(pFormatCurrent, (size_t)nWriteCount, pWriteFunctionContext32, kWFSIntermediate) == -1)
                goto FunctionError; // This is an error; not the same as running out of space.
            nWriteCountSum += nWriteCount;
            pFormatCurrent = pFormatSpec;
        }

        if(*pFormatSpec)
        {
            pFormatCurrent = ReadFormat32(pFormatSpec, &fd, &arguments);

            switch(fd.mnType)
            {
                case 'd':    // These are signed values.
                case 'i':    // The standard specifies that 'd' and 'i' are identical.
                {
                    if(fd.mModifier == kModifierLongLong)
                        llValue = va_arg(arguments, long long); // If the user didn't pass a long long, unexpected behaviour will occur.
                    else if((fd.mModifier == kModifierLong) || (fd.mModifier == kModifierLongDouble)) // It is questionable whether we should allow %Ld here as we do. The standard doesn't define this behaviour.
                        lValue = va_arg(arguments, long);
                    else if(fd.mModifier == kModifierInt64)
                    {
                        if(sizeof(int64_t) == sizeof(long))
                        {
                            // fd.mModifier == kModifierLong; -- Not necessary, as the logic below doesn't need this.
                            lValue = va_arg(arguments, long);
                        }
                        else if(sizeof(int64_t) == sizeof(long long))
                        {
                            fd.mModifier = kModifierLongLong;
                            llValue = va_arg(arguments, long long);
                        }
                    }
                    else if(fd.mModifier == kModifierInt128)
                    {
                        if(sizeof(int64_t) < sizeof(long long)) // If long long is 128 bits... (we don't test sizeof(int128_t) because there may be no such thing. Hopefully there is no int96_t.
                            llValue = va_arg(arguments, long long);
                        else
                        {
                            // The user wants to print a 128 bit value but there is no built-in type to support this.
                            // For the time being, we simply use only 64 bits of data.
                            llValue = va_arg(arguments, long long);
                            llValue = va_arg(arguments, long long);
                        }
                    }
                    else // else we have kModifierChar, kModifierShort, kModifierInt8, kModifierInt16, kModifierInt32.
                    {
                        lValue = va_arg(arguments, int);
                        if((fd.mModifier == kModifierShort) || (fd.mModifier == kModifierInt16))
                            lValue = (long)(signed short)lValue; // We carefully do our casting here in order to preserve intent.
                        else if((fd.mModifier == kModifierChar) || (fd.mModifier == kModifierInt8))
                            lValue = (long)(signed char)lValue;  // We carefully do our casting here in order to preserve intent.
                    }

                    if(fd.mModifier == kModifierLongLong)
                    {
                        pBufferData = WriteLongLong32(fd, llValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }
                    else
                    {
                        pBufferData = WriteLong32(fd, lValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 'b': // 'b' means binary. This is a convenient extension that we provide.
                case 'o': // These are unsigned values.
                case 'u':
                case 'x':
                case 'X':
                {
                    if(fd.mModifier == kModifierLong)
                        ulValue = va_arg(arguments, unsigned long);
                    else if(fd.mModifier == kModifierLongLong)
                        ullValue = va_arg(arguments, unsigned long long);
                    else if(fd.mModifier == kModifierInt64)
                    {
                        if(sizeof(uint64_t) == sizeof(unsigned long))
                        {
                            // fd.mModifier == kModifierLong; -- Not necessary, as the logic below doesn't need this.
                            ulValue = va_arg(arguments, unsigned long);
                        }
                        else if(sizeof(uint64_t) == sizeof(unsigned long long))
                        {
                            fd.mModifier = kModifierLongLong;
                            ullValue = va_arg(arguments, unsigned long long);
                        }
                    }
                    else if(fd.mModifier == kModifierInt128)
                    {
                        if(sizeof(uint64_t) < sizeof(unsigned long long)) // If long long is 128 bits... (we don't test sizeof(int128_t) because there may be no such thing. Hopefully there is no int96_t.
                            ullValue = va_arg(arguments, unsigned long long);
                        else
                        {
                            // The user wants to print a 128 bit value but there is no built-in type to support this.
                            // For the time being, we simply use only 64 bits of data.
                            #ifdef EA_SYSTEM_BIG_ENDIAN
                                     (void)va_arg(arguments, unsigned long long);
                                ullValue = va_arg(arguments, unsigned long long);
                            #else
                                ullValue = va_arg(arguments, unsigned long long);
                                     (void)va_arg(arguments, unsigned long long);
                            #endif
                        }
                    }
                    else // else we have kModifierChar, kModifierShort, kModifierInt8, kModifierInt16, kModifierInt32.
                    {
                        ulValue = va_arg(arguments, unsigned int);
                        if((fd.mModifier == kModifierShort) || (fd.mModifier == kModifierInt16))
                            ulValue = (unsigned long)(unsigned short)ulValue; // We carefully do our casting here in order to preserve intent.
                        else if((fd.mModifier == kModifierChar) || (fd.mModifier == kModifierInt8))
                            ulValue = (unsigned long)(unsigned char)ulValue;  // We carefully do our casting here in order to preserve intent.
                    }

                    // Now do the actual writing of the data.
                    if(fd.mModifier == kModifierLongLong)
                    {
                        pBufferData = WriteLongLong32(fd, (long long)ullValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }
                    else
                    {
                        pBufferData = WriteLong32(fd, (long)ulValue, pBufferEnd);
                        if(!pBufferData)
                            goto FormatError;
                    }

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 'e':
                case 'E':
                case 'f':
                case 'F':
                case 'g':
                case 'G':
                case 'a': // See the C99 standard, section 7.19.6.1.8, for details on 'a' formatting.
                case 'A':
                {
                    // Since on most systems long double is the same as double, it's really no big deal to just work
                    // with long double, much like we do with long int instead of int above.
                    double dValue;

                    if(fd.mModifier == kModifierLongDouble)
                    {
                        dValue = va_arg(arguments, double);
                    }
                    else
                    {
                        dValue = va_arg(arguments, double);
                    }

                    pBufferData = WriteDouble32(fd, dValue, pBufferEnd);

                    if(!pBufferData)
                        goto FormatError;

                    nWriteCount = (int)((pBufferEnd - pBufferData) - 1); // -1 because the written string is 0-terminated and we don't want to write the final 0.
                    break;
                }

                case 's':
                case 'S':
                {
                    int stringTypeSize;

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:         // If the user specified %I8s or %I8S
                        case kModifierChar:         // If the user specified %hs or %hS or kModifierWChar was chosen implicitly for other reasons.
                            stringTypeSize = 1;
                            break;

                        case kModifierInt16:        // If the user specified %I16s or %I16S
                            stringTypeSize = 2;
                            break;

                        case kModifierInt32:        // If the user specified %I32s or %I32S
                            stringTypeSize = 4;
                            break;

                        case kModifierWChar:        // If the user specified %ls or %lS or kModifierWChar was chosen implicitly for other reasons.
                            stringTypeSize = sizeof(wchar_t);
                            break;

                        default:                    // If the user specified %I64s or %I64S or another invalid size.
                            goto FormatError;
                    }

                    switch(stringTypeSize)
                    {
                        case 1:
                        {
                            const char8_t* pBufferData8 = va_arg(arguments, char8_t*);

                            if(!pBufferData8)
                                pBufferData8 = kStringNull8;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char8_t*       pBufferCurrent = pBufferData8;
                                const char8_t* const pBufferMax = pBufferData8 + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData8);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char8_t* pBufferCurrent = pBufferData8;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData8);
                            }

                            if(nWriteCount >= kConversionBufferSize)
                                goto FormatError;

                            nWriteCount = Strlcpy(pBuffer, pBufferData8, kConversionBufferSize, (unsigned)nWriteCount);

                            if(nWriteCount < 0)
                            {
                                pBuffer[0] = 0;
                                goto FormatError;
                            }

                            pBufferData = pBuffer;
                            break;
                        } // case 1

                        case 2:
                        {
                            const char16_t* pBufferData16 = va_arg(arguments, char16_t*);

                            if(!pBufferData16)
                                pBufferData16 = kStringNull16;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char16_t*       pBufferCurrent = pBufferData16;
                                const char16_t* const pBufferMax = pBufferData16 + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData16);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char16_t* pBufferCurrent = pBufferData16;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData16);
                            }

                            if(nWriteCount >= kConversionBufferSize)
                                goto FormatError;

                            nWriteCount = Strlcpy(pBuffer, pBufferData16, kConversionBufferSize, (unsigned)nWriteCount);

                            if(nWriteCount < 0)
                            {
                                pBuffer[0] = 0;
                                goto FormatError;
                            }

                            pBufferData = pBuffer;
                            break;
                        } // case 2

                        case 4:
                        {
                            pBufferData = va_arg(arguments, char32_t*);

                            if(!pBufferData)
                                pBufferData = kStringNull32;

                            // For strings, the precision modifier refers to the number of chars to display.
                            if(fd.mnPrecision != kNoPrecision) // If the user specified some precision...
                            {
                                // Find which is shorter, the length or the precision.
                                const char32_t*       pBufferCurrent = pBufferData;
                                const char32_t* const pBufferMax = pBufferData + fd.mnPrecision;

                                while(*pBufferCurrent && (pBufferCurrent < pBufferMax))
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData);
                            }
                            else
                            {
                                // Set the write count to be the string length.
                                // Don't call strlen, as that would jump outside this module.
                                const char32_t* pBufferCurrent = pBufferData;

                                while(*pBufferCurrent) // Implement a small inline strlen.
                                    ++pBufferCurrent;
                                nWriteCount = (int)(pBufferCurrent - pBufferData);
                            }
                            break;
                        } // case 4

                    } // switch(stringTypeSize)

                    break;
                } // case 's'

                case 'n': // %n %hn %ln %lln %I64n %I32n %I16n, %I8n, %jn, %tn, %zn etc.
                {
                    // In this case, we write the number of chars written so far to the passed in argument.
                    void* pCountBufferData = va_arg(arguments, void*);

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:
                        case kModifierChar:
                            *(char*)pCountBufferData = (char)nWriteCountSum;
                            break;

                        case kModifierInt16:
                        case kModifierShort:
                            *(int16_t*)pCountBufferData = (int16_t)nWriteCountSum;
                            break;

                        case kModifierInt32:
                            *(int32_t*)pCountBufferData = (int32_t)nWriteCountSum;
                            break;

                        case kModifierInt64:
                            *(int64_t*)pCountBufferData = (int32_t)nWriteCountSum;
                            break;

                        case kModifierLong:
                            *(long*)pCountBufferData = (long)nWriteCountSum;
                            break;

                        case kModifierLongLong:
                            *(long long*)pCountBufferData = (long long)nWriteCountSum;
                            break;

                        case kModifierPtrdiff_t:
                            *(ptrdiff_t*)pCountBufferData = (ptrdiff_t)nWriteCountSum;
                            break;

                        case kModifierSize_t:
                            *(size_t*)pCountBufferData = (size_t)nWriteCountSum;
                            break;

                        case kModifierMax_t:
                            *(intmax_t*)pCountBufferData = (intmax_t)nWriteCountSum;
                            break;

                        case kModifierNone:
                        default:
                            *(int*)pCountBufferData = (int)nWriteCountSum;
                            break;
                    }
                    continue; // Intentionally continue instead break.
                } // case 'n'

                case 'c':
                case 'C':
                {
                    int charTypeSize;

                    switch(fd.mModifier)
                    {
                        case kModifierInt8:         // If the user specified %I8c or %I8c
                        case kModifierChar:         // If the user specified %hc or %hC or kModifierWChar was chosen implicitly for other reasons.
                            charTypeSize = 1;
                            break;

                        case kModifierInt16:        // If the user specified %I16c or %I16C
                            charTypeSize = 2;
                            break;

                        case kModifierInt32:        // If the user specified %I32c or %I32C
                            charTypeSize = 4;
                            break;

                        case kModifierWChar:        // If the user specified %lc or %lC or kModifierWChar was chosen implicitly for other reasons.
                            charTypeSize = sizeof(wchar_t);
                            break;

                        default:                    // If the user specified %I64c or %I64C or another invalid size.
                            goto FormatError;
                    }

                    // In some cases, we are losing data here or doing an improper or incomplete encoding conversion.
                    switch(charTypeSize)
                    {
                        case 1:
                        {
                            const char8_t c8 = (char8_t)va_arg(arguments, int); // We make the assumption here that sizeof(char16_t) is <= sizeof(int) and thus that a char16_t argument was promoted to int.
                            pBuffer[0] = (char32_t)(uint8_t)c8;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }

                        case 2:
                        {
                            const char16_t c16 = (char16_t)va_arg(arguments, unsigned int);
                            pBuffer[0] = (char32_t)c16;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }

                        case 4:
                        {
                            const char32_t c32 = (char32_t)va_arg(arguments, unsigned int);
                            pBuffer[0] = (char32_t)c32;
                            pBufferData = pBuffer;
                            nWriteCount = 1;
                            break;
                        }
                    }

                    break;
                } // case 'c'

                case '%':
                {
                    // In this case we just write a single '%' char to the output.
                    pBuffer[0] = '%';
                    pBufferData = pBuffer;
                    nWriteCount = 1;
                    break;
                }

                case kFormatError:
                default:
                FormatError:
                    // We do what many printf implementations do here and simply print out the text
                    // as-is -- as if there wasn't any formatting specifier. This at least lets the
                    // user see what was (incorrectly) specified.
                    nWriteCount = (int)(pFormatCurrent - pFormatSpec);
                    nWriteCountSum += nWriteCount;

                    if(nWriteCount && (pWriteFunction32(pFormatSpec, (size_t)nWriteCount, pWriteFunctionContext32, kWFSIntermediate) == -1))
                        goto FunctionError; // This is an error; not the same as running out of space.
                    continue; // Try to continue displaying further data.
            }

            nWriteCountCurrent = nWriteCount; // We will write at least as much nWriteCount, possibly more if the format specified a specific width.

            // If the formatted data is right aligned, prefix the output with the appropriate data.
            if(fd.mAlignment != kAlignmentLeft)
            {
                char32_t nFill;

                if(fd.mAlignment == kAlignmentZeroFill)
                {
                    nFill = '0';

                    if(pBufferData && ((*pBufferData == '+') || (*pBufferData == '-') || (*pBufferData == ' ')))
                    {    // Skip zero fill for leading sign character.
                        if(pWriteFunction32(pBufferData, 1, pWriteFunctionContext32, kWFSIntermediate) == -1)
                            goto FunctionError; // This is an error; not the same as running out of space.
                        --nWriteCount;
                        ++pBufferData;
                    }
                }
                else
                    nFill = ' ';

                while(nWriteCountCurrent < fd.mnWidth)
                {
                    if(pWriteFunction32(&nFill, 1, pWriteFunctionContext32, kWFSIntermediate) == -1)
                        goto FunctionError; // This is an error; not the same as running out of space.
                    ++nWriteCountCurrent;
                }
            }

            if(nWriteCount && (pWriteFunction32(pBufferData, (size_t)nWriteCount, pWriteFunctionContext32, kWFSIntermediate) == -1))
                goto FunctionError; // This is an error; not the same as running out of space.

            // If the formatted data is left aligned, suffix the output with the appropriate data.
            if(fd.mAlignment == kAlignmentLeft)
            {
                const char32_t nSpace = ' ';

                while(nWriteCountCurrent < fd.mnWidth)
                {
                    if(pWriteFunction32(&nSpace, 1, pWriteFunctionContext32, kWFSIntermediate) == -1)
                        goto FunctionError; // This is an error; not the same as running out of space.
                    ++nWriteCountCurrent;
                }
            }

            nWriteCountSum += nWriteCountCurrent;

        } // if(*pFormatSpec)

    } // while(*pFormatCurrent)

    pWriteFunction32(NULL, 0, pWriteFunctionContext32, kWFSEnd);
    return nWriteCountSum;

FunctionError:
    pWriteFunction32(NULL, 0, pWriteFunctionContext32, kWFSEnd);
    return -1;
}


} // namespace SprintfLocal
} // namespace StdC
} // namespace EA

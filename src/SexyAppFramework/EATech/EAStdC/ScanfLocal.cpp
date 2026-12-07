//
//  ScanfLocal.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"

#include <EAStdC/EAScanf.h>
#include <EAStdC/internal/ScanfCore.h>
#include <EAStdC/EACType.h>
#include <EAStdC/EAMathHelp.h>
#include <math.h>
#include EA_ASSERT_HEADER
#include <stdio.h>
#include <wchar.h>


namespace EA
{
namespace StdC
{
namespace ScanfLocal
{

/////////////// Readers ///////////////

int FILEReader8(ReadAction readAction, int value, void* pContext)
{
    // We verify that the FILE functions work as desired. If this fails to 
    // be so for some compiler/platform then we can modify this code.
    EA_COMPILETIME_ASSERT(EOF == kReadError);

    FILE* const pFile = (FILE*)pContext;

    switch(readAction)
    {
        case kReadActionBegin:
        {
            #if (!defined(__GNUC__) || (__GNUC__ >= 4)) // Older versions of GCC don't support fwide().
                // Question: Is this doing the right thing? Or do we need to be doing something else?
                if(value == 1) // "The value param will be 1 for UTF8 and 2 for UCS2."
                    return (fwide(pFile, -1) < 0) ? 1 : 0; // Set the file to be interpreted as UTF8.
                else
                {
                    // Problem: wide is 2 bytes for some platforms and 4 for others. The only way for us
                    // to fix this problem properly is to handle 32->16 or 16->32 conversions on our 
                    // side. But we don't have state information in this FileReader8 function. We would
                    // need to revise pContext to provide some space for us to write state. 
                    return (fwide(pFile,  1) > 0) ? 1 : 0; // Set the file to be interpreted as wide. 
                }
            #endif
        }

        case kReadActionEnd:
            // Currently we do nothing, but possibly we should restore the file byte/wide state.
            break;

        case kReadActionRead:
            return fgetc(pFile);

        case kReadActionUnread:
            return ungetc(value, pFile);

        case kReadActionGetAtEnd:
            return feof(pFile);

        case kReadActionGetLastError:
            return ferror(pFile);
    }

    return 0;
}

int FILEReader16(ReadAction readAction, int value, void* pContext)
{
    return FILEReader8(readAction, value, pContext);
}

int FILEReader32(ReadAction readAction, int value, void* pContext)
{
    return FILEReader8(readAction, value, pContext);
}




int StringReader8(ReadAction readAction, int /*value*/, void* pContext)
{
    SscanfContext8* const pSscanfContext8 = (SscanfContext8*)pContext;

    switch(readAction)
    {
        case kReadActionBegin:
        case kReadActionEnd:
        case kReadActionGetLastError:
            break;

        case kReadActionRead:
            if(*pSscanfContext8->mpSource)
                return (uint8_t)*pSscanfContext8->mpSource++;
            else
            {
                pSscanfContext8->mbEndFound = 1;
                return kReadError;
            }

        case kReadActionUnread:
            if(!pSscanfContext8->mbEndFound)                
                pSscanfContext8->mpSource--;    // We don't error-check this; we currently assume the caller is bug-free.
            else
                pSscanfContext8->mbEndFound = 0;
            break;

        case kReadActionGetAtEnd:
            return pSscanfContext8->mbEndFound;
    }

    return 0;
}

int StringReader16(ReadAction readAction, int /*value*/, void* pContext)
{
    SscanfContext16* const pSscanfContext16 = (SscanfContext16*)pContext;

    switch(readAction)
    {
        case kReadActionBegin:
        case kReadActionEnd:
        case kReadActionGetLastError:
            break;

        case kReadActionRead:
            if(*pSscanfContext16->mpSource)
            {
                EA_COMPILETIME_ASSERT(sizeof(int) >= sizeof(char16_t));
                return (int)(char16_t)*pSscanfContext16->mpSource++;
            }
            else
            {
                pSscanfContext16->mbEndFound = 1;
                return kReadError;
            }

        case kReadActionUnread:
            if(!pSscanfContext16->mbEndFound)                
                pSscanfContext16->mpSource--;    // We don't error-check this; we currently assume the caller is bug-free.
            else
                pSscanfContext16->mbEndFound = 0;
            break;

        case kReadActionGetAtEnd:
            return pSscanfContext16->mbEndFound;
    }

    return 0;
}

int StringReader32(ReadAction readAction, int /*value*/, void* pContext)
{
    SscanfContext32* const pSscanfContext32 = (SscanfContext32*)pContext;

    switch(readAction)
    {
        case kReadActionBegin:
        case kReadActionEnd:
        case kReadActionGetLastError:
            break;

        case kReadActionRead:
            if(*pSscanfContext32->mpSource)
            {
                EA_COMPILETIME_ASSERT(sizeof(int) >= sizeof(char32_t));
                return (int)(char32_t)*pSscanfContext32->mpSource++;
            }
            else
            {
                pSscanfContext32->mbEndFound = 1;
                return kReadError;
            }

        case kReadActionUnread:
            if(!pSscanfContext32->mbEndFound)                
                pSscanfContext32->mpSource--;    // We don't error-check this; we currently assume the caller is bug-free.
            else
                pSscanfContext32->mbEndFound = 0;
            break;

        case kReadActionGetAtEnd:
            return pSscanfContext32->mbEndFound;
    }

    return 0;
}



/////////////// Format parsing ///////////////

const char8_t* ReadFormat8(const char8_t* pFormat, ScanfLocal::FormatData* pFormatData)
{
    const char8_t*    pFormatCurrent = pFormat;
    bool            bModifierPresent = true;  // True until proven false.
    FormatData      fd;
    char8_t           c;

    c = *++pFormatCurrent;

    if(c == '%') // A %% sequence means to simply treat it as a literal '%'.
    {
        fd.mnType    = '%';
        *pFormatData = fd;

        return ++pFormatCurrent;
    }

    if(Isdigit(c)) // If the user is specifying a field width...
    {
        // The standard doesn't say anything special about a field width of zero, so we allow it.
        fd.mbWidthSpecified = 1;
        fd.mnWidth = 0;

        do{
            fd.mnWidth = (int)((fd.mnWidth * 10) + (c - '0'));
            c = *++pFormatCurrent;
        } while(Isdigit(c));
    }
    else if(c == '*') // A * char after % means to skip the assignment but eat it from the source data.
    {
        fd.mbSkipAssignment = true;
        c = *++pFormatCurrent;
    }

    // See if the user specified a modifier, such as h, hh, l, ll, or L.
    switch (c)
    {
        case 'h': // handle h and hh
        {
            if(pFormatCurrent[1] == 'h') // If the fd is hh ...
            {
                fd.mModifier = kModifierChar;   // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to signed char or unsigned char.
                c = *++pFormatCurrent;
            }
            else
                fd.mModifier = kModifierShort;  // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to short int or unsigned short int.

            break;
        }

        case 'l': // handle l and ll
        {
            if(pFormatCurrent[1] == 'l') // If the fd is ll ...
            {
                fd.mModifier = kModifierLongLong;   // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to long long int or unsigned long long int.
                c = *++pFormatCurrent;
            }
            else
                fd.mModifier = kModifierLong;       // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to long int or unsigned long int; that a following a, A, e, E, f, F, g, or G conversion specifier applies to an argument with type pointer to double; or that a following c, s, or [ conversion specifier applies to an argument with type pointer to wchar_t.

            break;
        }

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
             // Specifies that a following a, A, e, E, f, F, g, or G conversion specifier applies to an argument with type pointer to long double.
            fd.mModifier = kModifierLongDouble;
            break;

        case 'I': // We support Microsoft's extension sized fd specifiers.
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
                fd.mnType    = kFormatError;
                *pFormatData = fd;
                EA_FAIL_MSG("Scanf: Invalid %I modifier");

                return ++pFormatCurrent;
            }
            break;

        default:
            bModifierPresent = false;
            break;
    }

    if(bModifierPresent)
        c = *++pFormatCurrent;

    fd.mnType = (int)c;

    switch (c)
    {
        case 'b': // 'b' means binary. This is a convenient extension that we provide.
        case 'd':
        case 'u':
        case 'i':
        case 'x':
        case 'X':
        case 'o':
            if(fd.mModifier == kModifierLongDouble)
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %b/%d/%u/%i/%x/%o modifier");
            }
            break;

        case 'c': // We accept %hc, %c, %lc, %I8c, %I16c, %I32c (regular, regular, wide, char, char16_t, char32_t)
        case 'C': // We accept %hC, %C, %lC, %I8C, %I16C, %I32C (regular, wide,    wide, char, char16_t, char32_t)
        case 's': // We accept %hs, %s, %ls, %I8s, %I16s, %I32s (regular, regular, wide, char, char16_t, char32_t)
        case 'S': // We accept %hS, %S, %lS, %I8s, %I16s, %I32s (regular, wide,    wide, char, char16_t, char32_t)
        {
            // Microsoft's library goes against the C and C++ standard: %s is 
            // not interpreted to mean char string but instead is interpreted 
            // to be either char or wchar_t depending on what the output
            // text fd is. This is non-standard but has the convenience
            // of allowing users to migrate between char and wchar_t usage
            // more easily. So we allow EASCANF_MS_STYLE_S_FORMAT to control this.

            if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierShort)
                fd.mModifier = kModifierChar;    
            else if(fd.mModifier == kModifierNone)
            {
                #if EASCANF_MS_STYLE_S_FORMAT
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
            else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %s/%c modifier");
            }

            if((c == 's') || (c == 'S'))
            {
                // We make %s be a special case of %[] whereby all non-space characters are accepted.
                // fd.mCharBitmap.SetAll();
                // fd.mCharBitmap.Clear(0x09); // Set tab (0x09),
                // fd.mCharBitmap.Clear(0x0a); //     LF (0x0a),
                // fd.mCharBitmap.Clear(0x0b); //     VT (0x0b),
                // fd.mCharBitmap.Clear(0x0c); //     FF (0x0c),
                // fd.mCharBitmap.Clear(0x0d); //     CR (0x0d),
                // fd.mCharBitmap.Clear(0x20); //     space (0x20) to zero.

                // Pre-calculated version of above:
                fd.mCharBitmap.mBits[0] = 0xffffc1ff;
                fd.mCharBitmap.mBits[1] = 0xfffffffe;
                fd.mCharBitmap.mBits[2] = 0xffffffff;
                fd.mCharBitmap.mBits[3] = 0xffffffff;
                fd.mCharBitmap.mBits[4] = 0xffffffff;
                fd.mCharBitmap.mBits[5] = 0xffffffff;
                fd.mCharBitmap.mBits[6] = 0xffffffff;
                fd.mCharBitmap.mBits[7] = 0xffffffff;
            }

            break;
        }

        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
        case 'a':
        case 'A':
            // The C99 Standard, section 7.24.2.2, specifies that %l and %L are the only modifiers that 
            // affect floating point types. %f = float, %lf = double, %Lf = long double. It doesn't say 
            // what the expected result is for using other modifiers with floating point types. We can 
            // choose to ignore these types or yield an error. We give an error. The VC++ Standard 
            // Library has inconsistent behaviour: it ignores the h in %hf, but in the case of %llf it 
            // reinterprets the format to be %lli. 

            if(fd.mModifier == kModifierLong)                // if %lf ...
                fd.mModifier = kModifierDouble;
            else if((fd.mModifier != kModifierLongDouble) && // if not %Lf ...
                    (fd.mModifier != kModifierNone))
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %e/%f/%g/%a modifier");
            }

            break;

        case 'p':
            if(sizeof(void*) == 2)
                fd.mModifier = kModifierInt16;
            else if(sizeof(void*) == 4)
                fd.mModifier = kModifierInt32;
            else
                fd.mModifier = kModifierInt64;

            fd.mnType = 'x';

            break;

        case '[':
        {
            // The C99 standard states (7.19.6.2 p12): 
            // Matches a non-empty sequence of bytes from a set of expected bytes (the scanset). The normal skip over 
            // white-space characters shall be suppressed in this case. The application shall ensure that the 
            // corresponding argument is a pointer to the initial byte of an array of char, signed char, or unsigned char
            // large enough to accept the sequence and a terminating null byte, which shall be added automatically.
            //
            // If an l (ell) qualifier is present, the input is a sequence of characters that begins in the initial shift state. 
            // Each character in the sequence shall be converted to a wide character as if by a call to the mbrtowc() function, 
            // with the conversion state described by an mbstate_t object initialized to zero before the first character is converted. 
            // The application shall ensure that the corresponding argument is a pointer to an array of wchar_t large enough to 
            // accept the sequence and the terminating null wide character, which shall be added automatically.
            //
            // The conversion specification includes all subsequent bytes in the fd string up to and including the matching 
            // right square bracket (']'). The bytes between the square brackets (the scanlist) comprise the scanset, 
            // unless the byte after the left square bracket is a circumflex ('^'), in which case the scanset contains all 
            // bytes that do not appear in the scanlist between the circumflex and the right square bracket. If the conversion 
            // specification begins with "[]" or "[^]", the right square bracket is included in the scanlist and the next right 
            // square bracket is the matching right square bracket that ends the conversion specification; otherwise, the first 
            // right square bracket is the one that ends the conversion specification. If a '-' is in the scanlist and is not 
            // the first character, nor the second where the first character is a '^', nor the last character, the behavior is 
            // implementation-defined.

            bool bInclusive = true;

            if(fd.mModifier == kModifierShort)
               fd.mModifier =  kModifierChar;
            else if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierNone)
            {
                #if EASCANF_MS_STYLE_S_FORMAT
                    fd.mModifier = (sizeof(*pFormat) == sizeof(char)) ? kModifierChar : kModifierWChar;
                #else
                    fd.mModifier = (sizeof(*pFormat) == sizeof(char16_t)) ? kModifierWChar : kModifierChar;  //TODO: This condition seems odd, needs review.
                #endif
            }
            else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %[ modifier");
            }

            c = *++pFormatCurrent;

            if(c == '^')
            {
                bInclusive = false;
                c = *++pFormatCurrent;
            }

            if(c == ']') // The C99 standard requires that if there is an excluded ']' char, then it is the first char after [ or [^.
            {
                fd.mCharBitmap.Set8((char8_t)']');
                c = *++pFormatCurrent;
            }

            // To do: We need to read UTF8 character sequences here instead of just ascii values.
            EA_ASSERT((sizeof(char8_t) != sizeof(char)) || ((uint8_t)(char)c < 128)); // A c >= 128 refers to a UTF8 sequence, which we don't yet support.

            while(c && (c != ']'))  // Walk through the characters until we encounter a closing ']' char. Use '-' char to indicate character ranges, as in "a-d"
            {
                fd.mCharBitmap.Set8(c);

                if((pFormatCurrent[1] == '-') && pFormatCurrent[2] && (pFormatCurrent[2] != ']')) // If we have a character range specifier...
                {
                    while(++c <= pFormatCurrent[2])
                        fd.mCharBitmap.Set8(c);

                    pFormatCurrent += 2;
                }

                c = *++pFormatCurrent;
            }

            if(c) // At this point, c should be ']'
            {
                if(!bInclusive)
                    fd.mCharBitmap.NegateAll();
            }
            else
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Missing format ] char");
            }

            break;
        }

        case 'n':
        {
            // The C99 standard states (7.19.6.2 p12): No input is consumed. The application shall ensure 
            // that the corresponding argument is a pointer to the integer into which shall be written the 
            // number of bytes read from the input so far by this call to the fscanf() functions. 
            // Execution of a %n conversion specification shall not increment the assignment nReadCount returned 
            // at the completion of execution of the function. No argument shall be converted, but one shall 
            // be consumed. If the conversion specification includes an assignment-suppressing character or 
            // a field width, the behavior is undefined.
            break;
        }

        default:
        {
            fd.mnType = kFormatError;
            EA_FAIL_MSG("Scanf: Invalid format.");
            break;
        }
    }

    *pFormatData = fd;

    return ++pFormatCurrent;
}

const char16_t* ReadFormat16(const char16_t* pFormat, ScanfLocal::FormatData* pFormatData)
{
    const char16_t*    pFormatCurrent = pFormat;
    bool            bModifierPresent = true;  // True until proven false.
    FormatData      fd;
    char16_t           c;

    c = *++pFormatCurrent;

    if(c == '%') // A %% sequence means to simply treat it as a literal '%'.
    {
        fd.mnType    = '%';
        *pFormatData = fd;

        return ++pFormatCurrent;
    }

    if(Isdigit(c)) // If the user is specifying a field width...
    {
        // The standard doesn't say anything special about a field width of zero, so we allow it.
        fd.mbWidthSpecified = 1;
        fd.mnWidth = 0;

        do{
            fd.mnWidth = (int)((fd.mnWidth * 10) + (c - '0'));
            c = *++pFormatCurrent;
        } while(Isdigit(c));
    }
    else if(c == '*') // A * char after % means to skip the assignment but eat it from the source data.
    {
        fd.mbSkipAssignment = true;
        c = *++pFormatCurrent;
    }

    // See if the user specified a modifier, such as h, hh, l, ll, or L.
    switch (c)
    {
        case 'h': // handle h and hh
        {
            if(pFormatCurrent[1] == 'h') // If the fd is hh ...
            {
                fd.mModifier = kModifierChar;   // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to signed char or unsigned char.
                c = *++pFormatCurrent;
            }
            else
                fd.mModifier = kModifierShort;  // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to short int or unsigned short int.

            break;
        }

        case 'l': // handle l and ll
        {
            if(pFormatCurrent[1] == 'l') // If the fd is ll ...
            {
                fd.mModifier = kModifierLongLong;   // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to long long int or unsigned long long int.
                c = *++pFormatCurrent;
            }
            else
                fd.mModifier = kModifierLong;       // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to long int or unsigned long int; that a following a, A, e, E, f, F, g, or G conversion specifier applies to an argument with type pointer to double; or that a following c, s, or [ conversion specifier applies to an argument with type pointer to wchar_t.

            break;
        }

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
             // Specifies that a following a, A, e, E, f, F, g, or G conversion specifier applies to an argument with type pointer to long double.
            fd.mModifier = kModifierLongDouble;
            break;

        case 'I': // We support Microsoft's extension sized fd specifiers.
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
                fd.mnType    = kFormatError;
                *pFormatData = fd;
                EA_FAIL_MSG("Scanf: Invalid %I modifier");

                return ++pFormatCurrent;
            }
            break;

        default:
            bModifierPresent = false;
            break;
    }

    if(bModifierPresent)
        c = *++pFormatCurrent;

    fd.mnType = (int)c;

    switch (c)
    {
        case 'b': // 'b' means binary. This is a convenient extension that we provide.
        case 'd':
        case 'u':
        case 'i':
        case 'x':
        case 'X':
        case 'o':
            if(fd.mModifier == kModifierLongDouble)
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %b/%d/%u/%i/%x/%o modifier");
            }
            break;

        case 'c': // We accept %hc, %c, %lc, %I8c, %I16c, %I32c (regular, regular, wide, char, char16_t, char32_t)
        case 'C': // We accept %hC, %C, %lC, %I8C, %I16C, %I32C (regular, wide,    wide, char, char16_t, char32_t)
        case 's': // We accept %hs, %s, %ls, %I8s, %I16s, %I32s (regular, regular, wide, char, char16_t, char32_t)
        case 'S': // We accept %hS, %S, %lS, %I8s, %I16s, %I32s (regular, wide,    wide, char, char16_t, char32_t)
        {
            // Microsoft's library goes against the C and C++ standard: %s is 
            // not interpreted to mean char string but instead is interpreted 
            // to be either char or wchar_t depending on what the output
            // text fd is. This is non-standard but has the convenience
            // of allowing users to migrate between char and wchar_t usage
            // more easily. So we allow EASCANF_MS_STYLE_S_FORMAT to control this.

            if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierShort)
                fd.mModifier = kModifierChar;    
            else if(fd.mModifier == kModifierNone)
            {
                #if EASCANF_MS_STYLE_S_FORMAT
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
            else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %s/%c modifier");
            }

            if((c == 's') || (c == 'S'))
            {
                // We make %s be a special case of %[] whereby all non-space characters are accepted.
                // fd.mCharBitmap.SetAll();
                // fd.mCharBitmap.Clear(0x09); // Set tab (0x09),
                // fd.mCharBitmap.Clear(0x0a); //     LF (0x0a),
                // fd.mCharBitmap.Clear(0x0b); //     VT (0x0b),
                // fd.mCharBitmap.Clear(0x0c); //     FF (0x0c),
                // fd.mCharBitmap.Clear(0x0d); //     CR (0x0d),
                // fd.mCharBitmap.Clear(0x20); //     space (0x20) to zero.

                // Pre-calculated version of above:
                fd.mCharBitmap.mBits[0] = 0xffffc1ff;
                fd.mCharBitmap.mBits[1] = 0xfffffffe;
                fd.mCharBitmap.mBits[2] = 0xffffffff;
                fd.mCharBitmap.mBits[3] = 0xffffffff;
                fd.mCharBitmap.mBits[4] = 0xffffffff;
                fd.mCharBitmap.mBits[5] = 0xffffffff;
                fd.mCharBitmap.mBits[6] = 0xffffffff;
                fd.mCharBitmap.mBits[7] = 0xffffffff;
            }

            break;
        }

        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
        case 'a':
        case 'A':
            // The C99 Standard, section 7.24.2.2, specifies that %l and %L are the only modifiers that 
            // affect floating point types. %f = float, %lf = double, %Lf = long double. It doesn't say 
            // what the expected result is for using other modifiers with floating point types. We can 
            // choose to ignore these types or yield an error. We give an error. The VC++ Standard 
            // Library has inconsistent behaviour: it ignores the h in %hf, but in the case of %llf it 
            // reinterprets the format to be %lli. 

            if(fd.mModifier == kModifierLong)                // if %lf ...
                fd.mModifier = kModifierDouble;
            else if((fd.mModifier != kModifierLongDouble) && // if not %Lf ...
                    (fd.mModifier != kModifierNone))
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %e/%f/%g/%a modifier");
            }

            break;

        case 'p':
            if(sizeof(void*) == 2)
                fd.mModifier = kModifierInt16;
            else if(sizeof(void*) == 4)
                fd.mModifier = kModifierInt32;
            else
                fd.mModifier = kModifierInt64;

            fd.mnType = 'x';

            break;

        case '[':
        {
            // The C99 standard states (7.19.6.2 p12): 
            // Matches a non-empty sequence of bytes from a set of expected bytes (the scanset). The normal skip over 
            // white-space characters shall be suppressed in this case. The application shall ensure that the 
            // corresponding argument is a pointer to the initial byte of an array of char, signed char, or unsigned char
            // large enough to accept the sequence and a terminating null byte, which shall be added automatically.
            //
            // If an l (ell) qualifier is present, the input is a sequence of characters that begins in the initial shift state. 
            // Each character in the sequence shall be converted to a wide character as if by a call to the mbrtowc() function, 
            // with the conversion state described by an mbstate_t object initialized to zero before the first character is converted. 
            // The application shall ensure that the corresponding argument is a pointer to an array of wchar_t large enough to 
            // accept the sequence and the terminating null wide character, which shall be added automatically.
            //
            // The conversion specification includes all subsequent bytes in the fd string up to and including the matching 
            // right square bracket (']'). The bytes between the square brackets (the scanlist) comprise the scanset, 
            // unless the byte after the left square bracket is a circumflex ('^'), in which case the scanset contains all 
            // bytes that do not appear in the scanlist between the circumflex and the right square bracket. If the conversion 
            // specification begins with "[]" or "[^]", the right square bracket is included in the scanlist and the next right 
            // square bracket is the matching right square bracket that ends the conversion specification; otherwise, the first 
            // right square bracket is the one that ends the conversion specification. If a '-' is in the scanlist and is not 
            // the first character, nor the second where the first character is a '^', nor the last character, the behavior is 
            // implementation-defined.

            bool bInclusive = true;

            if(fd.mModifier == kModifierShort)
               fd.mModifier =  kModifierChar;
            else if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierNone)
            {
                #if EASCANF_MS_STYLE_S_FORMAT
                    fd.mModifier = (sizeof(*pFormat) == sizeof(char)) ? kModifierChar : kModifierWChar;
                #else
                    fd.mModifier = (sizeof(*pFormat) == sizeof(char16_t)) ? kModifierWChar : kModifierChar;  //TODO: This condition seems odd, needs review.
                #endif
            }
            else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %[ modifier");
            }

            c = *++pFormatCurrent;

            if(c == '^')
            {
                bInclusive = false;
                c = *++pFormatCurrent;
            }

            if(c == ']') // The C99 standard requires that if there is an excluded ']' char, then it is the first char after [ or [^.
            {
                fd.mCharBitmap.Set16((char16_t)']');
                c = *++pFormatCurrent;
            }

            // To do: We need to read UTF8 character sequences here instead of just ascii values.
            EA_ASSERT((sizeof(char16_t) != sizeof(char)) || ((uint8_t)(char)c < 128)); // A c >= 128 refers to a UTF8 sequence, which we don't yet support.

            while(c && (c != ']'))  // Walk through the characters until we encounter a closing ']' char. Use '-' char to indicate character ranges, as in "a-d"
            {
                fd.mCharBitmap.Set16(c);

                if((pFormatCurrent[1] == '-') && pFormatCurrent[2] && (pFormatCurrent[2] != ']')) // If we have a character range specifier...
                {
                    while(++c <= pFormatCurrent[2])
                        fd.mCharBitmap.Set16(c);

                    pFormatCurrent += 2;
                }

                c = *++pFormatCurrent;
            }

            if(c) // At this point, c should be ']'
            {
                if(!bInclusive)
                    fd.mCharBitmap.NegateAll();
            }
            else
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Missing format ] char");
            }

            break;
        }

        case 'n':
        {
            // The C99 standard states (7.19.6.2 p12): No input is consumed. The application shall ensure 
            // that the corresponding argument is a pointer to the integer into which shall be written the 
            // number of bytes read from the input so far by this call to the fscanf() functions. 
            // Execution of a %n conversion specification shall not increment the assignment nReadCount returned 
            // at the completion of execution of the function. No argument shall be converted, but one shall 
            // be consumed. If the conversion specification includes an assignment-suppressing character or 
            // a field width, the behavior is undefined.
            break;
        }

        default:
        {
            fd.mnType = kFormatError;
            EA_FAIL_MSG("Scanf: Invalid format.");
            break;
        }
    }

    *pFormatData = fd;

    return ++pFormatCurrent;
}

const char32_t* ReadFormat32(const char32_t* pFormat, ScanfLocal::FormatData* pFormatData)
{
    const char32_t*    pFormatCurrent = pFormat;
    bool            bModifierPresent = true;  // True until proven false.
    FormatData      fd;
    char32_t           c;

    c = *++pFormatCurrent;

    if(c == '%') // A %% sequence means to simply treat it as a literal '%'.
    {
        fd.mnType    = '%';
        *pFormatData = fd;

        return ++pFormatCurrent;
    }

    if(Isdigit(c)) // If the user is specifying a field width...
    {
        // The standard doesn't say anything special about a field width of zero, so we allow it.
        fd.mbWidthSpecified = 1;
        fd.mnWidth = 0;

        do{
            fd.mnWidth = (int)((fd.mnWidth * 10) + (c - '0'));
            c = *++pFormatCurrent;
        } while(Isdigit(c));
    }
    else if(c == '*') // A * char after % means to skip the assignment but eat it from the source data.
    {
        fd.mbSkipAssignment = true;
        c = *++pFormatCurrent;
    }

    // See if the user specified a modifier, such as h, hh, l, ll, or L.
    switch (c)
    {
        case 'h': // handle h and hh
        {
            if(pFormatCurrent[1] == 'h') // If the fd is hh ...
            {
                fd.mModifier = kModifierChar;   // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to signed char or unsigned char.
                c = *++pFormatCurrent;
            }
            else
                fd.mModifier = kModifierShort;  // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to short int or unsigned short int.

            break;
        }

        case 'l': // handle l and ll
        {
            if(pFormatCurrent[1] == 'l') // If the fd is ll ...
            {
                fd.mModifier = kModifierLongLong;   // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to long long int or unsigned long long int.
                c = *++pFormatCurrent;
            }
            else
                fd.mModifier = kModifierLong;       // Specifies that a following d, i, o, u, x, X, or n conversion specifier applies to an argument with type pointer to long int or unsigned long int; that a following a, A, e, E, f, F, g, or G conversion specifier applies to an argument with type pointer to double; or that a following c, s, or [ conversion specifier applies to an argument with type pointer to wchar_t.

            break;
        }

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
             // Specifies that a following a, A, e, E, f, F, g, or G conversion specifier applies to an argument with type pointer to long double.
            fd.mModifier = kModifierLongDouble;
            break;

        case 'I': // We support Microsoft's extension sized fd specifiers.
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
                fd.mnType    = kFormatError;
                *pFormatData = fd;
                EA_FAIL_MSG("Scanf: Invalid %I modifier");

                return ++pFormatCurrent;
            }
            break;

        default:
            bModifierPresent = false;
            break;
    }

    if(bModifierPresent)
        c = *++pFormatCurrent;

    fd.mnType = (int)c;

    switch (c)
    {
        case 'b': // 'b' means binary. This is a convenient extension that we provide.
        case 'd':
        case 'u':
        case 'i':
        case 'x':
        case 'X':
        case 'o':
            if(fd.mModifier == kModifierLongDouble)
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %b/%d/%u/%i/%x/%o modifier");
            }
            break;

        case 'c': // We accept %hc, %c, %lc, %I8c, %I16c, %I32c (regular, regular, wide, char, char16_t, char32_t)
        case 'C': // We accept %hC, %C, %lC, %I8C, %I16C, %I32C (regular, wide,    wide, char, char16_t, char32_t)
        case 's': // We accept %hs, %s, %ls, %I8s, %I16s, %I32s (regular, regular, wide, char, char16_t, char32_t)
        case 'S': // We accept %hS, %S, %lS, %I8s, %I16s, %I32s (regular, wide,    wide, char, char16_t, char32_t)
        {
            // Microsoft's library goes against the C and C++ standard: %s is 
            // not interpreted to mean char string but instead is interpreted 
            // to be either char or wchar_t depending on what the output
            // text fd is. This is non-standard but has the convenience
            // of allowing users to migrate between char and wchar_t usage
            // more easily. So we allow EASCANF_MS_STYLE_S_FORMAT to control this.

            if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierShort)
                fd.mModifier = kModifierChar;    
            else if(fd.mModifier == kModifierNone)
            {
                #if EASCANF_MS_STYLE_S_FORMAT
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
            else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %s/%c modifier");
            }

            if((c == 's') || (c == 'S'))
            {
                // We make %s be a special case of %[] whereby all non-space characters are accepted.
                // fd.mCharBitmap.SetAll();
                // fd.mCharBitmap.Clear(0x09); // Set tab (0x09),
                // fd.mCharBitmap.Clear(0x0a); //     LF (0x0a),
                // fd.mCharBitmap.Clear(0x0b); //     VT (0x0b),
                // fd.mCharBitmap.Clear(0x0c); //     FF (0x0c),
                // fd.mCharBitmap.Clear(0x0d); //     CR (0x0d),
                // fd.mCharBitmap.Clear(0x20); //     space (0x20) to zero.

                // Pre-calculated version of above:
                fd.mCharBitmap.mBits[0] = 0xffffc1ff;
                fd.mCharBitmap.mBits[1] = 0xfffffffe;
                fd.mCharBitmap.mBits[2] = 0xffffffff;
                fd.mCharBitmap.mBits[3] = 0xffffffff;
                fd.mCharBitmap.mBits[4] = 0xffffffff;
                fd.mCharBitmap.mBits[5] = 0xffffffff;
                fd.mCharBitmap.mBits[6] = 0xffffffff;
                fd.mCharBitmap.mBits[7] = 0xffffffff;
            }

            break;
        }

        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
        case 'a':
        case 'A':
            // The C99 Standard, section 7.24.2.2, specifies that %l and %L are the only modifiers that 
            // affect floating point types. %f = float, %lf = double, %Lf = long double. It doesn't say 
            // what the expected result is for using other modifiers with floating point types. We can 
            // choose to ignore these types or yield an error. We give an error. The VC++ Standard 
            // Library has inconsistent behaviour: it ignores the h in %hf, but in the case of %llf it 
            // reinterprets the format to be %lli. 

            if(fd.mModifier == kModifierLong)                // if %lf ...
                fd.mModifier = kModifierDouble;
            else if((fd.mModifier != kModifierLongDouble) && // if not %Lf ...
                    (fd.mModifier != kModifierNone))
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %e/%f/%g/%a modifier");
            }

            break;

        case 'p':
            if(sizeof(void*) == 2)
                fd.mModifier = kModifierInt16;
            else if(sizeof(void*) == 4)
                fd.mModifier = kModifierInt32;
            else
                fd.mModifier = kModifierInt64;

            fd.mnType = 'x';

            break;

        case '[':
        {
            // The C99 standard states (7.19.6.2 p12): 
            // Matches a non-empty sequence of bytes from a set of expected bytes (the scanset). The normal skip over 
            // white-space characters shall be suppressed in this case. The application shall ensure that the 
            // corresponding argument is a pointer to the initial byte of an array of char, signed char, or unsigned char
            // large enough to accept the sequence and a terminating null byte, which shall be added automatically.
            //
            // If an l (ell) qualifier is present, the input is a sequence of characters that begins in the initial shift state. 
            // Each character in the sequence shall be converted to a wide character as if by a call to the mbrtowc() function, 
            // with the conversion state described by an mbstate_t object initialized to zero before the first character is converted. 
            // The application shall ensure that the corresponding argument is a pointer to an array of wchar_t large enough to 
            // accept the sequence and the terminating null wide character, which shall be added automatically.
            //
            // The conversion specification includes all subsequent bytes in the fd string up to and including the matching 
            // right square bracket (']'). The bytes between the square brackets (the scanlist) comprise the scanset, 
            // unless the byte after the left square bracket is a circumflex ('^'), in which case the scanset contains all 
            // bytes that do not appear in the scanlist between the circumflex and the right square bracket. If the conversion 
            // specification begins with "[]" or "[^]", the right square bracket is included in the scanlist and the next right 
            // square bracket is the matching right square bracket that ends the conversion specification; otherwise, the first 
            // right square bracket is the one that ends the conversion specification. If a '-' is in the scanlist and is not 
            // the first character, nor the second where the first character is a '^', nor the last character, the behavior is 
            // implementation-defined.

            bool bInclusive = true;

            if(fd.mModifier == kModifierShort)
               fd.mModifier =  kModifierChar;
            else if(fd.mModifier == kModifierLong)
                fd.mModifier = kModifierWChar;
            else if(fd.mModifier == kModifierNone)
            {
                #if EASCANF_MS_STYLE_S_FORMAT
                    fd.mModifier = (sizeof(*pFormat) == sizeof(char)) ? kModifierChar : kModifierWChar;
                #else
                    fd.mModifier = (sizeof(*pFormat) == sizeof(char16_t)) ? kModifierWChar : kModifierChar;  //TODO: This condition seems odd, needs review.
                #endif
            }
            else if((fd.mModifier < kModifierInt8) || (fd.mModifier > kModifierInt32)) // This expression assumes that Int8, Int16, Int32 are contiguous enum values.
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Invalid %[ modifier");
            }

            c = *++pFormatCurrent;

            if(c == '^')
            {
                bInclusive = false;
                c = *++pFormatCurrent;
            }

            if(c == ']') // The C99 standard requires that if there is an excluded ']' char, then it is the first char after [ or [^.
            {
                fd.mCharBitmap.Set32((char32_t)']');
                c = *++pFormatCurrent;
            }

            // To do: We need to read UTF8 character sequences here instead of just ascii values.
            EA_ASSERT((sizeof(char32_t) != sizeof(char)) || ((uint8_t)(char)c < 128)); // A c >= 128 refers to a UTF8 sequence, which we don't yet support.

            while(c && (c != ']'))  // Walk through the characters until we encounter a closing ']' char. Use '-' char to indicate character ranges, as in "a-d"
            {
                fd.mCharBitmap.Set32(c);

                if((pFormatCurrent[1] == '-') && pFormatCurrent[2] && (pFormatCurrent[2] != ']')) // If we have a character range specifier...
                {
                    while(++c <= pFormatCurrent[2])
                        fd.mCharBitmap.Set32(c);

                    pFormatCurrent += 2;
                }

                c = *++pFormatCurrent;
            }

            if(c) // At this point, c should be ']'
            {
                if(!bInclusive)
                    fd.mCharBitmap.NegateAll();
            }
            else
            {
                fd.mnType = kFormatError;
                EA_FAIL_MSG("Scanf: Missing format ] char");
            }

            break;
        }

        case 'n':
        {
            // The C99 standard states (7.19.6.2 p12): No input is consumed. The application shall ensure 
            // that the corresponding argument is a pointer to the integer into which shall be written the 
            // number of bytes read from the input so far by this call to the fscanf() functions. 
            // Execution of a %n conversion specification shall not increment the assignment nReadCount returned 
            // at the completion of execution of the function. No argument shall be converted, but one shall 
            // be consumed. If the conversion specification includes an assignment-suppressing character or 
            // a field width, the behavior is undefined.
            break;
        }

        default:
        {
            fd.mnType = kFormatError;
            EA_FAIL_MSG("Scanf: Invalid format.");
            break;
        }
    }

    *pFormatData = fd;

    return ++pFormatCurrent;
}

/////////////// Number reading ///////////////

uint64_t ReadUint64_8(ReadFunction8 pReadFunction, void* pContext,
                      uint64_t nMaxValue, int nBase, int nMaxFieldWidth,
                      int& nReadCount, int& bNegative, int& bIntegerOverflow)
{
    ReadIntegerState state       = kRISError;
    uint64_t         nValue      = 0;
    int              nSpaceCount = 0;
    const int        kRISDone    = kRISError | kRISEnd;
    const int        kRISSuccess = kRISAfterZero | kRISReadDigits | kRISEnd;

    nReadCount       = 0;
    bNegative        = 0;
    bIntegerOverflow = 0;

    if((nBase != 1) && (nBase <= 36) && (nMaxFieldWidth >= 1))
    {
        uint64_t nMaxValueCheck  = 0; // This is what we compare nValue to as we build nValue. It is always equal to nValue / nBase. We need to do this because otherwise we'd compare overflowed values.
        int      c;

        state = kRISLeadingSpace;

        c = pReadFunction(kReadActionRead, 0, pContext);
        nReadCount++;

        if(nBase)
            nMaxValueCheck = (nMaxValue / nBase);

        while((c != kReadError) && (nReadCount <= nMaxFieldWidth) && ((state & kRISDone) == 0)) 
        {
            switch ((int)state)
            {
                case kRISLeadingSpace:
                {
                    if(Isspace((char8_t)c))
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nSpaceCount++;
                        // Stay in this state and read another char.
                    }
                    else
                    {
                        if(c == '-')
                        {
                            c = pReadFunction(kReadActionRead, 0, pContext);
                            nReadCount++;

                            bNegative = 1;
                        }
                        else if(c == '+')
                        {
                            c = pReadFunction(kReadActionRead, 0, pContext);
                            nReadCount++;
                        }

                        state = kRISZeroTest;
                    }

                    break;
                }

                case kRISZeroTest:
                {
                    if(((nBase == 0) || (nBase == 16)) && (c == '0')) // If nBase == 0, then we should expect hex (0x1234) or octal (01234)
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nReadCount++;

                        state = kRISAfterZero;
                    }
                    else
                    {
                        if(nBase == 0) // If the base hasn't been determined yet (e.g. by leading "0x"), then it must be 10.
                            nBase = 10;

                        if(nMaxValueCheck == 0)  // If this hasn't been set yet...
                            nMaxValueCheck = (nMaxValue / nBase);

                        state = kRISReadFirstDigit;
                    }

                    break;
                }

                case kRISAfterZero:
                {
                    if((c == 'x') || (c == 'X'))
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nReadCount++;

                        nBase = 16;
                        state = kRISReadFirstDigit;
                    }
                    else
                    {
                        if(nBase == 0)
                            nBase = 8;

                        state = kRISReadDigits;
                    }

                    if(nMaxValueCheck == 0)  // If this hasn't been set yet...
                        nMaxValueCheck = (nMaxValue / nBase);

                    break;
                }

                case kRISReadFirstDigit:
                case kRISReadDigits:
                {
                    const int cDigit = (c - '0');

                    if((unsigned)cDigit < 10)  // If c is compatible with base 2, 8, 10 ...
                    {
                        if(cDigit >= nBase)
                        {
                            if(state == kRISReadDigits)
                                state = kRISEnd;
                            else
                                state = kRISError;

                            break;
                        }

                        c = cDigit;
                    }
                    else  //Else we may have a hex digit, but we only pay attention to it if it's compatible with nBase (e.g. base 16).
                    {
                        int      cHex; // Actually it might be something other than hex if we are using a screwy base such as 18.
                        char8_t cLower;

                        // If the base is > 10 and if c is a char that can represent a digit in the base...
                        if((nBase > 10) && ((cLower = Tolower((char8_t)c)) >= 'a') && ((cHex = (10 + (int)cLower - 'a')) < nBase))
                            c = cHex;
                        else
                        {
                            if(state == kRISReadDigits)
                                state = kRISEnd;
                            else
                                state = kRISError;

                            break;
                        }
                    }

                    if(nValue > nMaxValueCheck)
                        bIntegerOverflow = 1;

                    nValue *= nBase;

                    EA_ASSERT(c >= 0);
                    if((unsigned)c > (nMaxValue - nValue))
                        bIntegerOverflow = 1;

                    nValue += c;
                    state = kRISReadDigits;

                    c = pReadFunction(kReadActionRead, 0, pContext);
                    nReadCount++;

                    break;
                }

            } // switch()

        } // while()

        // Return the final char back to the stream. It will typically be a 0 (nul terminator) char.
        pReadFunction(kReadActionUnread, c, pContext);

    } // if()

    if(state & kRISSuccess)
        nReadCount += nSpaceCount - 1;  // -1 because we un-read the last char above.
    else
    {
        nValue     = 0;
        nReadCount = 0;
    }

    return nValue;
}

uint64_t ReadUint64_16(ReadFunction16 pReadFunction, void* pContext,
                      uint64_t nMaxValue, int nBase, int nMaxFieldWidth,
                      int& nReadCount, int& bNegative, int& bIntegerOverflow)
{
    ReadIntegerState state       = kRISError;
    uint64_t         nValue      = 0;
    int              nSpaceCount = 0;
    const int        kRISDone    = kRISError | kRISEnd;
    const int        kRISSuccess = kRISAfterZero | kRISReadDigits | kRISEnd;

    nReadCount       = 0;
    bNegative        = 0;
    bIntegerOverflow = 0;

    if((nBase != 1) && (nBase <= 36) && (nMaxFieldWidth >= 1))
    {
        uint64_t nMaxValueCheck  = 0; // This is what we compare nValue to as we build nValue. It is always equal to nValue / nBase. We need to do this because otherwise we'd compare overflowed values.
        int      c;

        state = kRISLeadingSpace;

        c = pReadFunction(kReadActionRead, 0, pContext);
        nReadCount++;

        if(nBase)
            nMaxValueCheck = (nMaxValue / nBase);

        while((c != kReadError) && (nReadCount <= nMaxFieldWidth) && ((state & kRISDone) == 0)) 
        {
            switch ((int)state)
            {
                case kRISLeadingSpace:
                {
                    if(Isspace((char16_t)c))
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nSpaceCount++;
                        // Stay in this state and read another char.
                    }
                    else
                    {
                        if(c == '-')
                        {
                            c = pReadFunction(kReadActionRead, 0, pContext);
                            nReadCount++;

                            bNegative = 1;
                        }
                        else if(c == '+')
                        {
                            c = pReadFunction(kReadActionRead, 0, pContext);
                            nReadCount++;
                        }

                        state = kRISZeroTest;
                    }

                    break;
                }

                case kRISZeroTest:
                {
                    if(((nBase == 0) || (nBase == 16)) && (c == '0')) // If nBase == 0, then we should expect hex (0x1234) or octal (01234)
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nReadCount++;

                        state = kRISAfterZero;
                    }
                    else
                    {
                        if(nBase == 0) // If the base hasn't been determined yet (e.g. by leading "0x"), then it must be 10.
                            nBase = 10;

                        if(nMaxValueCheck == 0)  // If this hasn't been set yet...
                            nMaxValueCheck = (nMaxValue / nBase);

                        state = kRISReadFirstDigit;
                    }

                    break;
                }

                case kRISAfterZero:
                {
                    if((c == 'x') || (c == 'X'))
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nReadCount++;

                        nBase = 16;
                        state = kRISReadFirstDigit;
                    }
                    else
                    {
                        if(nBase == 0)
                            nBase = 8;

                        state = kRISReadDigits;
                    }

                    if(nMaxValueCheck == 0)  // If this hasn't been set yet...
                        nMaxValueCheck = (nMaxValue / nBase);

                    break;
                }

                case kRISReadFirstDigit:
                case kRISReadDigits:
                {
                    const int cDigit = (c - '0');

                    if((unsigned)cDigit < 10)  // If c is compatible with base 2, 8, 10 ...
                    {
                        if(cDigit >= nBase)
                        {
                            if(state == kRISReadDigits)
                                state = kRISEnd;
                            else
                                state = kRISError;

                            break;
                        }

                        c = cDigit;
                    }
                    else  //Else we may have a hex digit, but we only pay attention to it if it's compatible with nBase (e.g. base 16).
                    {
                        int      cHex; // Actually it might be something other than hex if we are using a screwy base such as 18.
                        char16_t cLower;

                        // If the base is > 10 and if c is a char that can represent a digit in the base...
                        if((nBase > 10) && ((cLower = Tolower((char16_t)c)) >= 'a') && ((cHex = (10 + (int)cLower - 'a')) < nBase))
                            c = cHex;
                        else
                        {
                            if(state == kRISReadDigits)
                                state = kRISEnd;
                            else
                                state = kRISError;

                            break;
                        }
                    }

                    if(nValue > nMaxValueCheck)
                        bIntegerOverflow = 1;

                    nValue *= nBase;

                    EA_ASSERT(c >= 0);
                    if((unsigned)c > (nMaxValue - nValue))
                        bIntegerOverflow = 1;

                    nValue += c;
                    state = kRISReadDigits;

                    c = pReadFunction(kReadActionRead, 0, pContext);
                    nReadCount++;

                    break;
                }

            } // switch()

        } // while()

        // Return the final char back to the stream. It will typically be a 0 (nul terminator) char.
        pReadFunction(kReadActionUnread, c, pContext);

    } // if()

    if(state & kRISSuccess)
        nReadCount += nSpaceCount - 1;  // -1 because we un-read the last char above.
    else
    {
        nValue     = 0;
        nReadCount = 0;
    }

    return nValue;
}

uint64_t ReadUint64_32(ReadFunction32 pReadFunction, void* pContext,
                      uint64_t nMaxValue, int nBase, int nMaxFieldWidth,
                      int& nReadCount, int& bNegative, int& bIntegerOverflow)
{
    ReadIntegerState state       = kRISError;
    uint64_t         nValue      = 0;
    int              nSpaceCount = 0;
    const int        kRISDone    = kRISError | kRISEnd;
    const int        kRISSuccess = kRISAfterZero | kRISReadDigits | kRISEnd;

    nReadCount       = 0;
    bNegative        = 0;
    bIntegerOverflow = 0;

    if((nBase != 1) && (nBase <= 36) && (nMaxFieldWidth >= 1))
    {
        uint64_t nMaxValueCheck  = 0; // This is what we compare nValue to as we build nValue. It is always equal to nValue / nBase. We need to do this because otherwise we'd compare overflowed values.
        int      c;

        state = kRISLeadingSpace;

        c = pReadFunction(kReadActionRead, 0, pContext);
        nReadCount++;

        if(nBase)
            nMaxValueCheck = (nMaxValue / nBase);

        while((c != kReadError) && (nReadCount <= nMaxFieldWidth) && ((state & kRISDone) == 0)) 
        {
            switch ((int)state)
            {
                case kRISLeadingSpace:
                {
                    if(Isspace((char32_t)c))
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nSpaceCount++;
                        // Stay in this state and read another char.
                    }
                    else
                    {
                        if(c == '-')
                        {
                            c = pReadFunction(kReadActionRead, 0, pContext);
                            nReadCount++;

                            bNegative = 1;
                        }
                        else if(c == '+')
                        {
                            c = pReadFunction(kReadActionRead, 0, pContext);
                            nReadCount++;
                        }

                        state = kRISZeroTest;
                    }

                    break;
                }

                case kRISZeroTest:
                {
                    if(((nBase == 0) || (nBase == 16)) && (c == '0')) // If nBase == 0, then we should expect hex (0x1234) or octal (01234)
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nReadCount++;

                        state = kRISAfterZero;
                    }
                    else
                    {
                        if(nBase == 0) // If the base hasn't been determined yet (e.g. by leading "0x"), then it must be 10.
                            nBase = 10;

                        if(nMaxValueCheck == 0)  // If this hasn't been set yet...
                            nMaxValueCheck = (nMaxValue / nBase);

                        state = kRISReadFirstDigit;
                    }

                    break;
                }

                case kRISAfterZero:
                {
                    if((c == 'x') || (c == 'X'))
                    {
                        c = pReadFunction(kReadActionRead, 0, pContext);
                        nReadCount++;

                        nBase = 16;
                        state = kRISReadFirstDigit;
                    }
                    else
                    {
                        if(nBase == 0)
                            nBase = 8;

                        state = kRISReadDigits;
                    }

                    if(nMaxValueCheck == 0)  // If this hasn't been set yet...
                        nMaxValueCheck = (nMaxValue / nBase);

                    break;
                }

                case kRISReadFirstDigit:
                case kRISReadDigits:
                {
                    const int cDigit = (c - '0');

                    if((unsigned)cDigit < 10)  // If c is compatible with base 2, 8, 10 ...
                    {
                        if(cDigit >= nBase)
                        {
                            if(state == kRISReadDigits)
                                state = kRISEnd;
                            else
                                state = kRISError;

                            break;
                        }

                        c = cDigit;
                    }
                    else  //Else we may have a hex digit, but we only pay attention to it if it's compatible with nBase (e.g. base 16).
                    {
                        int      cHex; // Actually it might be something other than hex if we are using a screwy base such as 18.
                        char32_t cLower;

                        // If the base is > 10 and if c is a char that can represent a digit in the base...
                        if((nBase > 10) && ((cLower = Tolower((char32_t)c)) >= 'a') && ((cHex = (10 + (int)cLower - 'a')) < nBase))
                            c = cHex;
                        else
                        {
                            if(state == kRISReadDigits)
                                state = kRISEnd;
                            else
                                state = kRISError;

                            break;
                        }
                    }

                    if(nValue > nMaxValueCheck)
                        bIntegerOverflow = 1;

                    nValue *= nBase;

                    EA_ASSERT(c >= 0);
                    if((unsigned)c > (nMaxValue - nValue))
                        bIntegerOverflow = 1;

                    nValue += c;
                    state = kRISReadDigits;

                    c = pReadFunction(kReadActionRead, 0, pContext);
                    nReadCount++;

                    break;
                }

            } // switch()

        } // while()

        // Return the final char back to the stream. It will typically be a 0 (nul terminator) char.
        pReadFunction(kReadActionUnread, c, pContext);

    } // if()

    if(state & kRISSuccess)
        nReadCount += nSpaceCount - 1;  // -1 because we un-read the last char above.
    else
    {
        nValue     = 0;
        nReadCount = 0;
    }

    return nValue;
}

} // namespace ScanfLocal
} // namespace StdC
} // namespace EA

//
//  Base64.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-17.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Base64.h"

#include <algorithm>

using namespace Sexy;

static uchar gURLEncodeTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
static uchar gStandardEncodeTable[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static uchar gStandardDecodeTable[256];
static uchar gURLDecodeTable[256];

/////////////// Lifecycle ///////////////

Base64::Base64()
{
    SetMode(STANDARD);
}

Base64::Base64(Mode mode)
{
    SetMode(mode);
}

/////////////// Accessors ///////////////

void Base64::SetMode(Mode mode)
{
    mMode = mode;
    if (mode == URL)
    {
        SelectTable(gURLEncodeTable, gURLDecodeTable);
        mPaddingChar = 0;
    }
    else
    {
        SelectTable(gStandardEncodeTable, gStandardDecodeTable);
        mPaddingChar = '=';
    }
}

void Base64::SelectTable(uchar* encodeTable, uchar* decodeTable)
{
    mEncodeTable = encodeTable;
    mDecodeTable = decodeTable;
    if (*decodeTable != 0)
        return;
    std::fill_n(decodeTable, 256, 65);
    for (int i = 0; i < 64; i++)
        mDecodeTable[mEncodeTable[i]] = i;
}

size_t Base64::SizeForEncodeBuffer(size_t inputLength) const
{
    return (inputLength + 2) / 3 * 4;
}

size_t Base64::SizeForDecodeBuffer(size_t inputLength) const
{
    return (inputLength + 3) / 4 * 3;
}

/////////////// Encoding ///////////////


size_t Base64::Encode(uchar* output, const uchar* input, size_t inputLength) const
{
	uchar* out = output;
	while (inputLength > 2)
	{
		*out++ = mEncodeTable[input[0] >> 2];
		*out++ = mEncodeTable[((input[0] & 0x3) << 4) + (input[1] >> 4)];
		*out++ = mEncodeTable[((input[1] & 0xf) << 2) + (input[2] >> 6)];
		*out++ = mEncodeTable[input[2] & 0x3f];
		input += 3;
		inputLength -= 3;
	}
	if (inputLength > 1)
	{
		*out++ = mEncodeTable[input[0] >> 2];
		*out++ = mEncodeTable[((input[0] & 0x3) << 4) + (input[1] >> 4)];
		*out++ = mEncodeTable[(input[1] & 0xf) << 2];
		if (mPaddingChar)
			*out++ = mPaddingChar;
	}
	else if (inputLength > 0)
	{
		*out++ = mEncodeTable[input[0] >> 2];
		*out++ = mEncodeTable[(input[0] & 0x3) << 4];
		if (mPaddingChar)
		{
			*out++ = mPaddingChar;
			*out++ = mPaddingChar;
		}
	}
	return out - output;
}

void Base64::Encode(Buffer* outputBuffer, const uchar* input, size_t inputLength)
{
    outputBuffer->Resize(SizeForEncodeBuffer(inputLength));
    Encode(outputBuffer->GetDataPtr(), input, inputLength);
}

void Base64::Encode(Buffer* outputBuffer, const Buffer* inputBuffer)
{
    Encode(outputBuffer, inputBuffer->GetDataPtr(), inputBuffer->GetDataLen());
}

/////////////// Decoding ///////////////

size_t Base64::Decode(uchar* output, const uchar* input, size_t inputLength) const
{
    uchar* out = output;
    size_t i = 0;
    while (i < inputLength)
    {
        uchar c = input[i];
        if (c == mPaddingChar)
            break;
        uchar v = mDecodeTable[c];
        if (v == 65)
            break;
        switch (i++ & 3)
        {
        case 0:
            *out = v << 2;
            break;
        case 1:
            *out++ |= v >> 4;
            *out = v << 4;
            break;
        case 2:
            *out++ |= v >> 2;
            *out = v << 6;
            break;
        case 3:
            *out++ |= v;
            break;
        }
    }
    return out - output;
}

void Base64::Decode(Buffer* outputBuffer, const uchar* input, size_t inputLength)
{
    outputBuffer->Resize(SizeForEncodeBuffer(inputLength));
    Decode(outputBuffer->GetDataPtr(), input, inputLength);
}

void Base64::Decode(Buffer* outputBuffer, const Buffer* inputBuffer)
{
    Decode(outputBuffer, inputBuffer->GetDataPtr(), inputBuffer->GetDataLen());
}

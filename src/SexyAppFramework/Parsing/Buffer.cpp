//
//  Buffer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/Buffer.h"
#include <EASTL/algorithm.h>

using namespace Sexy;

static bool bCrcTableGenerated = false;
static unsigned long crc_table[256];

static char* gWebEncodeMap = ".-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

static int gWebDecodeMap[256] = 
{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
-1, -1, -1, 0, -1, 1, 0, -1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1, -1, -1, -1, -1
, -1, -1, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29
, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, -1, -1, 38, 39, 40, 41, 42, 43
, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

/////////////// CRC ///////////////

// Generate the table of CRC remainders for all possible bytes.
static void GenerateCRCTable()
{
	bCrcTableGenerated = true;

	int i, j;
	unsigned long crc_accum;
	for (i = 0; i < 256; i++)
	{
		crc_accum = ((unsigned long)i << 24);
		for (j = 0; j < 8; j++)
		{
			if (crc_accum & 0x80000000L)
				crc_accum = (crc_accum << 1) ^ 0x04c11db7L;
			else
				crc_accum = (crc_accum << 1);
		}
		crc_table[i] = crc_accum;
	}
}

// Update the CRC on the data block one byte at a time.
static unsigned long UpdateCRC(unsigned long crc_accum, const char* data_blk_ptr, int data_blk_size)
{
	if (!bCrcTableGenerated)
		GenerateCRCTable();

	int i, j;
	for (j = 0; j < data_blk_size; j++)
	{
		i = ((int)(crc_accum >> 24) ^ *data_blk_ptr++) & 0xff;
		crc_accum = (crc_accum << 8) ^ crc_table[i];
	}
	return crc_accum;
}

ulong Buffer::GetCRC32(ulong theSeed) const
{
	ulong aCRC = theSeed;
	if (mData.size())
		return UpdateCRC(theSeed, (const char*)&mData[0], (int)mData.size());
	return aCRC;
}

/////////////// Reading ///////////////

int8 Buffer::ReadInt8() const
{
	return ReadByte();
}

bool Buffer::AtEnd() const
{
	return mReadBitPos >= mDataBitSize;
}

void Buffer::Clear()
{
	mReadBitPos = 0;
	mWriteBitPos = 0;
	mDataBitSize = 0;
	mData.clear();
}

int Buffer::GetDataLen() const
{
	return (mDataBitSize + 7) / 8;
}

short Buffer::ReadShort() const
{
	short aShort = ReadByte();
	aShort |= ReadByte() << 8;
	return aShort;
}

Buffer::~Buffer()
{
}

short Buffer::ReadInt16() const
{
	short aShort = ReadByte();
	aShort |= ReadByte() << 8;
	return aShort;
}

uchar Buffer::ReadByte() const
{
	if ((mReadBitPos + 7) / 8 >= (int)mData.size())
		return 0;

	if ((mReadBitPos & 7) == 0)
	{
		uchar aByte = mData[mReadBitPos / 8];
		mReadBitPos += 8;
		return aByte;
	}

	int aBytePos = mReadBitPos / 8;
	int aBitPos = mReadBitPos % 8;
	uchar aByte = mData[aBytePos] >> aBitPos;
	aByte |= mData[aBytePos + 1] << (8 - aBitPos);
	mReadBitPos += 8;
	return aByte;
}

int Buffer::ReadInt() const
{
	int aInt = ReadByte();
	aInt |= ReadByte() << 8;
	aInt |= ReadByte() << 16;
	aInt |= ReadByte() << 24;
	return aInt;
}

int64 Buffer::ReadInt64() const
{
	int64 aLong = ReadByte();
	aLong |= (int64)ReadByte() << 8;
	aLong |= (int64)ReadByte() << 16;
	aLong |= (int64)ReadByte() << 24;
	aLong |= (int64)ReadByte() << 32;
	aLong |= (int64)ReadByte() << 40;
	aLong |= (int64)ReadByte() << 48;
	aLong |= (int64)ReadByte() << 56;
	return aLong;
}

void Buffer::ReadBytes(uchar* theData, int theCount) const
{
	for (int i = 0; i < theCount; i++)
		theData[i] = ReadByte();
}

void Buffer::ReadBuffer(ByteVector* theByteVector) const
{
	theByteVector->clear();
	int aLen = ReadInt32();
	if (aLen > 0)
	{
		theByteVector->resize(aLen);
		ReadBytes(theByteVector->data(), aLen);
	}
	else
		theByteVector->clear();
}

void Buffer::ReadBuffer(Buffer* theBuffer) const
{
	ReadBuffer(&theBuffer->mData);
	theBuffer->mWriteBitPos = theBuffer->mDataBitSize = theBuffer->mData.size() * 8;
}

std::string Buffer::ReadLine() const
{
	std::string aString;
	for (;;)
	{
		uchar aChar = ReadByte();
		if (aChar == 10)
			break;
		else if (aChar == 0)
			break;
		else if (aChar != 13)
			aString += aChar;
	}
	return aString;
}

std::wstring Buffer::ReadUTF8String() const
{
	if ((mReadBitPos & 7) != 0)
		mReadBitPos = (mReadBitPos + 8) & ~7;

	std::wstring aString;
	int aLen = ReadShort();

	if (aLen == 0)
		return _S("");

	const char* aData = (const char*)(&mData[mReadBitPos/8]);
	int aDataSizeBytes = (mDataBitSize - mReadBitPos)/8;

	int i;
	for (i = 0; aDataSizeBytes > 0 && i < aLen; ++i)
	{
		wchar_t aChar;
		int aConsumed = GetNextUTF8CharFromStream(&aData, aDataSizeBytes, &aChar);
		if (aConsumed == 0)
			break;
		aDataSizeBytes -= aConsumed;
		mReadBitPos += 8 * aConsumed;

		aString += aChar;
	}

	return aString;
}

std::wstring Buffer::ReadUTF8Line() const
{
	if ((mReadBitPos & 7) != 0)
		mReadBitPos = (mReadBitPos + 8) & ~7;

	std::wstring aString;

	const char* aData = (const char*)(&mData[mReadBitPos/8]);
	int aDataSizeBytes = (mDataBitSize - mReadBitPos)/8;

	while (aDataSizeBytes > 0)
	{
		wchar_t aChar;
		int aConsumed = GetNextUTF8CharFromStream(&aData, aDataSizeBytes, &aChar);
		if (aConsumed == 0)
			break;
		aDataSizeBytes -= aConsumed;
		mReadBitPos += 8 * aConsumed;

		if (aChar == '\n')
			break;
		aString += aChar;
	}

	return aString;
}

std::wstring Buffer::UTF8ToWideString() const
{
	const char* aPtr = (const char*)GetDataPtr();
	int aLen = GetDataLen();
	std::wstring aString;
	aString.reserve(aLen);
	bool isFirst = true;
	while (aLen > 0)
	{
		wchar_t aChar;
		int aNumChars = GetNextUTF8CharFromStream(&aPtr, aLen, &aChar);
		if (aNumChars == 0)
			break;
		aLen -= aNumChars;
		if (!isFirst || aChar != 0xFEFF)
			aString += aChar;
		isFirst = false;
	}
	return aString;
}

uchar* Buffer::GetDataPtr()
{
	if (mData.size() > 0)
		return mData.data();
	return NULL;
}

const uchar* Buffer::GetDataPtr() const
{
	if (mData.size() > 0)
		return mData.data();
	return NULL;
}

/////////////// Writing ///////////////

void Buffer::WriteByte(uchar theByte)
{
	if ((mWriteBitPos & 7) == 0)
		mData.push_back((uchar)theByte);
	else
	{
		int aBytePos = mWriteBitPos / 8;
		int aBitPos = mWriteBitPos % 8;
		mData[aBytePos] |= theByte << aBitPos;
		mData.push_back(theByte >> (8 - aBitPos));
	}

	mWriteBitPos += 8;
	if (mWriteBitPos > mDataBitSize)
		mDataBitSize = mWriteBitPos;
}

void Buffer::WriteBytes(const uchar* theByte, size_t theCount)
{
	if ((mWriteBitPos & 7) == 0)
	{
		mData.insert(mData.end(), theByte, theByte + theCount);
		mWriteBitPos += (int)theCount * 8;
		if (mWriteBitPos > mDataBitSize)
			mDataBitSize = mWriteBitPos;
	}
	else
	{
		for (size_t i = 0; i < theCount; i++)
			WriteByte(theByte[i]);
	}
}

void Buffer::WriteLine(const std::string& theString)
{
	WriteBytes((const uchar*)(theString + "\r\n").c_str(), (int)theString.length() + 2);
}

void Buffer::SetData(const ByteVector& theBuffer)
{
	mData = theBuffer;
	mWriteBitPos = mDataBitSize = mData.size() * 8;
}

void Buffer::SetData(const uchar* thePtr, int theCount)
{
	mData.clear();
	mData.reserve(theCount);
	mData.insert(mData.begin(), thePtr, thePtr + theCount);
	mWriteBitPos = mDataBitSize = mData.size() * 8;
}

/////////////// Lifecycle ///////////////

Buffer::Buffer()
	: mDataBitSize(0)
	, mReadBitPos(0)
	, mWriteBitPos(0)
{
}

void Buffer::Reserve(uint32 bytes)
{
	if (bytes > (uint32)mData.size())
		mData.reserve(bytes);
}

void Buffer::Resize(uint32 bytes)
{
	Clear();
	mDataBitSize = bytes * 8;
	mData.resize(bytes);
}

void Buffer::ResizeNonDestructive(size_t bytes)
{
	mDataBitSize = bytes * 8;
	mReadBitPos = std::min(mReadBitPos, mDataBitSize);
	mWriteBitPos = std::min(mWriteBitPos, mDataBitSize);
	mData.resize(bytes);
}

/////////////// Reading (cont.) ///////////////

int Buffer::GetBitsAvailable() const
{
	if (AtEnd())
		return 0;
	return mDataBitSize - mReadBitPos;
}

int Buffer::GetBytesAvailable() const
{
	return GetBitsAvailable() / 8;
}

int32 Buffer::ReadInt32() const
{
	int32 aInt = ReadByte();
	aInt |= ReadByte() << 8;
	aInt |= ReadByte() << 16;
	aInt |= ReadByte() << 24;
	return aInt;
}

std::string Buffer::ReadString() const
{
	std::string aString;
	int aLen = ReadShort();
	for (int i = 0; i < aLen; i++)
		aString += ReadByte();
	return aString;
}

/////////////// Writing (cont.) ///////////////

void Buffer::WriteShort(short theShort)
{
	WriteByte(theShort);
	WriteByte(theShort >> 8);
}

void Buffer::WriteInt16(short theShort)
{
	WriteByte(theShort);
	WriteByte(theShort >> 8);
}

void Buffer::WriteInt64(int64 theLong)
{
	WriteByte(theLong);
	WriteByte(theLong >> 8);
	WriteByte(theLong >> 16);
	WriteByte(theLong >> 24);
	WriteByte(theLong >> 32);
	WriteByte(theLong >> 40);
	WriteByte(theLong >> 48);
	WriteByte(theLong >> 56);
}

void Buffer::WriteBuffer(const ByteVector& theBuffer)
{
	WriteInt32(theBuffer.size());
	for (int i = 0; i < (int)theBuffer.size(); i++)
		WriteByte(theBuffer[i]);
}

void Buffer::WriteString(const std::string& theString)
{
	WriteInt16(theString.length());
	for (int i = 0; i < (int)theString.length(); i++)
		WriteByte(theString[i]);
}

bool Buffer::ReadBoolean() const
{
	return ReadByte() != 0;
}

float Buffer::ReadFloat() const
{
	int aInt = ReadByte();
	aInt |= ReadByte() << 8;
	aInt |= ReadByte() << 16;
	aInt |= ReadByte() << 24;
	return *(float*)&aInt;
}

SexyTransform2D Buffer::ReadTransform2D() const
{
	SexyTransform2D aTrans;
	aTrans.m00 = ReadFloat();
	aTrans.m01 = ReadFloat();
	aTrans.m02 = ReadFloat();
	aTrans.m10 = ReadFloat();
	aTrans.m11 = ReadFloat();
	aTrans.m12 = ReadFloat();
	aTrans.m20 = ReadFloat();
	aTrans.m21 = ReadFloat();
	aTrans.m22 = ReadFloat();
	return aTrans;
}

double Buffer::ReadDouble() const
{
	int64 aLong = ReadByte();
	aLong |= (int64)ReadByte() << 8;
	aLong |= (int64)ReadByte() << 16;
	aLong |= (int64)ReadByte() << 24;
	aLong |= (int64)ReadByte() << 32;
	aLong |= (int64)ReadByte() << 40;
	aLong |= (int64)ReadByte() << 48;
	aLong |= (int64)ReadByte() << 56;
	return *(double*)&aLong;
}

FPoint Buffer::ReadFPoint() const
{
	FPoint aPoint;
	aPoint.mX = ReadDouble();
	aPoint.mY = ReadDouble();
	return aPoint;
}

SexyString Buffer::ReadSexyString() const
{
	int aLen = ReadInt16();
	SexyString aString;
	for (int i = 0; i < aLen; i++)
	{
		wchar_t aChar;
		ReadBytes((uchar*)&aChar, 4);
		aString += aChar;
	}
	return aString;
}

void Buffer::SeekFront() const
{
	mReadBitPos = 0;
}

int Buffer::GetDataLenBits() const
{
	return mDataBitSize;
}

bool Buffer::PastEnd() const
{
	return mReadBitPos > mDataBitSize;
}

void Buffer::WriteBoolean(bool theBool)
{
	WriteByte(theBool);
}

void Buffer::WriteInt8(int8 theInt8)
{
	WriteByte(theInt8);
}

void Buffer::WriteInt(int theInt)
{
	WriteByte(theInt);
	WriteByte(theInt >> 8);
	WriteByte(theInt >> 16);
	WriteByte(theInt >> 24);
}

void Buffer::WriteInt32(int32 theInt32)
{
	WriteByte(theInt32);
	WriteByte(theInt32 >> 8);
	WriteByte(theInt32 >> 16);
	WriteByte(theInt32 >> 24);
}

void Buffer::WriteFloat(float theFloat)
{
	int aInt = *(int*)&theFloat;
	WriteByte(aInt);
	WriteByte(aInt >> 8);
	WriteByte(aInt >> 16);
	WriteByte(aInt >> 24);
}

void Buffer::WriteTransform2D(SexyTransform2D theTrans)
{
	WriteFloat(theTrans.m00);
	WriteFloat(theTrans.m01);
	WriteFloat(theTrans.m02);
	WriteFloat(theTrans.m10);
	WriteFloat(theTrans.m11);
	WriteFloat(theTrans.m12);
	WriteFloat(theTrans.m20);
	WriteFloat(theTrans.m21);
	WriteFloat(theTrans.m22);
}

void Buffer::WriteUTF8String(const std::wstring& theString)
{
	if ((mWriteBitPos & 7) != 0)
		mWriteBitPos = (mWriteBitPos + 8) & ~7;

	WriteShort((short) theString.length());
	for (int i = 0; i < (int)theString.length(); ++i)
	{
		const unsigned int c = (unsigned int)theString[i];
		if (c < 0x80)
		{
			WriteByte((uchar)c);
		}
		else if (c < 0x800) 
		{
			WriteByte((uchar)(0xC0 | (c>>6)));
			WriteByte((uchar)(0x80 | (c & 0x3F)));
		}
		else if (c < 0x10000) 
		{
			WriteByte((uchar)(0xE0 | c>>12));
			WriteByte((uchar)(0x80 | ((c>>6) & 0x3F)));
			WriteByte((uchar)(0x80 | (c & 0x3F)));
		}
		else if (c < 0x110000) 
		{
			WriteByte((uchar)(0xF0 | (c>>18)));
			WriteByte((uchar)(0x80 | ((c>>12) & 0x3F)));
			WriteByte((uchar)(0x80 | ((c>>6) & 0x3F)));
			WriteByte((uchar)(0x80 | (c & 0x3F)));
		}
	}
}

void Buffer::WriteDouble(double theDouble)
{
	int64 aLong = *(int64*)&theDouble;
	WriteByte(aLong);
	WriteByte(aLong >> 8);
	WriteByte(aLong >> 16);
	WriteByte(aLong >> 24);
	WriteByte(aLong >> 32);
	WriteByte(aLong >> 40);
	WriteByte(aLong >> 48);
	WriteByte(aLong >> 56);
}

void Buffer::WriteFPoint(FPoint thePoint)
{
	WriteDouble(thePoint.mX);
	WriteDouble(thePoint.mY);
}

void Buffer::WriteSexyString(const SexyString& theString)
{
	WriteInt16(theString.length());
	WriteBytes((const uchar*)theString.c_str(), (int)theString.length() * 4L);
}

void Buffer::WriteBuffer(const Buffer& theBuffer)
{
	WriteBuffer(theBuffer.mData);
}

/////////////// Web strings ///////////////

std::string Buffer::ToWebString() const
{
	std::string aString;
	int aSizeBits = mWriteBitPos;

	int anOldReadBitPos = mReadBitPos;
	mReadBitPos = 0;

	char aStr[256];
	sprintf(aStr, "%08X", aSizeBits);
	aString += aStr;

	int aNumChars = (aSizeBits + 5) / 6;
	for (int aCharNum = 0; aCharNum < aNumChars; aCharNum++)
		aString += gWebEncodeMap[ReadNumBits(6, false)];

	mReadBitPos = anOldReadBitPos;

	return aString;
}

void Buffer::FromWebString(const std::string& theString)
{
	Clear();

	if (theString.size() < 4)
		return;

	int aSizeBits = 0;

	for (int aDigitNum = 0; aDigitNum < 8; aDigitNum++)
	{
		char aChar = theString[aDigitNum];
		int aVal = 0;

		if ((aChar >= '0') && (aChar <= '9'))
			aVal = aChar - '0';
		else if ((aChar >= 'A') && (aChar <= 'F'))
			aVal = (aChar - 'A') + 10;
		else if ((aChar >= 'a') && (aChar <= 'f'))
			aVal = (aChar - 'f') + 10;

		aSizeBits += (aVal << ((7 - aDigitNum) * 4));
	}

	int aCharIdx = 8;
	int aNumBitsLeft = aSizeBits;
	while (aNumBitsLeft > 0)
	{
		uchar aChar = theString[aCharIdx++];
		int aVal = gWebDecodeMap[aChar];
		int aNumBits = eastl::min_alt((int)aNumBitsLeft, 6);
		WriteNumBits(aVal, aNumBits);
		aNumBitsLeft -= aNumBits;
	}

	SeekFront();
}

/////////////// Bits ///////////////

void Buffer::WriteNumBits(int theNum, int theBits)
{
	for (int aBitNum = 0; aBitNum < theBits; aBitNum++)
	{
		if ((mWriteBitPos & 7) == 0)
			mData.push_back(0);

		if ((theNum & (1 << aBitNum)) != 0)
			mData[mWriteBitPos / 8] |= (1 << (mWriteBitPos % 8));

		mWriteBitPos++;
	}

	if (mWriteBitPos > mDataBitSize)
		mDataBitSize = mWriteBitPos;
}

/////////////// Varints ///////////////

void Buffer::WriteBase128VarIntS32(int32 theInt32)
{
	WriteBase128VarIntU32((theInt32 << 1) ^ (theInt32 >> 31));
}

void Buffer::WriteBase128VarIntS64(int64 theInt64)
{
	WriteBase128VarIntU64((theInt64 << 1) ^ (theInt64 >> 63));
}

int32 Buffer::ReadBase128VarIntU32() const
{
	uint32 aValue = 0;
	int aShift = 0;
	int8 aByte;
	do
	{
		aByte = ReadInt8();
		aValue |= (aByte & 0x7f) << aShift;
		aShift += 7;
	}
	while (aByte < 0);
	return aValue;
}

int64 Buffer::ReadBase128VarIntU64() const
{
	uint64 aValue = 0;
	int64 aShift = 0;
	int8 aByte;
	do
	{
		aByte = ReadInt8();
		aValue |= (uint64)(aByte & 0x7f) << aShift;
		aShift += 7;
	}
	while (aByte < 0);
	return aValue;
}

int32 Buffer::ReadBase128VarIntS32() const
{
	uint32 aValue = ReadBase128VarIntU32();
	return (aValue >> 1) ^ -(int32)(aValue & 1);
}

int64 Buffer::ReadBase128VarIntS64() const
{
	uint64 aValue = ReadBase128VarIntU64();
	return (aValue >> 1) ^ -(int64)(aValue & 1);
}

void Buffer::WriteBase128VarIntU64(int64 inX)
{
	uint64 x = (uint64)inX;
	do
	{
		uint8 aByte = x & 0x7f;
		x >>= 7;
		if (x)
			aByte |= 0x80;
		WriteInt8(aByte);
	}
	while (x);
}

void Buffer::WriteBase128VarIntU32(int32 inX)
{
	uint32 x = (uint32)inX;
	do
	{
		uint8 aByte = x & 0x7f;
		x >>= 7;
		if (x)
			aByte |= 0x80;
		WriteByte(aByte);
	}
	while (x);
}

int Buffer::GetBitsRequired(int theNum, bool isSigned)
{
	if (theNum < 0)
		theNum = ~theNum;
	int aNumBits = 0;
	while (theNum >= 1 << aNumBits)
		aNumBits++;
	return isSigned ? aNumBits + 1 : aNumBits;
}

int Buffer::ReadNumBits(int theBits, bool isSigned) const
{
	int aByteLength = (int) mData.size();

	int theNum = 0;
	bool bset = false;
	for (int aBitNum = 0; aBitNum < theBits; aBitNum++)
	{
		int aBytePos = mReadBitPos/8;

		if (aBytePos >= aByteLength)
			break;

		if (bset = (mData[aBytePos] & (1<<(mReadBitPos%8))) != 0)
			theNum |= 1<<aBitNum;

		mReadBitPos++;
	}

	if ((isSigned) && (bset)) // sign extend
		for (int aBitNum = theBits; aBitNum < 32; aBitNum++)
			theNum |= 1<<aBitNum;

	return theNum;
}

//
//  RtSerialRtonDecodeBuffer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-23.
//
#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/RtId.h"
#include "SexyAppFramework/RtSerial.h"

using namespace Sexy;

namespace
{
class RtonToMemConverter
{
public:
	typedef eastl::hash_map<std::string, uint32, eastl::string_hash<std::string> > DMemStringMap;
	typedef eastl::hash_map<std::wstring, uint32, eastl::string_hash<std::wstring> > DMemWStringMap;

	RtSerialBuffer* mInBuffer;
	RtSerialBuffer* mOutBuffer;
	std::vector<bool> mScopeStack;
	std::vector<uint32> mTrackedStrings;
	std::vector<uint32> mTrackedWStrings;
	DMemStringMap* mMemStringMap;
	DMemWStringMap* mMemWStringMap;

	void WriteTag(uint8 inTag) { mOutBuffer->WriteInt8Fixed(inTag); }

	void WriteOffsetAt(uint32 inPosition)
	{
		uint32 offset = mOutBuffer->Tell();
		mOutBuffer->SeekStart(inPosition);
		mOutBuffer->WriteInt32Fixed(offset);
		mOutBuffer->SeekStart(offset);
	}

	void ConvertMembers(uint32 inTableOffset)
	{
		if (mScopeStack.back())
		{
			uint8 tag;
			while ((tag = mInBuffer->ReadInt8Fixed()) != RtSerialRtonTag::MarkerArrayEnd)
			{
				WriteOffsetAt(inTableOffset);
				inTableOffset += 4;
				ConvertValue(tag, false, NULL);
			}
			WriteTag(RtSerialRtonTag::MarkerArrayEnd);
			WriteOffsetAt(inTableOffset);
		}
		else
		{
			uint8 tag;
			while ((tag = mInBuffer->ReadInt8Fixed()) != RtSerialRtonTag::MarkerObjectEnd)
			{
				uint32 nextOffset;
				ConvertValue(tag, true, &nextOffset);
				ConvertValue((uint8)mInBuffer->ReadInt8Fixed(), false, NULL);
				WriteOffsetAt(nextOffset);
			}
			WriteTag(RtSerialRtonTag::MarkerObjectEnd);
		}
	}

	void ConvertValue(uint32 inTag, bool inIsKey, uint32* outNextOffset)
	{
		switch (inTag)
		{
		case RtSerialRtonTag::BoolFalse:
			WriteTag(RtSerialRtonTag::MemBool);
			mOutBuffer->WriteInt8Fixed(0);
			break;
		case RtSerialRtonTag::BoolTrue:
			WriteTag(RtSerialRtonTag::MemBool);
			mOutBuffer->WriteInt8Fixed(1);
			break;
		case RtSerialRtonTag::Int8Fixed:
			WriteTag(RtSerialRtonTag::Int8Fixed);
			mOutBuffer->WriteInt8Fixed(mInBuffer->ReadInt8Fixed());
			break;
		case RtSerialRtonTag::Int8Zero:
			WriteTag(RtSerialRtonTag::Int8Fixed);
			mOutBuffer->WriteInt8Fixed(0);
			break;
		case RtSerialRtonTag::UInt8Fixed:
			WriteTag(RtSerialRtonTag::UInt8Fixed);
			mOutBuffer->WriteUInt8Fixed(mInBuffer->ReadUInt8Fixed());
			break;
		case RtSerialRtonTag::UInt8Zero:
			WriteTag(RtSerialRtonTag::UInt8Fixed);
			mOutBuffer->WriteUInt8Fixed(0);
			break;
		case RtSerialRtonTag::Int16Fixed:
			WriteTag(RtSerialRtonTag::Int16Fixed);
			mOutBuffer->WriteInt16Fixed(mInBuffer->ReadInt16Fixed());
			break;
		case RtSerialRtonTag::Int16Zero:
			WriteTag(RtSerialRtonTag::Int16Fixed);
			mOutBuffer->WriteInt16Fixed(0);
			break;
		case RtSerialRtonTag::UInt16Fixed:
			WriteTag(RtSerialRtonTag::UInt16Fixed);
			mOutBuffer->WriteUInt16Fixed(mInBuffer->ReadUInt16Fixed());
			break;
		case RtSerialRtonTag::UInt16Zero:
			WriteTag(RtSerialRtonTag::UInt16Fixed);
			mOutBuffer->WriteUInt16Fixed(0);
			break;
		case RtSerialRtonTag::Int32Fixed:
			WriteTag(RtSerialRtonTag::Int32Fixed);
			mOutBuffer->WriteInt32Fixed(mInBuffer->ReadInt32Fixed());
			break;
		case RtSerialRtonTag::Int32Zero:
			WriteTag(RtSerialRtonTag::Int32Fixed);
			mOutBuffer->WriteInt32Fixed(0);
			break;
		case RtSerialRtonTag::Float:
			WriteTag(RtSerialRtonTag::Float);
			mOutBuffer->WriteFloat(mInBuffer->ReadFloat());
			break;
		case RtSerialRtonTag::FloatZero:
			WriteTag(RtSerialRtonTag::Float);
			mOutBuffer->WriteFloat(0.0f);
			break;
		case RtSerialRtonTag::Int32VarU:
			WriteTag(RtSerialRtonTag::Int32Fixed);
			mOutBuffer->WriteInt32Fixed(mInBuffer->ReadInt32VarU());
			break;
		case RtSerialRtonTag::Int32VarS:
			WriteTag(RtSerialRtonTag::Int32Fixed);
			mOutBuffer->WriteInt32Fixed(mInBuffer->ReadInt32VarS());
			break;
		case RtSerialRtonTag::UInt32Fixed:
			WriteTag(RtSerialRtonTag::UInt32Fixed);
			mOutBuffer->WriteUInt32Fixed(mInBuffer->ReadUInt32Fixed());
			break;
		case RtSerialRtonTag::UInt32Zero:
			WriteTag(RtSerialRtonTag::UInt32Fixed);
			mOutBuffer->WriteUInt32Fixed(0);
			break;
		case RtSerialRtonTag::UInt32VarU:
			WriteTag(RtSerialRtonTag::UInt32Fixed);
			mOutBuffer->WriteUInt32Fixed(mInBuffer->ReadUInt32VarU());
			break;
		case RtSerialRtonTag::Int64Fixed:
			WriteTag(RtSerialRtonTag::Int64Fixed);
			mOutBuffer->WriteInt64Fixed(mInBuffer->ReadInt64Fixed());
			break;
		case RtSerialRtonTag::Int64Zero:
			WriteTag(RtSerialRtonTag::Int64Fixed);
			mOutBuffer->WriteInt64Fixed(0);
			break;
		case RtSerialRtonTag::Double:
			WriteTag(RtSerialRtonTag::Double);
			mOutBuffer->WriteDouble(mInBuffer->ReadDouble());
			break;
		case RtSerialRtonTag::DoubleZero:
			WriteTag(RtSerialRtonTag::Double);
			mOutBuffer->WriteDouble(0.0);
			break;
		case RtSerialRtonTag::Int64VarU:
			WriteTag(RtSerialRtonTag::Int64Fixed);
			mOutBuffer->WriteInt64Fixed(mInBuffer->ReadInt64VarU());
			break;
		case RtSerialRtonTag::Int64VarS:
			WriteTag(RtSerialRtonTag::Int64Fixed);
			mOutBuffer->WriteInt64Fixed(mInBuffer->ReadInt64VarS());
			break;
		case RtSerialRtonTag::UInt64Fixed:
			WriteTag(RtSerialRtonTag::UInt64Fixed);
			mOutBuffer->WriteUInt64Fixed(mInBuffer->ReadUInt64Fixed());
			break;
		case RtSerialRtonTag::UInt64Zero:
			WriteTag(RtSerialRtonTag::UInt64Fixed);
			mOutBuffer->WriteUInt64Fixed(0);
			break;
		case RtSerialRtonTag::UInt64VarU:
			WriteTag(RtSerialRtonTag::UInt64Fixed);
			mOutBuffer->WriteUInt64Fixed(mInBuffer->ReadUInt64VarU());
			break;
		case RtSerialRtonTag::AtomicThis:
		case RtSerialRtonTag::AnsiString:
		{
			std::string str;
			if (inTag == RtSerialRtonTag::AtomicThis)
				str = "*";
			else
				mInBuffer->ReadString(str);
			DMemStringMap::iterator it = mMemStringMap->find(str);
			if (it != mMemStringMap->end())
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyStringExisting : RtSerialRtonTag::MemStringExisting);
				mOutBuffer->WriteInt32Fixed(it->second);
			}
			else
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyStringNew : RtSerialRtonTag::MemStringNew);
				mOutBuffer->WriteInt32Fixed(str.size() + 1);
				(*mMemStringMap)[str] = mOutBuffer->Tell();
				mOutBuffer->Write(str.c_str(), str.size() + 1);
			}
			if (inIsKey)
			{
				*outNextOffset = mOutBuffer->Tell();
				mOutBuffer->WriteInt32Fixed(0);
			}
			break;
		}
		case RtSerialRtonTag::UTF8String:
		{
			std::wstring str;
			mInBuffer->ReadUTF8String(str);
			DMemWStringMap::iterator it = mMemWStringMap->find(str);
			if (it != mMemWStringMap->end())
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyWStringExisting : RtSerialRtonTag::MemWStringExisting);
				mOutBuffer->WriteInt32Fixed(it->second);
			}
			else
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyWStringNew : RtSerialRtonTag::MemWStringNew);
				mOutBuffer->WriteInt32Fixed((str.size() + 1) * sizeof(wchar_t));
				(*mMemWStringMap)[str] = mOutBuffer->Tell();
				mOutBuffer->Write(str.c_str(), (str.size() + 1) * sizeof(wchar_t));
			}
			if (inIsKey)
			{
				*outNextOffset = mOutBuffer->Tell();
				mOutBuffer->WriteInt32Fixed(0);
			}
			break;
		}
		case RtSerialRtonTag::RtId:
		{
			Sexy::RtId::OfflineId id;
			id.Serialize(mInBuffer);
			WriteTag(RtSerialRtonTag::MemRtId);
			id.Serialize(mOutBuffer);
			break;
		}
		case RtSerialRtonTag::RtIdNull:
		{
			Sexy::RtId::OfflineId id;
			WriteTag(RtSerialRtonTag::MemRtId);
			id.Serialize(mOutBuffer);
			break;
		}
		case RtSerialRtonTag::Object:
			WriteTag(RtSerialRtonTag::MemObject);
			mScopeStack.push_back(false);
			ConvertMembers(0);
			mScopeStack.pop_back();
			break;
		case RtSerialRtonTag::Array:
		{
			int8 type = mInBuffer->ReadInt8Fixed();
			int32 count = mInBuffer->ReadInt32VarU();
			WriteTag(RtSerialRtonTag::MemArray);
			mOutBuffer->WriteInt8Fixed(type);
			mOutBuffer->WriteInt32Fixed(count);
			uint32 tableOffset = mOutBuffer->Tell();
			for (uint32 i = 0; i < (uint32)count + 1; i++)
				mOutBuffer->WriteInt32Fixed(0);
			mScopeStack.push_back(true);
			ConvertMembers(tableOffset);
			mScopeStack.pop_back();
			break;
		}
		case RtSerialRtonTag::BinaryBlob:
		{
			WriteTag(RtSerialRtonTag::MemBinaryBlob);
			mInBuffer->ReadInt8Fixed();
			std::string str;
			mInBuffer->ReadString(str);
			DMemStringMap::iterator it = mMemStringMap->find(str);
			if (it != mMemStringMap->end())
			{
				WriteTag(RtSerialRtonTag::MemStringExisting);
				mOutBuffer->WriteInt32Fixed(it->second);
			}
			else
			{
				WriteTag(RtSerialRtonTag::MemStringNew);
				mOutBuffer->WriteInt32Fixed(str.size() + 1);
				(*mMemStringMap)[str] = mOutBuffer->Tell();
				mOutBuffer->Write(str.c_str(), str.size() + 1);
			}
			int32 size = mInBuffer->ReadInt32VarU();
			mOutBuffer->WriteInt32Fixed(size);
			if (size)
			{
				mOutBuffer->Write(mInBuffer->GetDataPtr() + mInBuffer->Tell(), size);
				mInBuffer->SeekCurrent(size);
			}
			break;
		}
		case RtSerialRtonTag::TrackedAnsiStringNew:
		{
			std::string str;
			mInBuffer->ReadString(str);
			uint32 offset;
			DMemStringMap::iterator it = mMemStringMap->find(str);
			if (it != mMemStringMap->end())
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyStringExisting : RtSerialRtonTag::MemStringExisting);
				mOutBuffer->WriteInt32Fixed(it->second);
				offset = it->second;
			}
			else
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyStringNew : RtSerialRtonTag::MemStringNew);
				mOutBuffer->WriteInt32Fixed(str.size() + 1);
				offset = mOutBuffer->Tell();
				(*mMemStringMap)[str] = offset;
				char empty = 0;
				mOutBuffer->Write(str.empty() ? &empty : str.c_str(), str.size() + 1);
			}
			if (inIsKey)
			{
				*outNextOffset = mOutBuffer->Tell();
				mOutBuffer->WriteInt32Fixed(0);
			}
			mTrackedStrings.push_back(offset);
			break;
		}
		case RtSerialRtonTag::TrackedAnsiStringExisting:
			if (inIsKey)
			{
				WriteTag(RtSerialRtonTag::MemKeyStringExisting);
				mOutBuffer->WriteInt32Fixed(mTrackedStrings[mInBuffer->ReadInt32VarU()]);
				*outNextOffset = mOutBuffer->Tell();
				mOutBuffer->WriteInt32Fixed(0);
			}
			else
			{
				WriteTag(RtSerialRtonTag::MemStringExisting);
				mOutBuffer->WriteInt32Fixed(mTrackedStrings[mInBuffer->ReadInt32VarU()]);
			}
			break;
		case RtSerialRtonTag::TrackedUTF8StringNew:
		{
			std::wstring str;
			mInBuffer->ReadUTF8String(str);
			uint32 offset;
			DMemWStringMap::iterator it = mMemWStringMap->find(str);
			if (it != mMemWStringMap->end())
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyWStringExisting : RtSerialRtonTag::MemWStringExisting);
				mOutBuffer->WriteInt32Fixed(it->second);
				offset = it->second;
			}
			else
			{
				WriteTag(inIsKey ? RtSerialRtonTag::MemKeyWStringNew : RtSerialRtonTag::MemWStringNew);
				mOutBuffer->WriteInt32Fixed((str.size() + 1) * sizeof(wchar_t));
				offset = mOutBuffer->Tell();
				(*mMemWStringMap)[str] = offset;
				wchar_t empty[2] = { 0, 0 };
				mOutBuffer->Write(str.empty() ? empty : str.c_str(), (str.size() + 1) * sizeof(wchar_t));
			}
			if (inIsKey)
			{
				*outNextOffset = mOutBuffer->Tell();
				mOutBuffer->WriteInt32Fixed(0);
			}
			mTrackedWStrings.push_back(offset);
			break;
		}
		case RtSerialRtonTag::TrackedUTF8StringExisting:
			if (inIsKey)
			{
				WriteTag(RtSerialRtonTag::MemKeyWStringExisting);
				mOutBuffer->WriteInt32Fixed(mTrackedWStrings[mInBuffer->ReadInt32VarU()]);
				*outNextOffset = mOutBuffer->Tell();
				mOutBuffer->WriteInt32Fixed(0);
			}
			else
			{
				WriteTag(RtSerialRtonTag::MemWStringExisting);
				mOutBuffer->WriteInt32Fixed(mTrackedWStrings[mInBuffer->ReadInt32VarU()]);
			}
			break;
		}
	}
};
}

/////////////// Decode ///////////////

bool RtSerialRtonDecodeBuffer::Build(const uchar* inPtr, uint32 inSizeBytes)
{
	if (!inPtr || !inSizeBytes)
		return false;
	RtSerialBuffer buffer((uchar*)inPtr, inSizeBytes);
	buffer.SetIsReading(true);
	if (buffer.ReadInt32Fixed() != RTSERIAL_RTON_MAGIC_BEGIN)
		return false;
	if (buffer.ReadInt16Fixed() != 1)
		return false;
	if (buffer.ReadInt16Fixed() != 0)
		return false;

	mBuffer.SetIsWriting(true);
	mBuffer.WriteInt32Fixed(RTSERIAL_RTON_MAGIC_BEGIN);
	mBuffer.WriteInt16Fixed(1);
	mBuffer.WriteInt16Fixed(1);
	mBuffer.WriteInt8Fixed(RtSerialRtonTag::MemObject);

	RtonToMemConverter converter;
	converter.mInBuffer = &buffer;
	converter.mOutBuffer = &mBuffer;
	converter.mMemStringMap = &mMemStringMap;
	converter.mMemWStringMap = &mMemWStringMap;
	converter.mScopeStack.push_back(false);
	converter.ConvertMembers(0);
	converter.mScopeStack.pop_back();
	if (buffer.ReadInt32Fixed() != RTSERIAL_RTON_MAGIC_END)
		return false;
	mBuffer.WriteInt32Fixed(RTSERIAL_RTON_MAGIC_END);
	return true;
}

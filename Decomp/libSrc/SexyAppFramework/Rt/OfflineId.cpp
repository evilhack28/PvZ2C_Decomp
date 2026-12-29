//
//  OfflineId.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/RtId.h"
#include "SexyAppFramework/RtSerial.h"

using namespace Sexy;

/////////////// Serialization ///////////////

void RtId::OfflineId::Serialize(RtSerialBuffer* inBuffer)
{
	if (inBuffer->IsReading())
	{
		int8 type = inBuffer->ReadInt8Fixed();
		switch (type)
		{
		case 0:
			*this = OfflineId();
			break;
		case 1:
		case 2:
		{
			RtName package;
			if (type == 2)
			{
				std::wstring packageName;
				inBuffer->ReadUTF8String(packageName);
				package = RtName(packageName);
			}
			uint32 slot = inBuffer->ReadInt32VarU();
			uint32 revision = inBuffer->ReadInt32VarU();
			uint32 dbTime = inBuffer->ReadInt32Fixed();
			Uid uid(slot, revision, dbTime);
			*this = OfflineId();
			mUid = uid;
			mPackage = package;
			break;
		}
		case 3:
		{
			std::wstring packageName;
			std::wstring aliasName;
			inBuffer->ReadUTF8String(packageName);
			inBuffer->ReadUTF8String(aliasName);
			if (packageName == L".")
				packageName.clear();
			RtName package(packageName);
			RtName alias(aliasName);
			*this = OfflineId();
			mAlias = alias;
			mPackage = package;
			break;
		}
		}
		return;
	}

	if (!mUid && !mAlias && !mPackage)
	{
		inBuffer->WriteInt8Fixed(0);
	}
	else if (!mAlias)
	{
		if (!mPackage)
			inBuffer->WriteInt8Fixed(1);
		else
		{
			inBuffer->WriteInt8Fixed(2);
			inBuffer->WriteUTF8String(mPackage.GetString());
		}
		Uid uid = mUid;
		inBuffer->WriteInt32VarU(uid.mSlot);
		inBuffer->WriteInt32VarU(uid.mRevision);
		inBuffer->WriteInt32Fixed(uid.mDbTime);
	}
	else
	{
		std::wstring packageName;
		if (mPackage)
			packageName = mPackage.GetString();
		else
			packageName = L".";
		inBuffer->WriteInt8Fixed(3);
		inBuffer->WriteUTF8String(packageName);
		inBuffer->WriteUTF8String(mAlias.GetString());
	}
}

/////////////// Strings ///////////////

void RtId::OfflineId::ToString(std::string& outStr)
{
	if (!mUid && !mAlias && !mPackage)
	{
		outStr = "RTID(0)";
		return;
	}

	std::wstring packageName;
	if (mPackage)
		packageName = mPackage.GetString();
	else
		packageName = L".";

	if (!mAlias)
		outStr = StrFormat("RTID(%d.%d.%08x@%s)", mUid.mRevision, mUid.mSlot, mUid.mDbTime, WStringToString(packageName).c_str());
	else
		outStr = StrFormat("RTID(%s@%s)", mAlias.GetString(), WStringToString(packageName).c_str());
}

RtId::OfflineId RtId::OfflineId::StaticParse(const std::string& inStr)
{
	if (inStr.size() <= 5)
		return OfflineId();
	if (inStr.substr(0, 5) != "RTID(")
		return OfflineId();
	std::string body = inStr.substr(5);
	if (body[body.size() - 1] != ')')
		return OfflineId();
	body = body.substr(0, body.size() - 1);
	if (body == "0")
		return OfflineId();
	size_t at = body.find('@');
	if (at == std::string::npos)
		return OfflineId();
	std::string uidStr = body.substr(0, at);
	std::string packageStr = body.substr(at + 1);
	if (uidStr.empty() || packageStr.empty())
		return OfflineId();
	RtName packageName;
	if (packageStr != ".")
		packageName = RtName(StringToWString(packageStr));
	if ((uint32)(uidStr[0] - '0') < 10)
	{
		size_t pos = uidStr.find('.');
		if (pos == std::string::npos)
			return OfflineId();
		std::string first = uidStr.substr(0, pos);
		uidStr = uidStr.substr(pos + 1);
		pos = uidStr.find('.');
		if (pos == std::string::npos)
			return OfflineId();
		std::string second = uidStr.substr(0, pos);
		uidStr = uidStr.substr(pos + 1);
		int slot = atoi(second.c_str());
		int revision = atoi(first.c_str());
		int32 dbTime = 0;
		uidStr = std::string("0x") + uidStr;
		StringToInt(uidStr, &dbTime);
		Uid uid(slot, revision, dbTime);
		OfflineId id;
		id.mUid = uid;
		id.mPackage = packageName;
		return id;
	}
	RtName aliasName(StringToWString(uidStr));
	OfflineId id;
	id.mAlias = aliasName;
	id.mPackage = packageName;
	return id;
}

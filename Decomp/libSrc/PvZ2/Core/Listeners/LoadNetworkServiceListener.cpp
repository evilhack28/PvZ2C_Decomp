//
//  LoadNetworkServiceListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "OnlineDataPersistor.h"
#include "OfflineDataPersistor.h"
#include "Throttles.h"
#include "PVZDB.h"
#include "GameEventMgr.h"
#include "SexyAppFramework/StructuredData.h"
#include "SexyAppFramework/JsonWriter.h"
#include "SexyAppFramework/RtSerial.h"
#include <sstream>

namespace ListenerHelpers
{
	void setThrottlesFromResponse(const Sexy::StructuredData* response, Throttles& throttles);
}

/////////////// Lifecycle ///////////////

LoadNetworkServiceListener::LoadNetworkServiceListener(IDataPersistor& offlinePersistor)
	: m_offlinePersistor(offlinePersistor)
	, m_throttles(Throttles::GetInstance())
{
}

LoadNetworkServiceListener::LoadNetworkServiceListener(IDataPersistor& offlinePersistor, Throttles& throttler)
	: m_offlinePersistor(offlinePersistor)
	, m_throttles(throttler)
{
}

/////////////// Service ///////////////

void LoadNetworkServiceListener::ServiceRequestCompleted(const Sexy::StructuredData* response, const void* context)
{
	if (isMyRequest(context))
	{
		if (response->IntegerForPath("$.statusCode", -1) == -1)
		{
			ListenerHelpers::setThrottlesFromResponse(response, m_throttles);
			Sexy::JsonWriter writer(Sexy::JsonWriter::COMPACT);
			std::stringstream stream(std::ios_base::out | std::ios_base::in);
			writer.Write(stream, response->Root(), true);
			Sexy::RtSerialBuffer buffer(NULL, 0);
			Sexy::RtSerialRtonWriter rtonWriter(&buffer);
			std::string error;
			Sexy::RtSerial::JsonToRton(stream.str().c_str(), rtonWriter, error);
			loadFromBuffer(buffer);
			logSuccessMessage("load", response);
			notifyDataLoaded();
		}
		else
		{
			ServiceRequestFailed(response, context);
		}
	}
}

void LoadNetworkServiceListener::ServiceRequestCompleted(ImageLib::Image*& image, const void* context)
{
	ServiceRequestFailed(NULL, context);
}

void LoadNetworkServiceListener::ServiceRequestCompleted(const Sexy::Buffer* buffer, const void* context)
{
	ServiceRequestFailed(NULL, context);
}

void LoadNetworkServiceListener::ServiceRequestFailed(const Sexy::StructuredData* response, const void* context)
{
	if (isMyRequest(context))
	{
		logFailMessage("load", response);
		m_offlinePersistor.Load();
	}
}

void LoadNetworkServiceListener::loadFromBuffer(Sexy::RtSerialBuffer& i_buffer)
{
	Sexy::RtSerialRtonReader reader(&i_buffer);
	PVZDB::GetInstance().LoadPackageForTableFromBuffer(PVZDB::TABLE_PLAYER_PROFILES, reader, false);
	OfflineDataPersistor("pp.dat", PVZDB::TABLE_PLAYER_PROFILES).Save();
	OfflineDataPersistor("snapshot1.dat", PVZDB::TABLE_PLAYER_PROFILES).Save();
	OfflineDataPersistor("snapshot2.dat", PVZDB::TABLE_PLAYER_PROFILES).Save();
}

void LoadNetworkServiceListener::notifyDataLoaded()
{
	gMessageRouter->Post(Message::PersistorLoadComplete);
}

//
//  SaveNetworkServiceListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "OnlineDataPersistor.h"
#include "PlayerInfoDeltaHandler.h"
#include "Throttles.h"
#include "SexyAppFramework/StructuredData.h"

namespace ListenerHelpers
{
	void setThrottlesFromResponse(const Sexy::StructuredData* response, Throttles& throttles);
}

/////////////// Lifecycle ///////////////

SaveNetworkServiceListener::SaveNetworkServiceListener(PlayerInfoDeltaHandler& theHandler)
	: m_playerInfoDeltaHandler(theHandler)
	, m_throttles(Throttles::GetInstance())
{
}

SaveNetworkServiceListener::SaveNetworkServiceListener(PlayerInfoDeltaHandler& theHandler, Throttles& throttles)
	: m_playerInfoDeltaHandler(theHandler)
	, m_throttles(throttles)
{
}

/////////////// Service ///////////////

void SaveNetworkServiceListener::ServiceRequestCompleted(const Sexy::StructuredData* response, const void* context)
{
	if (isMyRequest(context))
	{
		if (response->IntegerForPath("$.statusCode", -1) == -1)
		{
			ListenerHelpers::setThrottlesFromResponse(response, m_throttles);
			logSuccessMessage("save", response);
			m_playerInfoDeltaHandler.UpdateFileIndex();
		}
		else
		{
			ServiceRequestFailed(response, context);
		}
	}
}

void SaveNetworkServiceListener::ServiceRequestCompleted(ImageLib::Image*& image, const void* context)
{
	ServiceRequestFailed(NULL, context);
}

void SaveNetworkServiceListener::ServiceRequestCompleted(const Sexy::Buffer* buffer, const void* context)
{
	ServiceRequestFailed(NULL, context);
}

void SaveNetworkServiceListener::ServiceRequestFailed(const Sexy::StructuredData* response, const void* context)
{
	if (isMyRequest(context))
	{
		logFailMessage("save", response);
	}
}

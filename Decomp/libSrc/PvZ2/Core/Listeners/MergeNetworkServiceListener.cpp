//
//  MergeNetworkServiceListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "MergePlayerInfosOnServer.h"
#include "GameEventMgr.h"
#include "SexyAppFramework/StructuredData.h"

static const std::string kMergeRequestType = "merge";

/////////////// Lifecycle ///////////////

MergeNetworkServiceListener::MergeNetworkServiceListener(MessageRouter& i_messageRouter)
	: m_messageRouter(i_messageRouter)
{
}

/////////////// Service ///////////////

void MergeNetworkServiceListener::ServiceRequestCompleted(const Sexy::StructuredData* response, const void* context)
{
	if (isMyRequest(context))
	{
		if (strcmp(response->StringForPath("$.status", "fail"), "fail") == 0)
		{
			logFailMessage(kMergeRequestType, response);
		}
		else
		{
			m_messageRouter.Post(&Message::UpdateAccountId, response);
			logSuccessMessage(kMergeRequestType, response);
		}
	}
}

void MergeNetworkServiceListener::ServiceRequestCompleted(ImageLib::Image*& image, const void* context)
{
	ServiceRequestFailed(NULL, context);
}

void MergeNetworkServiceListener::ServiceRequestCompleted(const Sexy::Buffer* buffer, const void* context)
{
	ServiceRequestFailed(NULL, context);
}

void MergeNetworkServiceListener::ServiceRequestFailed(const Sexy::StructuredData* response, const void* context)
{
	if (isMyRequest(context))
	{
		logFailMessage(kMergeRequestType, response);
	}
}

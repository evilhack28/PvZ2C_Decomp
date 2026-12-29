//
//  ActionPurchaseBroker.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "WorldMapActions.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

ActionPurchaseBroker* ActionPurchaseBroker::CreateIfNeed(bool& hasTutorial)
{
	return nullptr;
}

void ActionPurchaseBroker::Start()
{
}

void ActionPurchaseBroker::OnActionPurchaseBrokerClosed()
{
	m_isFinished = true;
	gMessageRouter->Unsubscribe(this);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ActionPurchaseBroker);

//
//  GeneralTaskCollectAvatarPiecesListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "Message.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

RT_CLASS_IMPLEMENT(GeneralTaskCollectAvatarPiecesListener);

/////////////// Listener ///////////////

GeneralTaskCollectAvatarPiecesListener::GeneralTaskCollectAvatarPiecesListener()
{
}

GeneralTaskCollectAvatarPiecesListener::~GeneralTaskCollectAvatarPiecesListener()
{
	RemoveListener();
}

void GeneralTaskCollectAvatarPiecesListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ObtainAvatarPieces, Sexy::MakeDelegate(*this, &GeneralTaskCollectAvatarPiecesListener::onObtainAvatarPieces));
	gMessageRouter->Subscribe(&Message::ObtainAccessoryPieces, Sexy::MakeDelegate(*this, &GeneralTaskCollectAvatarPiecesListener::OnObtainAccessoryPiece));
	NeedRemoveListener = true;
}

void GeneralTaskCollectAvatarPiecesListener::onObtainAvatarPieces(int i_number)
{
	CounterAdd(i_number);
}

void GeneralTaskCollectAvatarPiecesListener::OnObtainAccessoryPiece(int i_pieceId, int i_number)
{
	CounterAdd(i_number);
}

/////////////// Reflection ///////////////

void GeneralTaskCollectAvatarPiecesListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GeneralTaskCollectAvatarPiecesListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(GeneralTaskCollectAvatarPiecesListener);

}

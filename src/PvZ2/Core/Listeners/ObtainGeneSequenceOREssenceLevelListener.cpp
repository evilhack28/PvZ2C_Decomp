//
//  ObtainGeneSequenceOREssenceLevelListener.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "Message.h"
#include "GeneralTask.h"
#include "GameEventMgr.h"
#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

void ObtainGeneSequenceOREssenceLevelListener::RegisterListener(GeneralTask* i_task)
{
	GeneralTaskListener::RegisterListener(i_task);
	gMessageRouter->Subscribe(&Message::ObtainGeneSequence, Sexy::MakeDelegate(*this, &ObtainGeneSequenceOREssenceLevelListener::onAddGene));
	gMessageRouter->Subscribe(&Message::ObtainGeneEssence, Sexy::MakeDelegate(*this, &ObtainGeneSequenceOREssenceLevelListener::onAddGene));
	NeedRemoveListener = true;
}

void ObtainGeneSequenceOREssenceLevelListener::onAddGene(int i_num)
{
	CounterAdd(i_num);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ObtainGeneSequenceOREssenceLevelListener);

void ObtainGeneSequenceOREssenceLevelListener::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ObtainGeneSequenceOREssenceLevelListener);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GeneralTaskListener);

	REFLECTION_CLASSBUILDER_END(ObtainGeneSequenceOREssenceLevelListener);
}

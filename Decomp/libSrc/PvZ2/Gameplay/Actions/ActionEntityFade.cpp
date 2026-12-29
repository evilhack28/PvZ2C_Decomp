//
//  ActionEntityFade.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "ActionSubSystem.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ActionEntityFade);

void ActionEntityFade::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ActionEntityFade);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ActionBase);

		REFLECTION_CLASSBUILDER_FIELD(bool, m_bFadeOut);
	REFLECTION_CLASSBUILDER_END(ActionEntityFade);
}

bool ActionEntityFade::isDone() const
{
	return _elapsed >= _duration;
}

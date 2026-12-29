//
//  AnimateArtifactMower.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "BoardArtifactButton.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(AnimateArtifactMower);

void AnimateArtifactMower::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(AnimateArtifactMower);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(AnimationController);

		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, _position);
		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Effect_PopAnim>, _effect);
	REFLECTION_CLASSBUILDER_END(AnimateArtifactMower);
}

void AnimateArtifactMower::Update(pvztime_t i_arg)
{
}

void AnimateArtifactMower::InnerDraw(Graphics* i_arg)
{
}

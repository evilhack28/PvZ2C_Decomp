//
//  ElectricBall.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Plant_ElectricPeashooter.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ElectricBall);

void ElectricBall::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ElectricBall);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Projectile);

	REFLECTION_CLASSBUILDER_END(ElectricBall);
}

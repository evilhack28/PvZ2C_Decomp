//
//  ElectricArcStream.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Plant_AlarmSagittifolia.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ElectricArcStream);

void ElectricArcStream::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ElectricArcStream);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(LightningBolt);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<Plant>, m_ownPlant);
	REFLECTION_CLASSBUILDER_END(ElectricArcStream);
}

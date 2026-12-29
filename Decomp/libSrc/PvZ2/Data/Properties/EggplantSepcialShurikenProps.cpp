//
//  EggplantSepcialShurikenProps.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "Plant_EggplantNinja.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(EggplantSepcialShurikenProps);

void EggplantSepcialShurikenProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(EggplantSepcialShurikenProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ProjectilePropertySheet);

		REFLECTION_CLASSBUILDER_FIELD(float, ExDamage);
	REFLECTION_CLASSBUILDER_END(EggplantSepcialShurikenProps);
}

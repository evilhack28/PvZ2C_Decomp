//
//  UINewPVPZombieUpgradeSkillBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "NewPVPSeedBankModule.h"
#include "ReflectionBuilder.h"

UINewPVPZombieUpgradeSkillBank::UINewPVPZombieUpgradeSkillBank()
{
}

RT_CLASS_IMPLEMENT(UINewPVPZombieUpgradeSkillBank);

void UINewPVPZombieUpgradeSkillBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(UINewPVPZombieUpgradeSkillBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(UINewPVPZombieUpgradeSkillBank);
}

void UINewPVPZombieUpgradeSkillBank::initLoadingResourcesGroupList()
{
}

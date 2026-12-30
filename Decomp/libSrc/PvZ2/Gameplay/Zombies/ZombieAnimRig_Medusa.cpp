//
//  ZombieAnimRig_Medusa.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieRomanMedusa.h"

ZombieAnimRig_Medusa::ZombieAnimRig_Medusa()
{
}

ZombieAnimRig_Medusa::~ZombieAnimRig_Medusa()
{
}

const std::vector<std::string>& ZombieAnimRig_Medusa::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray,
		"zombie_medusa_arm_outer_upper",
		"zombie_medusa_arm_outer_upper_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Medusa::getHeadLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"_zombie_head_idle",
		"zombie_medusa_jaw",
		"zombie_medusa_skull",
		"zombie_medusa_snake_head"
	};
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_Medusa::getArmLayerNames()
{
	static std::vector<std::string> k_layerArray = {
		"zombie_medusa_arm_outer_lower",
		"zombie_medusa_hand_oute_push",
		"zombie_medusa_hand_outer",
		"zombie_medusa_hand_outer_01",
		"zombie_medusa_hand_outer_02"
	};
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_Medusa);

void ZombieAnimRig_Medusa::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_Medusa);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Troglobite);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_Medusa);
}

bool ZombieAnimRig_Medusa::PlayPetrify(AnimStoppedReflectionDelegate i_onAnimStopped)
{
	AnimHandle handle = PlayAndStop("petrification", SELECT_EXACT, i_onAnimStopped);
	if (handle != ANIMHANDLE_NONE)
	{
		m_state = ZOMBIEANIM_USERDEFINED;
		return true;
	}

	return false;
}

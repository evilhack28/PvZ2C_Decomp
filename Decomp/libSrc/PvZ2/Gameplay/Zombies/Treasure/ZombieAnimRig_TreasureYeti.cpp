//
//  ZombieAnimRig_TreasureYeti.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_TreasureYeti.h"

ZombieAnimRig_TreasureYeti::ZombieAnimRig_TreasureYeti()
{
}

ZombieAnimRig_TreasureYeti::~ZombieAnimRig_TreasureYeti()
{
}

const std::vector<std::string>& ZombieAnimRig_TreasureYeti::getHeadLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "yeti_jaw", "yeti_skull", "yeti_head_top");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_TreasureYeti::getArmLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "yeti_arm_outer_lower", "yeti_hand_outer", "yeti_outhand_2");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_TreasureYeti::getArmReplacementPairNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "yeti_arm_outer_norm", "yeti_arm_outer_bone");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_TreasureYeti::getStickLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "yeti_horse_head");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_TreasureYeti);

void ZombieAnimRig_TreasureYeti::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_TreasureYeti);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_TreasureYeti);
}

void ZombieAnimRig_TreasureYeti::PlayWalkBackward()
{
	PlayAndContinue("walk_backwards");
}

const std::string ZombieAnimRig_TreasureYeti::GetHeadParticleName()
{
	return "particle_head_particle";
}

const std::string ZombieAnimRig_TreasureYeti::GetStickParticleName()
{
	return "yeti_horse_head";
}

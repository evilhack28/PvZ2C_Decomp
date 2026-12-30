//
//  ZombieAnimRig_ChildrensdayBasic.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "ZombieAnimRig_Tutorial.h"

ZombieAnimRig_ChildrensdayBasic::ZombieAnimRig_ChildrensdayBasic()
{
}

ZombieAnimRig_ChildrensdayBasic::~ZombieAnimRig_ChildrensdayBasic()
{
}

const std::vector<std::string>& ZombieAnimRig_ChildrensdayBasic::getFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "flag_01", "flag_stick_base", "sparkler");
	return k_layerArray;
}

const std::vector<std::string>& ZombieAnimRig_ChildrensdayBasic::getNoFlagHandLayerNames()
{
	STATIC_VECTOR_INIT(std::string, k_layerArray, "sparkler_glow", "sparkle_circle");
	return k_layerArray;
}

#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(ZombieAnimRig_ChildrensdayBasic);

void ZombieAnimRig_ChildrensdayBasic::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ZombieAnimRig_ChildrensdayBasic);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(ZombieAnimRig_Tutorial);

	REFLECTION_CLASSBUILDER_END(ZombieAnimRig_ChildrensdayBasic);
}

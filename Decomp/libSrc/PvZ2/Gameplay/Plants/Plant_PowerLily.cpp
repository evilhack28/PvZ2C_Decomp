//
//  Plant_PowerLily.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "Plant_PowerLily.h"
#include "LawnApp.h"
#include "Board.h"
#include "PlantAnimRig_PowerLily.h"
#include "ReflectionBuilder.h"
#include "PlantFramework.h"

/////////////// Lifecycle ///////////////

PlantPowerLily::PlantPowerLily()
{
}

PlantPowerLily::~PlantPowerLily()
{
}

/////////////// Logic ///////////////

void PlantPowerLily::ApplyPlantfood()
{
	 PlantFramework::ApplyPlantfood();
}

bool PlantPowerLily::OverrideProjectileCollision(class Projectile* pProjectile)
{
	return true;
}

bool PlantPowerLily::CanApplyPlantfood()
{
	return !m_spawningPlantFood;
}

void PlantPowerLily::onAnimStoppedCallback(const std::string &i_animLabel)
{
	m_plant->KillPlant(true, false, DAMAGE_SUICIDE);
}

void PlantPowerLily::CancelPlantfood()
{
	PlantFramework::CancelPlantfood();
	m_plant->KillPlant(true, false, DAMAGE_SUICIDE);
}

void PlantPowerLily::Initialize()
{
	PlantFramework::Initialize();
	m_plant->m_initialLaunchInterval.SetRange(m_plant->m_launchInterval.Min, m_plant->m_launchInterval.Max);
	m_spawningPlantFood = false;
}

void PlantPowerLily::ProduceSun(const PlantAction& i_fromAction)
{
	SexyVector3 pos = m_plant->GetPosition();
	pos.x += i_fromAction.SpawnOffset.x;
	pos.z -= i_fromAction.SpawnOffset.y;
	gLawnApp->m_board->AddPlantfood(pos);
}

void PlantPowerLily::DoSpecial(int i_extraParam)
{
	const PlantPropertySheet* props = m_plant->GetProps();
	for (size_t i = 0; i < props->Actions.size(); i++)
	{
		const PlantAction& action = m_plant->GetProps()->Actions[i];
		if (action.Type == PLANT_ACTION_SPECIAL)
		{
			SexyVector3 pos = m_plant->GetPosition();
			pos.x += action.SpawnOffset.x;
			pos.z -= action.SpawnOffset.y;
			gLawnApp->m_board->AddPlantfood(pos);
		}
	}
}

void PlantPowerLily::UpdateActions()
{
	if (m_plant->m_state == STATE_IDLE && !m_spawningPlantFood && PVZ_T() > m_plant->m_launchTime)
	{
		if (!gLawnApp->m_board->IsGameplayEnded())
		{
			m_spawningPlantFood = true;
			static_cast<PlantAnimRig_PowerLily*>(m_plant->GetAnimRig())->PlayPlantFoodSpawn(
			    PopAnimRig::AnimStoppedReflectionDelegate(m_plant->GetPtr(), "onAnimStoppedCallback"));
		}
		m_plant->ResetLaunchTimer(false);
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PlantPowerLily);

void PlantPowerLily::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantPowerLily);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantFramework);

	REFLECTION_CLASSBUILDER_FIELD(bool, m_spawningPlantFood);

	REFLECTION_CLASSBUILDER_END(PlantPowerLily);
}

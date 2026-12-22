//
//  Plant_HoyaCordata.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "Plant_HoyaCordata.h"
#include "ReflectionBuilder.h"
#include "LawnApp.h"
#include "Board.h"
#include "PlantGroup.h"
#include "ResourceHelpers.h"
#include "BoardTransforms.h"
#include "ProfileMgr.h"
#include "PlayerInfo.h"
#include "PlantNewAvatarCommon.h"

/////////////// Lifecycle ///////////////

PlantHoyaCordataProps::~PlantHoyaCordataProps()
{
}

PlantHoyaCordata::PlantHoyaCordata()
{
	gMessageRouter->Subscribe(Message::PlantFoodEnd, Sexy::MakeDelegate(*this, &PlantHoyaCordata::StartLoopTupleSpell));
	gMessageRouter->Subscribe(Message::PlantPlantfooded, Sexy::MakeDelegate(*this, &PlantHoyaCordata::CanTupleSpellPlantFood));
}

PlantHoyaCordata::~PlantHoyaCordata()
{
	gMessageRouter->Unsubscribe(Message::PlantFoodEnd, Sexy::MakeDelegate(*this, &PlantHoyaCordata::StartLoopTupleSpell));
	gMessageRouter->Unsubscribe(Message::PlantPlantfooded, Sexy::MakeDelegate(*this, &PlantHoyaCordata::CanTupleSpellPlantFood));
}

/////////////// Logic ///////////////

bool PlantHoyaCordata::CanApplyPlantfood()
{
	return true;
}

void PlantHoyaCordata::onEndCondition(PlantConditions i_condition)
{
	if (i_condition == PCONDITION_Squidified || i_condition == PCONDITION_Sheeped || i_condition == PCONDITION_Icecubed || i_condition == PCONDITION_Stunned || i_condition == PCONDITION_NotFiring)
	{
		Phase2flag = false;
		SetState(HOYACORDATAIDLE);
	}
}

void PlantHoyaCordata::Phase2BufferPlant(Plant* plant)
{
	BufferPlantSpeed(plant, true);
	plant->SetInvincible(true, true, AttackUpDurationEndtime - Phase2Starttime);
}

void PlantHoyaCordata::CancelPhase2BufferPlant(Plant* plant)
{
	if (plant)
	{
		BufferPlantSpeed(plant, false);
		plant->SetInvincible(false, false, 0.0f);
	}
}

void PlantHoyaCordata::BufferPlant(Plant* plant, float Scale)
{
	if (plant)
	{
		BufferPlantAttack(plant, Scale);
		BufferPlantHealth(plant, Scale);
	}
}

void PlantHoyaCordata::BufferPlantAttack(Plant* plant, float Scale)
{
	if (plant)
	{
		const PlantHoyaCordataProps* props = m_plant->GetProps()->Cast<PlantHoyaCordataProps>();
		AttackUpDurationEndtime = PVZ_T() + props->AttackUpDuration;
		for (size_t i = 0; i < props->Actions.size(); i++)
		{
			if (props->Actions[i].Type == PLANT_ACTION_SPECIAL)
			{
				DamageInfo damage = m_plant->calcDamageInfoFromPlantAction(props->Actions[1]);
				plant->SetAttackUpValue(true, AttackUpDurationEndtime, Scale * props->AttackUpPercent);
				plant->SetAttackUpConstValue(true, AttackUpDurationEndtime, damage.Amount * 0.5f * Scale);
			}
		}
	}
}

void PlantHoyaCordata::BufferPlantHealth(Plant* plant, float Scale)
{
	if (plant)
	{
		m_plant->GetProps()->Cast<PlantHoyaCordataProps>();
		plant->TakeCure(Scale * 0.1f * m_plant->GetHealth());
	}
}

void PlantHoyaCordata::Initialize()
{
	PlantFramework::Initialize();
	pvztime_t eot = PVZ_EOT();
	_m_state = 11;
	Phase2Starttime = eot;
	AttackUpDurationEndtime = eot;
	IdleEndtime = eot;
	WaterEndtime = eot;
	const SexyVector3& position = m_plant->GetPosition();
	TargetsPos = BoardTransforms::BoardSpaceToGrid(position.x, position.y);
	AvatarPlantfoodCount = 0;
	TargetsPos.mX += 1;
	WaitPlantfood = false;
	WaitPlantfoodtarget.clear();
	Phase2flag = false;
	PlayerInfo* profile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
	int avatarId = PlantNewAvatarMapper::GetInstance().GetIdForName("hoyacordata_new_avatar_2");
	if (profile->IsPlantNewAvatarUnLocked(avatarId))
	{
		NewAvatarGeneralSkillBoost* boost = NewAvatar::GetAvatarInfoByAvatarId(avatarId)->Cast<NewAvatarGeneralSkillBoost>();
		if (boost)
			AvatarBoostRate = boost->BoostRate;
	}
}

void PlantHoyaCordata::TupleSpellPlantFood(Plant* plant)
{
	bool isHoyaCordata = plant->GetType()->TypeName == "hoyacordata";
	if (!isHoyaCordata && plant->CanApplyPlantfood())
	{
		if (!plant->IsCutsceneEntity())
			gMessageRouter->Broadcast(Message::PlantfoodUsed, plant->GetType()->TypeName);
		plant->m_plantFramework->ApplyPlantfood();
		plant->SetTupleSpellPlantFood(false);
	}
}

void PlantHoyaCordata::onSleeped(bool sleeped)
{
	PlantGroup* group = gLawnApp->m_board->GetPlantGroupAt(TargetsPos);
	if (group)
		group->GetTopPlant().Get();
	if (sleeped)
	{
		if (_m_state == 12)
		{
			if (group)
			{
				for (int i = 0; i < group->Count(); i++)
				{
					CancelBufferPlant(group->Plants()[i].Get());
					group->Plants()[i].Get()->SetTupleSpellPlantFood(false);
				}
			}
			m_plant->GetAttachedEffectManager().Clear();
		}
	}
	else
	{
		Phase2flag = false;
		SetState(11);
	}
}

void PlantHoyaCordata::CanTupleSpellPlantFood(Plant* plant)
{
	if (!plant)
		return;
	bool isHoyaCordata = plant->GetType()->TypeName == "hoyacordata";
	if (isHoyaCordata)
		return;
	const PlantHoyaCordataProps* props = m_plant->GetProps()->Cast<PlantHoyaCordataProps>();
	if (_m_state == 14)
		return;
	const SexyVector3& position = plant->GetPosition();
	Sexy::Point grid = BoardTransforms::BoardSpaceToGrid(position.x, position.y);
	if (grid == TargetsPos && !plant->GetTupleSpellPlantFood() && plant->GetDamageConstValue() != 0.0f)
	{
		float levelRate;
		int level = GetCurrentLevel();
		if (level > 2)
			levelRate = props->TupleSpellLevelUpRate * 2;
		else if (level == 2)
			levelRate = props->TupleSpellLevelUpRate;
		else
			levelRate = 0.0f;
		float chance = levelRate + props->TupleSpellRate;
		if (Rand(1.0f) < chance)
			plant->SetTupleSpellPlantFood(true);
	}
}

void PlantHoyaCordata::onApplyCondition(PlantConditions i_condition)
{
	if (i_condition == PCONDITION_Squidified || i_condition == PCONDITION_Sheeped || i_condition == PCONDITION_Icecubed || i_condition == PCONDITION_Stunned || i_condition == PCONDITION_NotFiring)
	{
		PlantGroup* group = gLawnApp->m_board->GetPlantGroupAt(TargetsPos);
		if (group)
			group->GetTopPlant().Get();
		if (_m_state == 12)
		{
			if (group)
			{
				for (int i = 0; i < group->Count(); i++)
				{
					CancelBufferPlant(group->Plants()[i].Get());
					group->Plants()[i].Get()->SetTupleSpellPlantFood(false);
				}
			}
			m_plant->GetAttachedEffectManager().Clear();
		}
	}
}

void PlantHoyaCordata::onDestroy()
{
	if (_m_state == 12)
	{
		m_plant->GetAttachedEffectManager().Clear();
		PlantGroup* group = gLawnApp->m_board->GetPlantGroupAt(TargetsPos);
		if (group)
		{
			for (int i = 0; i < group->Count(); i++)
			{
				const std::vector<PlantPtr>& plants = group->Plants();
				CancelBufferPlant(plants[i].Get());
				CancelPhase2BufferPlant(plants[i].Get());
			}
		}
	}
	PlantFramework::onDestroy();
}

void PlantHoyaCordata::CancelBufferPlant(Plant* plant)
{
	if (plant)
	{
		plant->SetAttackUpValue(false, AttackUpDurationEndtime, 0.0f);
		plant->SetAttackUpConstValue(false, AttackUpDurationEndtime, 0.0f);
	}
}

void PlantHoyaCordata::ApplyPlantfood()
{
	PlantFramework::ApplyPlantfood();
	SetState(HOYACORDATABUFFERPLANTPLANTFOODLOOP);
	m_plant->PlayPositionalSound("Play_TwoYear_BGM", 10.0f);
}

void PlantHoyaCordata::CancelPlantfood()
{
	PlantFramework::CancelPlantfood();
	SetState(HOYACORDATABUFFERPLANTPLANTFOODEND);
	m_plant->PlayPositionalSound("Stop_TwoYear_BGM", 0.0f);
}

//

void PlantHoyaCordata::AllPlayAttackEffect(std::string m_effectname, int i, BoardEntity* plant)
{
	if (!plant)
		return;
	std::string pam = getImpactPam();
	if (!plant->IsA<Plant>())
		return;
	Plant* target = plant->Cast<Plant>();
	AttachedEffect* effect = (AttachedEffect*)&m_plant->GetAttachedEffectManager().FindOrCreate("attack" + std::to_string(i));
	effect->InitializeWithAnimation(GetPAMByName(pam));
	effect->PlayAnimLooped(m_effectname.c_str());
	effect->Attach(target, Sexy::SexyVector3(0.0f, 0.0f, 0.0f), 1);
}

void PlantHoyaCordata::PlayPlantfoodeffect()
{
	std::string pamName = getImpactPam();
	if (!pamName.empty())
	{
		Sexy::RtWeakPtr<Sexy::PopAnim> pam = GetPAMByName(pamName);
		if (pam.IsValid())
		{
			int renderOrder = Board::MakeRenderOrder(RENDER_LAYER_PARTICLE, m_plant->m_row, 0);
			SexyVector3 offset(0.0f, -115.0f, 0.0f);
			SexyVector3 origin = m_plant->GetPosition();
			origin += offset;
			Effect_PopAnim* effect = gLawnApp->m_board->AddEffect<Effect_PopAnim>();
			effect->CreatePopAnimRig(pam, NULL);
			effect->SetCentered(true);
			effect->SetBoardSpaceOrigin(origin, renderOrder);
			effect->PlaySingleAnimation("dz02");
		}
	}
}

///////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PlantHoyaCordata);

void PlantHoyaCordata::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantHoyaCordata);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantFramework);

	REFLECTION_CLASSBUILDER_END(PlantHoyaCordata);
}

RT_CLASS_IMPLEMENT(PlantHoyaCordataProps);

void PlantHoyaCordataProps::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlantHoyaCordataProps);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantPropertySheet);

	REFLECTION_CLASSBUILDER_END(PlantHoyaCordataProps);
}

void PlantHoyaCordata::AllPhase2BufferPlant()
{
	std::vector<BoardEntity*> entities;
	Sexy::Rect area(m_plant->CalcColumnPosition() - 1, m_plant->CalcRowPosition() - 1, 3, 3);
	EntityFinder::GetEntitiesInGridSquares(entities, ENTITYTYPE_PLANT, area);
	if (entities.size() != 0)
	{
		for (std::vector<BoardEntity*>::iterator it = entities.begin(), end = entities.end(); it != end; ++it)
		{
			BoardEntity* entity = *it;
			if (entity && entity->IsA<Plant>())
			{
				if (std::find(AllBufferPlantTargets.begin(), AllBufferPlantTargets.end(), entity->GetPtr()) != AllBufferPlantTargets.end())
					Phase2BufferPlant(entity->Cast<Plant>());
			}
		}
	}
}

void PlantHoyaCordata::onAnimStoppedCallback(const std::string& i_labelname)
{
	if (i_labelname == "attack02")
	{
		if (Phase2flag)
			m_plant->GetAnimRig()->Cast<PlantAnimRig_HoyaCordata>()->setIdleTag("attack_lv5");
		else
			m_plant->GetAnimRig()->Cast<PlantAnimRig_HoyaCordata>()->setIdleTag("attack");
	}
	else if (i_labelname == "sleep")
	{
		m_plant->GetAnimRig()->Cast<PlantAnimRig_HoyaCordata>()->setIdleTag("sleep_idle");
		Phase2flag = false;
		SetState(17);
	}
	else if (i_labelname == "sleep_over")
	{
		m_plant->GetAnimRig()->Cast<PlantAnimRig_HoyaCordata>()->setIdleTag("idle");
		SetState(11);
	}
}


void PlantHoyaCordata::CurePlant()
{
	if (_m_state == 12)
	{
		PlantGroup* group = gLawnApp->m_board->GetPlantGroupAt(TargetsPos);
		if (group)
		{
			for (int i = 0; i < group->Count(); i++)
				BufferPlantHealth(group->Plants()[i].Get(), 1.0f);
		}
	}
	else if (_m_state == 14)
	{
		std::vector<BoardEntity*> entities;
		Sexy::Rect area(m_plant->CalcColumnPosition() - 1, m_plant->CalcRowPosition() - 1, 3, 3);
		EntityFinder::GetEntitiesInGridSquares(entities, ENTITYTYPE_PLANT, area);
		if (entities.size() != 0)
		{
			for (std::vector<BoardEntity*>::iterator it = entities.begin(), end = entities.end(); it != end; ++it)
			{
				BoardEntity*& entity = *it;
				if (std::find(AllBufferPlantTargets.begin(), AllBufferPlantTargets.end(), entity->GetPtr()) != AllBufferPlantTargets.end())
					BufferPlantHealth(entity->Cast<Plant>(), 2.0f);
			}
		}
	}
}

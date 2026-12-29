//
//  Projectile.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-23.
//

#include "SexyAppFramework/Common.h"

#include "Projectile.h"
#include "AudioMgr.h"
#include "GameEventMgr.h"
#include "PlantPropertySheet.h"
#include "PVZCheats.h"
#include "BoardTransforms.h"
#include "Board.h"
#include "CardGameUtils.h"
#include "LawnApp.h"
#include "NewPVPUtils.h"
#include "GridItemArmrack.h"
#include "BoardConstants.h"
#include "BoardEntity.h"
#include "Effect_PopAnim.h"
#include "EntityFinder.h"
#include "PopAnimRig.h"
#include "PlantBoostMgr.h"
#include "NameMapper.h"
#include "Plant.h"
#include "Zombie.h"
#include "ScaledApp.h"
#include "ReflectionBuilder.h"

static CachedResourcePtr<Sexy::Image> IMAGE_PEA_SHADOWS("IMAGE_PEA_SHADOWS");

/////////////// Lifecycle ///////////////

Projectile::~Projectile()
{
	if (m_attachedAnimRig.IsValid())
		m_attachedAnimRig->Destroy();
	m_attachedAnimRig.ClearId();

	m_groundEffect.Destroy();
	m_attachedEffects.Clear();
}

Projectile::Projectile()
	: m_iAppendExtraDamage(1.0f)
{
	m_cachedPropertySheet = NULL;
	m_collideLeftToRight = true;
	m_shouldKeepRoofZ = false;
	m_instigatorLevel = 1;
	m_destroyOnOutOfStage = false;
	m_needNotifyCollideEntity = false;
	m_isHolo = false;
	m_baseRotation = 0;
	m_keepRoofZ = 0;
}

void Projectile::InitializeProjectile(ProjectilePropertySheetPtr i_propertySheet, float i_attackLevel, float i_normalDamage, float i_specialDamage)
{
	m_boardRow = -1;
	m_previousBoardRow = -1;
	m_boardRowHeight = 1;
	m_iAppendExtraDamage = 1.0f;
	m_teamFlags = TEAM_None;
	m_propertyFlags = PROJECTILE_FLAG_None;
	m_normalDamage = i_normalDamage;
	m_specialDamage = i_specialDamage;
	m_timeStepOverride = -1.0f;
	m_attackLevel = i_attackLevel;

	if (i_propertySheet->GradedSplashDamage.empty())
		m_splashDamage = i_propertySheet->SplashDamage;
	else
		m_splashDamage = i_propertySheet->GradedSplashDamage[i_attackLevel];

	if (i_propertySheet->GradedSplashDamage.empty())
		m_splashDamage = i_propertySheet->SplashDamage;
	else
		m_splashDamage = i_propertySheet->GradedSplashDamage[i_attackLevel];

	SetPropertySheet(i_propertySheet);
	ProjectileHelpers::RandomizeVelocities(this);
	onProjectileInitialized();

	m_collideType = GetProps()->CollisionFlags;
	m_shouldAffectTarget = true;
	m_mirrored = false;
	m_pierceCount = 0;
	m_maxPierceCount = 0;
	m_critical = false;
	m_forceCollision = false;
	gMessageRouter->Post(&Message::NotifyProjectileCreated, this);
}

void Projectile::SetPropertySheet(ProjectilePropertySheetPtr i_propertySheet)
{
	m_propertySheetPtr = i_propertySheet;
	m_cachedPropertySheet = m_propertySheetPtr;

	m_damageFlags = getProps()->DamageFlags;
	m_damageAmount = getProps()->BaseDamage;
	m_damageConditions = getProps()->Conditions;
	m_stunDurationAmount = getProps()->StunDuration;

	if (!getProps()->RenderImage.empty())
	{
		RtWeakPtr<Image> image = GetImageByName(getProps()->RenderImage);
		SetRenderImage(image);
	}
	else
		SetRenderImage(NULL);

	if (!getProps()->AttachedPAM.empty())
		SetAttachedPAM(GetPAMByName(getProps()->AttachedPAM), getProps()->AttachedPAMOffset);
	else
		SetAttachedPAM(NULL, SexyVector2());

	SetScale(getProps()->InitialScale.GetRandomValue());
	SetShadow(getProps()->HasShadow);
	SetFlag(m_propertyFlags, PROJECTILE_FLAG_FOLLOWSGROUND, getProps()->FollowsGround);

	if (m_instigator && m_instigator.IsValid())
	{
		if (m_instigator->IsA<Plant>())
		{
			float damageRate = 1.0f;
			Plant* plant = m_instigator->CastChecked<Plant>();
			int plantID = PlantNameMapper::GetInstance().GetIdForType(plant->GetType());
			const ProjectilePropertySheet* props = getProps();
			for (size_t i = 0; i < props->DamageType.size(); i++)
			{
				if (props->DamageType[i] == P_TYPE_FLAME)
					damageRate += PlantBoostMgr::GetInstance().GetPlantBoostValue(plantID, IMPROVED_FLAME_DAMAGE);
				else if (props->DamageType[i] == P_TYPE_COLD)
					damageRate += PlantBoostMgr::GetInstance().GetPlantBoostValue(plantID, IMPROVED_COLD_DAMAGE);
				else if (props->DamageType[i] == P_TYPE_LIGHTNING)
					damageRate += PlantBoostMgr::GetInstance().GetPlantBoostValue(plantID, IMPROVED_LIGHTNING_DAMAGE);
				else if (props->DamageType[i] == P_TYPE_EXPLODE)
					damageRate += PlantBoostMgr::GetInstance().GetPlantBoostValue(plantID, IMPROVED_EXPLODE_DAMAGE);
				else if (props->DamageType[i] == P_TYPE_POISON)
					damageRate += PlantBoostMgr::GetInstance().GetPlantBoostValue(plantID, IMPROVE_POISON);
				else if (props->DamageType[i] == P_TYPE_MAGIC)
					damageRate += PlantBoostMgr::GetInstance().GetPlantBoostValue(plantID, IMPROVED_MAGIC_DAMAGE);
			}
			m_specialDamage = damageRate;
		}
	}
}

/////////////// Accessors ///////////////

void Projectile::SetCollideType(CollisionTypeFlags types)
{
	m_collideType = types;
}

void Projectile::SetShouldKeepRoofZ(bool i_flag)
{
	m_shouldKeepRoofZ = i_flag;
}

void Projectile::SetUpdateTimeOverride(pvztime_t i_newTimeStep)
{
	m_timeStepOverride = i_newTimeStep;
}

void Projectile::SetPaused(bool i_paused)
{
	SetFlag(m_propertyFlags, PROJECTILE_FLAG_PAUSED, i_paused);
}

void Projectile::SetShadow(bool i_showShadow)
{
	SetFlag(m_propertyFlags, PROJECTILE_FLAG_HIDESHADOW, !i_showShadow);
}

void Projectile::clearAttachedEffects()
{
	m_attachedEffects.Clear();
}

AttachedBoardEntityNode* Projectile::GetOrCreateAttachedBoardEntity(const std::string& i_entityName)
{
	return (AttachedBoardEntityNode*)&m_attachedBoardEntities.FindOrCreate(i_entityName);
}

bool Projectile::CollidesWithType(CollisionTypeFlags testTypes) const
{
	return (testTypes & m_collideType) != 0;
}

bool Projectile::IsHeadShot() const
{
	return GetProps()->CheckHeadShot;
}

bool Projectile::IsSkipAdditionalAngularVelocity()
{
	return GetProps()->SkipAdditionalAngularVelocity;
}

RtWeakPtr<ProjectilePropertySheet> Projectile::getPropsNoCache()
{
	return m_propertySheetPtr;
}

bool Projectile::IsLobbed() const
{
	return GetAcceleration().z != 0;
}

/////////////// Collision ///////////////

bool Projectile::OnCollideEntity(BoardEntity* i_entity)
{
	if (m_needNotifyCollideEntity)
		gMessageRouter->Post(&Message::NotifyProjectileCollideEntity, this, i_entity);

	playSound(i_entity);
	damageEntity(i_entity);
	return handleImpact(i_entity);
}

bool Projectile::OnCollideGround()
{
	const ProjectilePropertySheet* props = getProps();
	if (!props->ImpactSoundEvent.empty())
		gAudioMgr->SendEventThrottled(props->ImpactSoundEvent, props->ImpactSoundThrottleTimer);

	return handleImpact();
}

bool Projectile::OnCollideRoof()
{
	bool result = OnCollideGround();
	if (!IsDestroyed())
		Destroy();

	return result;
}

FRect Projectile::calcCollisionRectBoardSpace(const SexyVector3& i_pos) const
{
	float scale = 1.0f;
	if (CardGameUtils::IsPlayingCardGame() || NewPVPUtils::IsPlayingNewPVP())
		scale = m_scale;

	FRect rect = GetCollisionRect();
	rect.mX *= scale;
	rect.mY *= scale;
	rect.mWidth *= scale;
	rect.mHeight *= scale;
	rect.Offset(i_pos.x, i_pos.y - i_pos.z);
	return rect;
}

Rect Projectile::CalcSweptCollisionRectBoardSpace() const
{
	FRect currentRect = calcCollisionRectBoardSpace(m_position);
	FRect previousRect = calcCollisionRectBoardSpace(m_previousPosition);
	FRect rect = currentRect.Union(previousRect);
	return Rect(rect.mX, rect.mY, rect.mWidth, rect.mHeight);
}

void Projectile::getCollisionEntities(std::vector<BoardEntity*>& o_entities, const Rect& i_projectileRect) const
{
	int rowHeight = GetRowHeight();
	int row = GetRow();
	int bottomRow = row + rowHeight - 1;
	int previousRow = m_previousBoardRow;
	int previousBottomRow = previousRow + rowHeight - 1;
	int minRow = std::min(row, previousRow);
	int maxRow = std::max(bottomRow, previousBottomRow);

	BoardEntityTypeFlag types = ENTITYTYPE_None;
	if (CollidesWithType(COLLIDE_GRIDITEMS))
		types |= ENTITYTYPE_GRIDITEM;
	if (CollidesWithType(COLLIDE_ALL_ZOMBIES))
		types |= ENTITYTYPE_ZOMBIE;
	if (CollidesWithType(COLLIDE_ALL_PLANTS))
		types |= ENTITYTYPE_PLANTGROUP;
	if (CollidesWithType(COLLIDE_Everything))
		types |= ENTITYTYPE_OTHERBOARDENTITIES;

	EntityFinder::GetEntitiesTouchingRectangle(o_entities, types, i_projectileRect, minRow, maxRow);

	if (m_collideLeftToRight)
		std::sort(o_entities.begin(), o_entities.end(), BoardEntity::BoardEntityLeftToRightSortFunc);
	else
		std::sort(o_entities.begin(), o_entities.end(), BoardEntity::BoardEntityRightToLeftSortFunc);
}

Rect Projectile::CalcCollisionRectBoardSpace() const
{
	float scale = 1.0f;
	if (CardGameUtils::IsPlayingCardGame() || NewPVPUtils::IsPlayingNewPVP())
		scale = m_scale;

	FRect rect = GetCollisionRect();
	rect.mX *= scale;
	rect.mY *= scale;
	rect.mWidth *= scale;
	rect.mHeight *= scale;
	const SexyVector3& position = GetPosition();
	rect.Offset(position.x, position.y - position.z);
	return Rect(rect.mX, rect.mY, rect.mWidth, rect.mHeight);
}

FRect Projectile::GetCollisionRect() const
{
	return (m_collisionRect.mWidth == 0 || m_collisionRect.mHeight == 0) ? GetProps()->CollisionRect : m_collisionRect;
}

/////////////// Damage ///////////////

float Projectile::GetDamageAmount()
{
	getProps();
	return GetDamageRate() * m_damageAmount;
}

void Projectile::damageEntity(BoardEntity* i_entity)
{
	if (m_shouldAffectTarget)
	{
		DamageInfo damageInfo;
		fillDamageInfo(damageInfo, i_entity);
		damageInfo.DamageGrid = Point(i_entity->CalcColumnPosition(), GetRow());
		i_entity->TakeDamage(damageInfo);
	}
}

void Projectile::healEntity(BoardEntity* i_entity)
{
	DamageInfo damageInfo;
	fillDamageInfo(damageInfo);
	damageInfo.Amount = -GetProps()->HealAmount;
	damageInfo.DamageGrid = Point(i_entity->CalcColumnPosition(), GetRow());
	i_entity->TakeDamage(damageInfo);
}

void Projectile::playSound(BoardEntity* i_entity)
{
	const ProjectilePropertySheet* props = getProps();
	if (TestFlag(m_propertyFlags, PROJECTILE_FLAG_FORCEIMPACTSOUND) || !i_entity->HasPlayedImpactSound())
	{
		if (!props->ImpactSoundEvent.empty())
		{
			if (i_entity && i_entity->IsA<GridItemArmrack>())
				i_entity->PlayPositionalSound(StrFormat("Play_Zomb_Kongfu_Armrack_Hit%d", Rand(3) + 1));
			else
				i_entity->PlayPositionalSound(props->ImpactSoundEvent, props->ImpactSoundThrottleTimer);
		}
	}
}

void Projectile::SetInstigator(BoardEntity* i_instigator)
{
	m_instigator = NULL;
	if (i_instigator)
	{
		m_instigator = i_instigator->GetPtr();
		m_teamFlags = i_instigator->GetTeamFlags();
		m_instigatorLevel = i_instigator->GetCurrentLevel();
	}

	onSetInstigator(i_instigator);
}

void Projectile::radiateSplashDamage(BoardEntity* i_impactedEntity)
{
	if (i_impactedEntity && i_impactedEntity->NeutralizeSplashDamage())
		return;

	const ProjectilePropertySheet* props = getProps();
	if (props->SplashDamage > 0 && props->SplashRadius > 0)
	{
		DamageInfo damageInfo;
		fillDamageInfo(damageInfo);
		damageInfo.Amount = m_splashDamage * (props->DisableSplashDamageRate ? 1.0f : GetDamageRate());
		damageInfo.AddCondition(ZCONDITION_Stunned, m_stunDurationAmount);
		SetFlag(damageInfo.Flags, DAMAGE_FROM_SHOOTER, false);
		SetFlag(damageInfo.Flags, DAMAGE_FROM_LOBBED, false);

		SexyVector2 center(m_position.x, m_position.y);
		Rect gridRect = BoardTransforms::GridToBoardSpaceRect(0, m_boardRow);
		center.y = gridRect.mY + gridRect.mHeight / 2;

		int rowRange = (int)props->SplashRadius / 2;
		int topRow = m_boardRow - rowRange;
		int bottomRow = m_boardRow + rowRange;

		std::vector<BoardEntity*> entities;
		BoardEntityTypeFlag types = ENTITYTYPE_ZOMBIE | ENTITYTYPE_GRIDITEM;
		if (GetTeamFlags() == TEAM_ZOMBIES)
			types |= ENTITYTYPE_PLANT;
		EntityFinder::GetEntitiesTouchingCircle2D(entities, types, center, BoardConstants::GRIDSQUARE_WIDTH() * sqrt(props->SplashRadius), topRow, bottomRow);

		for (size_t i = 0; i < entities.size(); i++)
		{
			if (entities[i]->IsOnOpposingTeam(GetTeamFlags()))
			{
				Zombie* zombie = entities[i]->Cast<Zombie>();
				if (!zombie || zombie->CollidesWithType(COLLIDE_ALL_ZOMBIES))
				{
					if (entities[i] != i_impactedEntity)
					{
						entities[i]->TakeDamage(damageInfo);
						onSplashDamageHitEntity(entities[i]);
					}
				}
			}
		}

		if (getProps()->ShakeBoardOnSplash)
			gLawnApp->m_board->ShakeBoard(3, -4, 0.25f);
	}
}

void Projectile::fillDamageInfo(DamageInfo& o_info, BoardEntity* pImpactedEntity)
{
	const ProjectilePropertySheet* props = getProps();
	o_info.Amount = GetDamageRate() * m_damageAmount;
	o_info.ResilienceDamage.ExtraDamage = props->ExtraResilienceDamage;

	if (m_maxPierceCount > 0 && m_pierceCount < m_maxPierceCount)
		o_info.Amount *= 0.5f;

	if (m_stunDurationAmount > 0)
		o_info.AddCondition(ZCONDITION_Stunned, m_stunDurationAmount);

	if (m_critical)
		o_info.Amount *= 3.0f;

	if (props->AffectFPS)
		o_info.Reserved58 = true;

	o_info.Instigator = m_instigator;
	o_info.Flags = m_damageFlags;

	for (const ZombieConditionEntry& entry : props->Conditions)
	{
		o_info.AddCondition(entry.Condition, entry.Duration.GetRandomValue());
		if (entry.Condition == ZCONDITION_Chilled)
			o_info.AddCondition(GCONDITION_Chilled, entry.Duration.GetRandomValue());
		else if (entry.Condition == ZCONDITION_Frozen)
			o_info.AddCondition(GCONDITION_Frozen, entry.Duration.GetRandomValue());
		else if (entry.Condition == ZCONDITION_Water)
			o_info.AddCondition(GCONDITION_Water, entry.Duration.GetRandomValue());
	}

	if (m_instigator && m_instigator->IsA<Plant>())
	{
		Plant* plant = m_instigator->CastChecked<Plant>();
		if (plant && props->starLevelConditions.size() > 0)
		{
			int index = plant->GetCurrentLevel() - 1;
			float chance = Rand(1.0f);
			if (index >= 0 && index < props->starLevelConditions.size())
			{
				const StarLevelConditionEntry& entry = props->starLevelConditions[index];
				if ((plant->IsSkillCheat() && plant->IsSkillActivate()) || (!plant->IsSkillCheat() && chance < entry.chance))
				{
					ZombieConditionInfo info;
					info.Condition = entry.Condition;
					info.BlackList = entry.BlackList;
					o_info.AddCondition(info, entry.Duration);
				}
			}
		}

		o_info.Amount += plant->GetDamageConstValue();
	}
}

/////////////// Movement ///////////////

void Projectile::SnapToGround(bool i_snapOnlyUnderGround)
{
	const SexyVector3& position = GetPosition();
	float groundZ = CalcGroundZHeight(position);
	if (!i_snapOnlyUnderGround || position.z < groundZ)
		m_position.z = groundZ + m_initialHeight;
}

void Projectile::ApplyRotationToVelocity(const SexyTransform2D& i_rotationTransform)
{
	m_velocity = i_rotationTransform * m_velocity;
}

void Projectile::SetRotatedVelocity(float i_magnitude)
{
	float rotation = GetRotation();
	SetVelocity(SexyVector3(cosf(rotation) * i_magnitude, -sinf(rotation) * i_magnitude, 0));
}

void Projectile::LaunchAtFromProps(const Sexy::SexyVector3 &i_target, const class PultProjectileProps& props)
{
	float lobHeight = props.LobHeight + Rand(props.LobHeight * props.LobHeightVariance);
	float timeOfFlight = props.TimeOfFlight + Rand(props.TimeOfFlight * props.TimeOfFlightVariance);
	LaunchAt(i_target, lobHeight, timeOfFlight);
}

void Projectile::SetPosition(MATH_TYPE i_x, MATH_TYPE i_y, MATH_TYPE i_z)
{
	m_previousBoardRow = m_boardRow;
	m_previousPosition = m_position;

	float previousY = m_position.y;
	m_position.x = i_x;
	m_position.y = i_y;
	m_position.z = i_z;

	if (previousY != i_y)
	{
		int row = gLawnApp->IsInModule(Module_Pooyan) ? BoardTransforms::BoardSpaceToGridYUnbounded(i_y) : BoardTransforms::BoardSpaceToGridYKeepOnBoard(i_y);
		SetRow(row);
		SetRenderOrder(Board::MakeRenderOrder(RENDER_LAYER_PROJECTILE, row, 0));
	}
}

void Projectile::InitialSetPosition(const float i_x, const float i_y, const float i_z)
{
	m_previousPosition = m_position = SexyVector3(i_x, i_y, i_z);

	int row = BoardTransforms::BoardSpaceToGridYKeepOnBoard(i_y);
	SetRow(row);
	m_previousBoardRow = row;
	m_initialHeight = i_z;
	SetRenderOrder(Board::MakeRenderOrder(RENDER_LAYER_PROJECTILE, row, 0));

	if (gLawnApp->m_board->m_roofStage)
	{
		const SexyVector3& position = GetPosition();
		m_keepRoofZ = position.z - gLawnApp->m_board->calculateRoofOffsetZ(position.x);
	}
}

void Projectile::LaunchAt(const SexyVector3& i_target, float i_apexHeight, pvztime_t i_timeToHit)
{
	SexyVector3 position = GetPosition();
	SexyVector3 velocity;
	SexyVector3 acceleration;
	CalculateTossVelocity(position, i_target, i_apexHeight, i_timeToHit, velocity, acceleration);
	SetVelocity(velocity);
	SetAcceleration(acceleration);
}

void Projectile::Update()
{
	updateGroundEffect();

	if (!IsPaused())
	{
		pvztime_t dt = PVZ_Dt();
		if (GetUpdateTimeOverride() >= 0)
		{
			dt = GetUpdateTimeOverride();
			SetUpdateTimeOverride(-1.0f);
		}

		moveThroughTime(dt);
		updateOverlayEffects();
		onUpdate(dt);

		if (m_destroyOnOutOfStage && !IsDestroyed())
		{
			Rect rect = CalcSweptCollisionRectBoardSpace();
			if (rect.mX > BoardConstants::BOARD_WIDTH - BoardConstants::GRIDSQUARE_WIDTH())
				Destroy();
		}

		ProjectileHelpers::CheckForCollisions(this);
		onPostUpdate();
	}

	PopAnimRig* animRig = m_attachedAnimRig;
	if (animRig)
		animRig->UpdateAnim(PVZ_T(), PVZ_Dt());

	if (gLawnApp->m_board->m_roofStage)
	{
		if (m_position.z < gLawnApp->m_board->calculateRoofOffsetZ(m_position.x))
			OnCollideRoof();
	}
}

void Projectile::moveThroughTime(pvztime_t i_dt)
{
	ProjectileHelpers::Integrate(this, i_dt);

	if (GetProps()->RotateToMatchVelocity)
	{
		const SexyVector3& velocity = GetVelocity();
		SetRotation(atan2f(velocity.z, velocity.x) + m_baseRotation);
	}
	else
		SetRotation(GetRotation() + i_dt * GetAngularVelocity());

	if (TestFlag(m_propertyFlags, PROJECTILE_FLAG_FOLLOWSGROUND))
		SnapToGround(false);

	if (m_shouldKeepRoofZ && gLawnApp->m_board->m_roofStage)
	{
		SexyVector3 position = GetPosition();
		position.z = gLawnApp->m_board->calculateRoofOffsetZ(GetPosition().x) + m_keepRoofZ;
		SetPosition(position);
	}
}

static float CalcClosestRotation(float i_x, float i_y, float i_rotation)
{
	if (fabsf(i_x) < 0.001f)
		return i_y < 0 ? -SEXYMATH_PI / 2 : SEXYMATH_PI / 2;

	float rotation = atan2f(-i_y, i_x);
	float otherRotation = rotation + copysign(SEXYMATH_2PI, i_rotation);
	return fabsf(i_rotation - rotation) < fabsf(i_rotation - otherRotation) ? rotation : otherRotation;
}

void Projectile::RotateTowardTarget()
{
	BoardEntity* target = GetTarget();
	if (!target)
		return;

	const SexyVector3& position = GetPosition();
	const SexyVector3& velocity = GetVelocity();
	SexyVector3 targetPosition = target->GetPosition() + SexyVector3(0, S(-15.0f), 0);
	SexyVector3 direction = (targetPosition - position).Normalize();
	SetRotation(CalcClosestRotation(direction.x, direction.y, GetRotation()));
	SetRotatedVelocity(velocity.Magnitude());
}

/////////////// Drawing ///////////////

void Projectile::onDraw(Graphics* i_g)
{
	if (IsHidden())
		return;

	PopAnimRig* animRig = m_attachedAnimRig;
	Point absPos = gLawnApp->m_board->GetAbsPos();
	float x = INV_S(absPos.mX) + m_position.x;
	float y = m_position.y - m_position.z + INV_S(absPos.mY);

	GraphicsAutoState autoState(i_g);
	onApplyDrawClipRect(i_g);

	if (getProps()->RenderColor != Color::White)
	{
		i_g->SetColorizeImages(true);
		if (animRig)
			animRig->SetPAMColor(getProps()->RenderColor);
		i_g->SetColor(getProps()->RenderColor);
	}

	if (m_renderImage.IsValid())
	{
		Rect srcRect(0, 0, m_renderImage->GetCelWidth(), m_renderImage->GetCelHeight());
		bool mirrored = m_velocityScale.x < 0;
		if (m_mirrored)
			mirrored = !mirrored;
		float mirrorScale = mirrored ? -1.0f : 1.0f;

		if (m_isHolo)
		{
			float origX = i_g->mScaleOrigX;
			float snapX = floorf((S(x) - origX) * i_g->mScaleX);
			float origY = i_g->mScaleOrigY;
			float snapY = floorf((S(y) - origY) * i_g->mScaleY);
			SexyTransform2D matrix;
			Color holoColor(72, 230, 234, 255);
			TodScaleRotateTransformMatrix(matrix, origX + 20.0 + snapX, origY - 20.0 + snapY, m_rotation, m_scale * i_g->mScaleX * mirrorScale, m_scale * i_g->mScaleY);
			TodBltMatrix(i_g, m_renderImage.operator->(), matrix, i_g->mClipRect, holoColor, i_g->mDrawMode, srcRect);
		}
		else
		{
			float drawX = floorf((S(x) - i_g->mScaleOrigX) * i_g->mScaleX) + i_g->mScaleOrigX;
			float drawY = floorf((S(y) - i_g->mScaleOrigY) * i_g->mScaleY) + i_g->mScaleOrigY;
			SexyTransform2D matrix;
			TodScaleRotateTransformMatrix(matrix, drawX, drawY, m_rotation, m_scale * i_g->mScaleX * mirrorScale, m_scale * i_g->mScaleY);
			TodBltMatrix(i_g, m_renderImage.operator->(), matrix, i_g->mClipRect, Color::White, i_g->mDrawMode, srcRect);
		}
	}

	if (animRig)
	{
		float mirrorScale = m_mirrored ? -1.0f : 1.0f;
		x = x + mirrorScale * m_attachedAnimRigOffset.x - INV_S(absPos.mX);
		y = y + m_attachedAnimRigOffset.y - INV_S(absPos.mY);

		if (m_isHolo)
		{
			Color holoColor(72, 230, 234, 255);
			float origX = i_g->mScaleOrigX;
			float snapX = floorf((S(x) - origX) * i_g->mScaleX);
			float origY = i_g->mScaleOrigY;
			float snapY = floorf((S(y) - origY) * i_g->mScaleY);
			SexyTransform2D matrix = SexyTransform2D::CreateTransformWithPivot(SexyVector2(origX + 20.0 + snapX, origY - 20.0 + snapY), m_rotation, SexyVector2(mirrorScale * m_scale, m_scale), m_attachedAnimRigOffset * S(-1.0f));
			Color oldColor = animRig->GetPAMColor();
			Color newColor = oldColor;
			newColor = newColor * holoColor;
			animRig->SetPAMColor(newColor);
			animRig->Draw(i_g, matrix);
			animRig->SetPAMColor(oldColor);
		}
		else
		{
			float drawX = floorf((S(x) - i_g->mScaleOrigX) * i_g->mScaleX) + i_g->mScaleOrigX;
			float drawY = floorf((S(y) - i_g->mScaleOrigY) * i_g->mScaleY) + i_g->mScaleOrigY;
			SexyTransform2D matrix = SexyTransform2D::CreateTransformWithPivot(SexyVector2(drawX, drawY), m_rotation, SexyVector2(mirrorScale * m_scale, m_scale), m_attachedAnimRigOffset * S(-1.0f));
			animRig->Draw(i_g, matrix);
		}
	}

	if (getProps()->RenderColor != Color::White)
		i_g->SetColorizeImages(false);
}

void Projectile::onDrawShadow(Graphics* i_g)
{
	if (IsHidden() || TestFlag(m_realObjectFlags, ROFLAG_UseGroundClipRect) || TestFlag(m_propertyFlags, PROJECTILE_FLAG_HIDESHADOW))
		return;

	Image* shadowImage = IMAGE_PEA_SHADOWS;
	if (!shadowImage)
		return;

	float shadowScale = m_position.z > 200.0f ? (m_position.z < 800.0f ? 1.0f - (m_position.z - 200.0f) / 600.0f : 0.0f) : 1.0f;
	if (shadowScale > 0.01f)
	{
		Rect srcRect(0, 0, shadowImage->GetCelWidth(), shadowImage->GetCelHeight());
		Point absPos = gLawnApp->m_board->GetAbsPos();
		float x = m_position.x + INV_S(absPos.mX);
		float y = m_position.y + INV_S(absPos.mY);
		if (m_isHolo)
			x += 20.0f;
		if (gLawnApp->m_board && gLawnApp->m_board->m_roofStage)
			y -= gLawnApp->m_board->calculateRoofOffsetZ(m_position.x);

		float drawX = floorf((S(x) - i_g->mScaleOrigX) * i_g->mScaleX) + i_g->mScaleOrigX;
		float drawY = floorf((S(y) - i_g->mScaleOrigY) * i_g->mScaleY) + i_g->mScaleOrigY;
		SexyTransform2D matrix;
		TodScaleRotateTransformMatrix(matrix, drawX, drawY, 0, m_scale * i_g->mScaleX * shadowScale, m_scale * i_g->mScaleY * shadowScale);
		TodBltMatrix(i_g, shadowImage, matrix, i_g->mClipRect, Color::White, i_g->mDrawMode, srcRect);
	}
}

/////////////// Effects ///////////////

bool Projectile::ShouldDrawShadow() const
{
	return RealObject::ShouldDrawShadow() && !TestFlag(m_realObjectFlags, ROFLAG_UseGroundClipRect) && !TestFlag(m_propertyFlags, PROJECTILE_FLAG_HIDESHADOW);
}

void Projectile::calcRandomSplatOffset(SexyVector2& o_offset)
{
	o_offset.x = getProps()->ImpactOffset[0].GetRandomValue() + gCheat_X;
	o_offset.y = getProps()->ImpactOffset[1].GetRandomValue() + gCheat_Y;
}

void Projectile::updateOverlayEffects()
{
	m_attachedEffects.UpdateDynamicScaleForAllEffects(m_scale);
	m_attachedEffects.Update(PVZ_Dt());
}

std::string Projectile::getImpactPam()
{
	return getProps()->ImpactPAM;
}

AttachedEffect& Projectile::AddAttachedEffect(const char* iEffectName, const char* iPanAnimName, const char* iAnimName, const SexyVector3& iOffset, int iRenderLayerOffset, bool iPlayOnce, bool iDisableDynamicScaling, const AnimSelectionMethod i_method)
{
	AttachedEffect& effect = static_cast<AttachedEffect&>(m_attachedEffects.FindOrCreate(iEffectName));
	effect.InitializeWithAnimation(GetPAMByName(iPanAnimName).Get());
	if (!iPlayOnce)
		effect.PlayAnimLooped(iAnimName, i_method);
	else
		effect.PlayAnimAndDestroy(iAnimName, i_method);
	effect.Attach(this, iOffset, iRenderLayerOffset);
	effect.m_disableDynamicScaling = iDisableDynamicScaling;
	onEffectAttached(effect, iDisableDynamicScaling);
	return effect;
}

void Projectile::CreateCriticalEffect()
{
	RtWeakPtr<Effect_PopAnim> effect = gLawnApp->m_board->AddEffect<Effect_PopAnim>()->GetPtr();
	effect->SetBoardSpaceOrigin(GetPosition(), RENDER_LAYER_ABOVE_UI);
	effect->CreatePopAnimRig(GetPAMByName("POPANIM_EFFECTS_HEADSHOT"));
	effect->SetCentered(true);
	effect->PlaySingleAnimation("animation");
}

void Projectile::updateGroundEffect()
{
	if (m_groundEffect.IsCurrentEffectManual())
		return;

	const SexyVector3& position = GetPosition();
	GroundEffectType groundEffect = GROUND_EFFECT_Invalid;
	if (IsOnWaterTile(position) && ShouldClipWithWater() && position.z <= m_initialHeight)
		groundEffect = GROUND_EFFECT_Tide;
	m_groundEffect.SetGroundEffect(this, groundEffect, false);
}

void Projectile::SetAttachedPAM(PopAnim* i_PAM, const SexyVector2 i_offset)
{
	if (m_attachedAnimRig.IsValid())
		m_attachedAnimRig->Destroy();
	m_attachedAnimRig.ClearId();

	if (!i_PAM)
	return;

	std::string animRigClass = "PopAnimRig";
	if (getProps()->AttachedPAMAnimRigClass.length())
		animRigClass = getProps()->AttachedPAMAnimRigClass;

	PopAnimRig* animRig = PopAnimRig::CreateRig(i_PAM, RtClass::StaticGetClassNamed(animRigClass.c_str()));
	if (getProps()->AttachedPAMAnimationToPlay.length())
		animRig->PlayAndContinue(getProps()->AttachedPAMAnimationToPlay);

	m_attachedAnimRig = animRig->GetPtr();
	m_attachedAnimRigOffset = i_offset;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(Projectile);

void Projectile::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Projectile);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(RealObject);

		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtWeakPtr<RtObject>, m_propertySheetPtr);
		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtWeakPtr<RtObject>, m_instigator);
		REFLECTION_CLASSBUILDER_FIELD(int, m_instigatorLevel);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_timeStepOverride);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, m_previousPosition);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, m_velocity);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, m_acceleration);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_collideType);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector3, m_velocityScale);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_boardRow);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_previousBoardRow);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_boardRowHeight);
		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtWeakPtr<RtObject>, m_renderImage);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_renderOrder);
		REFLECTION_CLASSBUILDER_FIELD(float, m_scale);
		REFLECTION_CLASSBUILDER_FIELD(float, m_rotation);
		REFLECTION_CLASSBUILDER_FIELD(float, m_baseRotation);
		REFLECTION_CLASSBUILDER_FIELD(float, m_angularVelocity);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_mirrored);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_collideLeftToRight);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_shouldAffectTarget);
		REFLECTION_CLASSBUILDER_FIELD(float, m_damageAmount);
		REFLECTION_CLASSBUILDER_FIELD(float, m_stunDurationAmount);
		REFLECTION_CLASSBUILDER_FIELD_RENAME_UNSAFE(int64_t, m_damageFlags, m_damageFlags);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<ZombieConditionEntry>, m_damageConditions);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_propertyFlags);
		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtWeakPtr<RtObject>, m_attachedAnimRig);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_attachedAnimRigOffset);
		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtWeakPtr<RtObject>, m_target);
		REFLECTION_CLASSBUILDER_FIELD(EntityComponent_GroundEffect, m_groundEffect);
		REFLECTION_CLASSBUILDER_FIELD(AttachedEffectManager, m_attachedEffects);
		REFLECTION_CLASSBUILDER_FIELD(float, m_attackLevel);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_pierceCount);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_maxPierceCount);
		REFLECTION_CLASSBUILDER_FIELD(float, m_splashDamage);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_critical);
		REFLECTION_CLASSBUILDER_FIELD(float, m_normalDamage);
		REFLECTION_CLASSBUILDER_FIELD(float, m_specialDamage);
		REFLECTION_CLASSBUILDER_FIELD(float, m_iAppendExtraDamage);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_forceCollision);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_shouldKeepRoofZ);
		REFLECTION_CLASSBUILDER_FIELD(float, m_keepRoofZ);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_destroyOnOutOfStage);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_needNotifyCollideEntity);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_isHolo);
	REFLECTION_CLASSBUILDER_END(Projectile);
}

void Projectile::onEffectAttached(AttachedEffect& i_effect, bool i_disableDynamicScaling)
{
}

AttachedEffect* Projectile::GetAttachedEffect(const std::string& i_entityName)
{
	if (m_attachedEffects.Contains(i_entityName))
		return static_cast<AttachedEffect*>(&m_attachedEffects.FindOrCreate(i_entityName));
	return NULL;
}

void Projectile::DetachAttachedEffect(const char* i_entityName)
{
	AttachedEffect* effect = GetAttachedEffect(i_entityName);
	if (effect->IsValid())
		effect->Detach();
}

void Projectile::RemoveAttachedEffect(const char* i_entityName)
{
	m_attachedEffects.Remove(i_entityName);
}

AttachedBoardEntityNode* Projectile::GetAttachedBoardEntity(const std::string i_entityName)
{
	if (m_attachedBoardEntities.Contains(i_entityName))
		return (AttachedBoardEntityNode*)&m_attachedBoardEntities.FindOrCreate(i_entityName);
	return NULL;
}

bool Projectile::ShouldForceCollision(BoardEntity* i_entity)
{
	return false;
}

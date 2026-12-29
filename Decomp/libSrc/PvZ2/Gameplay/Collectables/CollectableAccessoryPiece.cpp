//
//  CollectableAccessoryPiece.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CollectableSpring.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CollectableAccessoryPiece);

void CollectableAccessoryPiece::onUpdate()
{
	Collectable::onUpdate();
	if (GetexpirationStartTime() < PVZ_EOT())
	{
		pvztime_t age = PVZ_T() - GetexpirationStartTime();
		if (GetType()->ExpireDuration - age <= 0.5f)
			TryToCollect();
	}
}

std::string CollectableAccessoryPiece::GetTypeName() const
{
	return GetType()->CastChecked<CollectableAvatarPieceType>()->TypeName;
}

std::string CollectableAccessoryPiece::GetAccessoryType() const
{
	return GetType()->CastChecked<CollectableAvatarPieceType>()->PlantName;
}

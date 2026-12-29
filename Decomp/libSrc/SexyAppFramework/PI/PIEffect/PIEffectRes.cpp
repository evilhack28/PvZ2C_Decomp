//
//  PIEffectRes.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/ResourceManager.h"
#include "SexyAppFramework/PIEffect.h"
#include "ReflectionBuilder.h"

using namespace Sexy;
using namespace Sexy::ResourceInfoTypes;

/////////////// Load ///////////////

bool PIEffectRes::DoLoad()
{
	AutoCrit aCrit(mManager->mLoadCrit);
	PIEffect* aPIEffect = new PIEffect();
	aPIEffect->LoadEffect(mPath);
	bool aOk = aPIEffect->mError.empty();
	if (!aOk)
	{
		mManager->Fail("PIEffect loading error: " + aPIEffect->mError + " on file " + mPath);
		delete aPIEffect;
	}
	else
	{
		mInstanceRtId = mManager->RegisterResourceInternal(NULL, aPIEffect, GetRtId(), BaseResource::RRT_Normal);
	}
	return aOk;
}

bool PIEffectRes::ParseRton()
{
	return true;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ResourceInfoTypes::PIEffectRes);

void PIEffectRes::StaticClassInit()
{
	StaticGetClass()->SetInstanceClass(PIEffect::StaticGetClass());
	StaticGetClass()->SetManifestTypeName(RtName(L"PIEffect"));
}

//
//  PILayer.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"

#include "PIEffect.h"

using namespace Sexy;

/////////////// Accessors ///////////////

void PILayer::SetVisible(bool isVisible)
{
	mVisible = isVisible;
}

PIEmitterInstance* PILayer::GetEmitter(int theIdx)
{
	if (theIdx < (int)mEmitterInstanceVector.size())
		return &mEmitterInstanceVector[theIdx];
	else
		return NULL;
}

PIEmitterInstance* PILayer::GetEmitter(const std::string& theName)
{
	for (int i = 0; i < (int)mEmitterInstanceVector.size(); i++)
	{
		if (theName.length() == 0 || stricmp(mEmitterInstanceVector[i].mEmitterInstanceDef->mName.c_str(), theName.c_str()) == 0)
			return &mEmitterInstanceVector[i];
	}
	return NULL;
}

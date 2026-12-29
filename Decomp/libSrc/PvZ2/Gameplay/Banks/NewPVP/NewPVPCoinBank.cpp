//
//  NewPVPCoinBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "NewPVPGame.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(NewPVPCoinBank);

void NewPVPCoinBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(NewPVPCoinBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(FuelBank);

	REFLECTION_CLASSBUILDER_END(NewPVPCoinBank);
}

void NewPVPCoinBank::OnMouseDown(const int i_mouseX, const int i_mouseY)
{
	updateButtonStates(i_mouseX, i_mouseY, true);
}

void NewPVPCoinBank::OnMouseMove(const int i_mouseX, const int i_mouseY)
{
	updateButtonStates(i_mouseX, i_mouseY, true);
}

void NewPVPCoinBank::OnMouseUp(const int i_mouseX, const int i_mouseY)
{
	updateButtonStates(i_mouseX, i_mouseY, false);
}

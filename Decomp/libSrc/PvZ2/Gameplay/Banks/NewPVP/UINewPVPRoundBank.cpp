//
//  UINewPVPRoundBank.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "NewPVPHealthBar.h"
#include "ReflectionBuilder.h"

UINewPVPRoundBank::UINewPVPRoundBank()
{
	m_totalRound = (decltype(m_totalRound))20;
	m_currentRound = 0;
}

UINewPVPRoundBank::~UINewPVPRoundBank()
{
}

RT_CLASS_IMPLEMENT(UINewPVPRoundBank);

void UINewPVPRoundBank::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(UINewPVPRoundBank);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(UINewPVPRoundBank);
}

//
//  GridTargetAdaptor.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "CardTarget.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridTargetAdaptor);

void GridTargetAdaptor::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridTargetAdaptor);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(CardTargetAdaptor);

	REFLECTION_CLASSBUILDER_END(GridTargetAdaptor);
}

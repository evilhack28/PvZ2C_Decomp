//
//  CrackerPropertySheet.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-22.
//

#include "SexyAppFramework/Common.h"

#include "Plant_Cracker.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(CrackerPropertySheet);

void CrackerPropertySheet::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(CrackerPropertySheet);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PlantPropertySheet);

	REFLECTION_CLASSBUILDER_END(CrackerPropertySheet);
}

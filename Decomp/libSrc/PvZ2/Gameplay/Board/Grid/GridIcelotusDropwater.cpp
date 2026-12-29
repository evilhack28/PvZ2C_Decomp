//
//  GridIcelotusDropwater.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Plant_Icelotus.h"
#include "GridItem.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(GridIcelotusDropwater);

void GridIcelotusDropwater::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(GridIcelotusDropwater);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GridItemAnimation);

		REFLECTION_CLASSBUILDER_FIELD(int, _state);
	REFLECTION_CLASSBUILDER_END(GridIcelotusDropwater);
}

void GridIcelotusDropwater::KillGridItem()
{
	GridItem::KillGridItem();
}

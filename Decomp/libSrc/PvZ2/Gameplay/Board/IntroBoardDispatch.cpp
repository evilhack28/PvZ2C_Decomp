//
//  IntroBoardDispatch.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "Board.h"
#include "ReflectionBuilder.h"

RT_CLASS_IMPLEMENT(IntroBoardDispatch);

void IntroBoardDispatch::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(IntroBoardDispatch);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(AnimationController);

		REFLECTION_CLASSBUILDER_FIELD(std::string, m_dispatchCommand);
	REFLECTION_CLASSBUILDER_END(IntroBoardDispatch);
}

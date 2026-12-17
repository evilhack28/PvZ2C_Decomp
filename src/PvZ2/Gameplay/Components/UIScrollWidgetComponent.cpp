//
//  UIScrollWidgetComponent.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "UIScrollWidget.h"
#include "ReflectionBuilder.h"

UIScrollWidgetComponent::~UIScrollWidgetComponent()
{
}

RT_CLASS_IMPLEMENT(UIScrollWidgetComponent);

void UIScrollWidgetComponent::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(UIScrollWidgetComponent);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Widget);

	REFLECTION_CLASSBUILDER_END(UIScrollWidgetComponent);
}

//
//  UILayoutDefinition.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "UILayoutDefinition.h"

#include "ReflectionBuilder.h"

/////////////// Logic ///////////////

bool UILayoutDefinition::NeedAttachLawnApp(void) const
{
	return m_bNeedAttachLawnApp;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(UILayoutDefinition);

void UILayoutDefinition::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(UIWidgetType);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_Type, Type);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_Name, Name);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_ID, ID);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_X, X);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_Y, Y);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_Width, Width);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_Height, Height);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_Clip, Clip);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_Text, Text);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_ImageNormal, ImageNormal);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_ImageDown, ImageDown);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_ImageBack, ImageBack);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_ImageType, ImageType);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(SexyVector2, m_Scale, Scale);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(Color, m_Color, Color);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(Color, m_PressColor, PressColor);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_FontIndex, FontIndex);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_Align, Align);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(float, m_Rotate, Rotate);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, m_Label, Label);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<UIWidgetType>, m_Childs, Childs);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_drawTab, DrawTab);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_tabWidth, TabWidth);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, m_tabHeight, TabHeight);
	REFLECTION_CLASSBUILDER_END(UIWidgetType);

	REFLECTION_CLASSBUILDER_BEGIN(UILayoutDefinition);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(PropertySheetBase);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_bNeedDarkenBG, NeedDarkenBG);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<std::string>, m_resGroups, ResGroups);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<UIWidgetType>, m_Widgets, Childs);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(bool, m_bNeedAttachLawnApp, NeedAttachLawnApp);
	REFLECTION_CLASSBUILDER_END(UILayoutDefinition);
}

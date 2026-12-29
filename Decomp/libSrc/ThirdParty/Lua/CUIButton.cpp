//
//  CUIButton.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUIButton.h"
#include "LuaEngine/CLuaEngine.h"
#include "StringHelper.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUIButton::CUIButton(int i_id, const std::string& i_normalImage, const std::string& i_pressedImage, int i_handler) : PVZ2UIButton(i_id, NULL), m_handler(i_handler)
{
	Image* normalImage = StringHelper::ToImage(i_normalImage, false);
	Image* pressedImage = StringHelper::ToImage(i_pressedImage, false);
	if (normalImage && pressedImage)
		SetDialogStates(PVZ2UIImage(normalImage, PVZ2UIIMAGE_SINGLE), PVZ2UIImage(pressedImage, PVZ2UIIMAGE_SINGLE));
}

CUIButton::~CUIButton()
{
	UnregisterLuaHandler();
}

/////////////// Accessors ///////////////

void CUIButton::SetImageType(PVZ2UIImageType i_type)
{
	m_normalImage.m_imageType = i_type;
	m_selectedImage.m_imageType = i_type;
}

void CUIButton::UnregisterLuaHandler()
{
	if (m_handler)
	{
		gLuaEngine->RemoveScriptHandler(m_handler);
		m_handler = 0;
	}
}

/////////////// Touch ///////////////

void CUIButton::TouchBegan(const Touch& i_touch)
{
	if (!m_radioButtonSelected && m_touchIdent == InvalidTouchID)
	{
		m_touchIdent = i_touch.ident;
		m_touchIsOver = true;
		if (m_handler)
			gLuaEngine->ExecuteListener(m_handler, "ButtonPress", mId);
	}
}

void CUIButton::TouchMoved(const Touch& i_touch)
{
	PVZ2UIButton::TouchMoved(i_touch);
}

void CUIButton::TouchEnded(const Touch& i_touch)
{
	if (!m_radioButtonSelected && m_touchIdent == i_touch.ident)
	{
		if (m_touchIsOver)
		{
			if (m_handler)
				gLuaEngine->ExecuteListener(m_handler, "ButtonDepress", mId);
			if (mIsOver && m_buttonType == PVZ2UIBUTTON_RADIO)
				SetRadioButtonSelected();
		}
		m_touchIdent = InvalidTouchID;
		m_touchIsOver = false;
	}
}

void CUIButton::TouchesCanceled()
{
	PVZ2UIButton::TouchesCanceled();
}

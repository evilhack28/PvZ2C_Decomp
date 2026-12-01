//
//  CUILabel.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/CUILabel.h"
#include "PrimeText_Game.h"
#include "TodLib/TodCommon.h"
#include "TodLib/TodStringFile.h"
#include "UIHelper.h"

using namespace Lua;
using namespace Sexy;

/////////////// Lifecycle ///////////////

CUILabel::CUILabel() : m_typeface(NULL), m_hAlignment(EA::Text::kHALeft), m_textColor(Color::Black)
{
}

CUILabel::CUILabel(const std::string& i_text) : m_typeface(NULL), m_hAlignment(EA::Text::kHALeft), m_textColor(Color::Black)
{
	m_text = StringToWString(i_text);
	m_typeface = NULL;
}

CUILabel::CUILabel(const SexyString& i_text) : m_typeface(NULL), m_hAlignment(EA::Text::kHALeft), m_textColor(Color::Black)
{
	m_text = i_text;
}

CUILabel::CUILabel(const std::string& i_key, const std::string& i_find, int i_number) : m_typeface(NULL), m_hAlignment(EA::Text::kHALeft), m_textColor(Color::Black)
{
	SetString(i_key, i_find, i_number);
}

CUILabel::CUILabel(const std::string& i_key, const std::string& i_find, char* i_replace) : m_typeface(NULL), m_hAlignment(EA::Text::kHALeft), m_textColor(Color::Black)
{
	SetString(i_key, i_find, i_replace);
}

CUILabel::~CUILabel()
{
}

/////////////// Accessors ///////////////

bool CUILabel::SetString(const std::string& i_key, const std::string& i_find, int i_number)
{
	SexyString key = StringToWString(i_key);
	SexyString find = StringToWString(i_find);
	m_text = TodReplaceNumberString(TodStringTranslate(key).c_str(), find.c_str(), i_number);
	return true;
}

bool CUILabel::SetString(const std::string& i_key, const std::string& i_find, char* i_replace)
{
	SexyString key = StringToWString(i_key);
	SexyString find = StringToWString(i_find);
	SexyString replace = StringToWString(i_replace);
	m_text = TodReplaceString(TodStringTranslate(key).c_str(), find.c_str(), replace);
	return true;
}

bool CUILabel::SetStringByID(const std::string& i_id)
{
	SexyString id = UTF8StringToWString(i_id);
	m_text = TodStringTranslate(id);
	return true;
}

void CUILabel::SetTypeface(PrimeTypeface* i_typeface)
{
	m_typeface = i_typeface;
}

void CUILabel::SetTypeface(PrimeText_PotentialTypeface* i_typeface)
{
	SetTypeface(i_typeface->Typeface());
}

void CUILabel::SetHAlignment(EA::Text::HAlignment i_alignment)
{
	m_hAlignment = i_alignment;
}

void CUILabel::SetTextColor(const Color& i_color)
{
	m_textColor = i_color;
}

void CUILabel::SetTextColorPreDefined(Color::PredefinedColor i_color)
{
	m_textColor = Color(i_color);
}

/////////////// Draw ///////////////

void CUILabel::Draw(Graphics* g)
{
	Widget::Draw(g);
}

void CUILabel::DrawAll(ModalFlags* i_flags, Graphics* i_g)
{
	if (m_typeface)
		m_typeface->DrawString_Line(i_g, 0, 0, mWidth, m_text, m_hAlignment, m_textColor);
	else
		WriteWordInRect(i_g, m_text, Rect(0, 0, mWidth, mHeight), PrimeText_Game::Typeface_FZCuYuan_28->Typeface(), PrimeText_Game::Color_Description_Brown, DS_ALIGN_CENTER, true);
	Widget::DrawAll(i_flags, i_g);
}

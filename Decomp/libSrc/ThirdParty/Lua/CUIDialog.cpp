//
//  CUIDialog.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "LuaCUIDialog.h"
#include "LuaEngine/CLuaEngine.h"
#include "UIEditor/UITabControl.h"
#include "LawnApp.h"

using namespace Lua;
using namespace Sexy;

std::map<std::string, CUIDialog*> CUIDialog::s_mapDlgs;

/////////////// Lifecycle ///////////////

CUIDialog::CUIDialog(const char* i_name, WidgetContainer* i_parent) : m_handler(0), m_eventMask(1), m_closePending(false), m_drawing(false), m_parent(NULL)
{
	m_handler = 0;
	m_name = i_name;
	m_eventMask = 1;
	m_parent = i_parent;
	SetDialog(i_name, this);
}

CUIDialog::~CUIDialog()
{
	std::map<std::string, CUIDialog*>::iterator it = s_mapDlgs.find(m_name);
	if (it != s_mapDlgs.end() && (*it).second == this)
		(*it).second = NULL;
	m_handler = 0;
}

CUIDialog* CUIDialog::Create(const char* i_name, WidgetContainer* i_parent)
{
	return new CUIDialog(i_name, i_parent);
}

CUIDialog* CUIDialog::GetDialog(const char* i_name)
{
	if (!i_name)
		return NULL;
	std::map<std::string, CUIDialog*>::iterator it = s_mapDlgs.find(i_name);
	if (it == s_mapDlgs.end())
		return NULL;
	return (*it).second;
}

void CUIDialog::SetDialog(const char* i_name, CUIDialog* i_dialog)
{
	if (i_name)
		s_mapDlgs[i_name] = i_dialog;
}

bool CUIDialog::OnCreate()
{
	m_drawing = false;
	m_closePending = false;
	if (!m_parent)
		return Dialog::OnCreate();

	if (!CreateFromLayout())
		return false;
	m_parent->AddWidget(this);
	return true;
}

void CUIDialog::OnClose()
{
	if (m_drawing)
	{
		m_closePending = true;
		return;
	}
	if (!m_parent)
	{
		Dialog::OnClose();
		return;
	}
	if (m_parent->HasWidget(this))
	{
		m_parent->RemoveWidget(this);
		gLawnApp->SafeDeleteWidget(this);
	}
	m_bDeleted = true;
}

std::string CUIDialog::GetLayoutName()
{
	return m_name;
}

/////////////// Lua ///////////////

void CUIDialog::ShowDialog()
{
	OnCreate();
}

void CUIDialog::CloseDialog()
{
	m_handler = 0;
	OnClose();
}

void CUIDialog::AddListener(const std::string& i_widgetName, int i_type)
{
	if (i_type == 1)
	{
		UITabControl* tabControl = GetWidget<UITabControl>(i_widgetName);
		if (tabControl)
			tabControl->SetListener(this);
	}
}

void CUIDialog::RegisterHandler(int i_handler, int i_eventMask)
{
	m_handler = i_handler;
	m_eventMask = i_eventMask;
}

void CUIDialog::ModifyEventMask(int i_add, int i_remove)
{
	m_eventMask = (m_eventMask | i_add) & ~i_remove;
}

/////////////// Events ///////////////

void CUIDialog::Update()
{
	if (m_bDeleted)
		return;

	if (m_closePending && !m_drawing)
	{
		m_closePending = false;
		OnClose();
		return;
	}
	if (m_handler && (m_eventMask & 16))
		gLuaEngine->ExecuteListener(m_handler, "Update", 0);
	Widget::Update();
}

void CUIDialog::Draw(Graphics* i_g)
{
	if (m_bDeleted)
		return;

	m_drawing = true;
	if (m_handler && (m_eventMask & 4))
		gLuaEngine->ExecuteListener(m_handler, "PreDraw", 0);
	Dialog::Draw(i_g);
	m_drawing = false;
}

void CUIDialog::ButtonPress(int i_id)
{
	if (m_handler && (m_eventMask & 1))
		gLuaEngine->ExecuteListener(m_handler, "ButtonPress", i_id);
}

void CUIDialog::ButtonDepress(int i_id)
{
	if (m_handler && (m_eventMask & 1))
		gLuaEngine->ExecuteListener(m_handler, "ButtonDepress", i_id);
}

void CUIDialog::TabSelectionChanged(int i_tabID)
{
	if (m_handler && (m_eventMask & 8))
		gLuaEngine->ExecuteListener(m_handler, "TabSelectionChanged", i_tabID);
}

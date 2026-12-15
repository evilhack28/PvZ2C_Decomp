//
//  WorldMap_LuaButtonsDelegate.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "LawnApp.h"
#include "LuaEngine/CLuaEngine.h"
#include "ReflectionBuilder.h"
#include "WorldMap_LuaButtonsDelegate.h"

WidgetContainer* WorldMap_LuaButtonsDelegate::s_pBtnContainer = NULL;

static Sexy::Widget* gTouchedWidget;
static Sexy::Touch gDownTouch;
static Sexy::Touch gLastTouch;

static Sexy::Widget* GetWidgetAt(int x, int y)
{
	WidgetContainer* container = WorldMap_LuaButtonsDelegate::GetBtnContainer();
	if (container)
	{
		bool found = false;
		Sexy::Widget* widget = container->GetWidgetAtHelper(x, y, gLawnApp->mWidgetManager->GetWidgetFlags(), &found, NULL, NULL);
		if (found)
			return widget;
	}
	return NULL;
}

static Sexy::Touch CreateTouch(int x, int y, Sexy::Widget* i_widget)
{
	Sexy::Touch touch(gLastTouch);
	touch.location.mX = x;
	touch.location.mY = y;
	touch.ident = 1;
	if (i_widget)
	{
		Sexy::Point pos = i_widget->GetAbsPos();
		touch.location.mX -= pos.mX;
		touch.location.mY -= pos.mY;
	}
	return touch;
}

/////////////// Lifecycle ///////////////

WorldMap_LuaButtonsDelegate::WorldMap_LuaButtonsDelegate()
{
	gMessageRouter->Subscribe(Message::WorldMapWorldLoaded, Sexy::MakeDelegate(*this, &WorldMap_LuaButtonsDelegate::onWorldLoaded));
	Sexy::LazySingleton<Lua::CLuaEngine>::GetInstance().ExecuteTableFunction("luaApp", "CreateWorldMapBtns");
}

WorldMap_LuaButtonsDelegate::~WorldMap_LuaButtonsDelegate()
{
	NotifyLuaImpl("onDestroy", 0);
	gMessageRouter->Unsubscribe(this);
	if (s_pBtnContainer)
		s_pBtnContainer->RemoveAllWidgets(true, true);
}

WidgetContainer* WorldMap_LuaButtonsDelegate::GetBtnContainer()
{
	if (!s_pBtnContainer)
	{
		s_pBtnContainer = new WidgetContainer();
		s_pBtnContainer->mClip = false;
		s_pBtnContainer->mWidgetManager = gLawnApp->mWidgetManager;
	}
	return s_pBtnContainer;
}

void WorldMap_LuaButtonsDelegate::CheckActivated()
{
	NotifyLuaImpl("CheckActivated", 0);
}

void WorldMap_LuaButtonsDelegate::onWorldLoaded()
{
	NotifyLuaImpl("onWorldLoaded", 0);
}

void WorldMap_LuaButtonsDelegate::onVisibleStateChange(bool i_visible)
{
	NotifyLuaImpl("onDelegateVisibleChange", i_visible);
}

void WorldMap_LuaButtonsDelegate::onClickableStateChanged()
{
	NotifyLuaImpl("onDelegateClickableChanged", IsClickable());
}

/////////////// Drawing ///////////////

void WorldMap_LuaButtonsDelegate::Draw(Graphics* i_g)
{
	if (s_pBtnContainer)
	{
		GraphicsAutoState autoState(i_g);
		ModalFlags flags;
		gLawnApp->mWidgetManager->InitModalFlags(&flags);
		s_pBtnContainer->DrawAll(&flags, i_g);
	}
}

void WorldMap_LuaButtonsDelegate::onUpdate()
{
	if (s_pBtnContainer)
	{
		ModalFlags flags;
		gLawnApp->mWidgetManager->InitModalFlags(&flags);
		s_pBtnContainer->UpdateAll(&flags);
	}
}

/////////////// Input ///////////////

bool WorldMap_LuaButtonsDelegate::IsMouseOver(const int i_mouseX, const int i_mouseY)
{
	return GetWidgetAt(i_mouseX, i_mouseY) != NULL;
}

void WorldMap_LuaButtonsDelegate::OnMouseMove(const int i_mouseX, const int i_mouseY)
{
	Sexy::Widget* widget = GetWidgetAt(i_mouseX, i_mouseY);
	if (widget)
		widget->TouchMoved(CreateTouch(i_mouseX, i_mouseY, widget));
}

void WorldMap_LuaButtonsDelegate::OnMouseDown(const int i_mouseX, const int i_mouseY)
{
	Sexy::Widget* widget = GetWidgetAt(i_mouseX, i_mouseY);
	if (widget)
	{
		widget->TouchBegan(CreateTouch(i_mouseX, i_mouseY, widget));
		gTouchedWidget = widget;
		gDownTouch = CreateTouch(i_mouseX, i_mouseY, NULL);
	}
}

void WorldMap_LuaButtonsDelegate::OnMouseUp(const int i_mouseX, const int i_mouseY)
{
}

void WorldMap_LuaButtonsDelegate::TouchBegan(const Sexy::Touch& i_touch, int x, int y)
{
	gLastTouch = i_touch;
}

void WorldMap_LuaButtonsDelegate::TouchMoved(const Sexy::Touch& i_touch, int x, int y)
{
	gLastTouch = i_touch;
}

void WorldMap_LuaButtonsDelegate::TouchEnded(const Sexy::Touch& i_touch, int x, int y)
{
	gLastTouch = i_touch;

	int touchX = x + i_touch.location.mX;
	int touchY = y + i_touch.location.mY;
	Sexy::Widget* widget = GetWidgetAt(touchX, touchY);
	if (widget)
		widget->TouchEnded(CreateTouch(touchX, touchY, widget));

	if (widget != gTouchedWidget && gTouchedWidget)
		TouchesCanceled();
}

void WorldMap_LuaButtonsDelegate::TouchesCanceled()
{
	if (gTouchedWidget)
	{
		Sexy::Widget* widget = GetWidgetAt(gDownTouch.location.mX, gDownTouch.location.mY);
		if (widget)
			widget->TouchesCanceled();
		gTouchedWidget = NULL;
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(WorldMap_LuaButtonsDelegate);

void WorldMap_LuaButtonsDelegate::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(WorldMap_LuaButtonsDelegate);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(UIWidget);

	REFLECTION_CLASSBUILDER_END(WorldMap_LuaButtonsDelegate);
}

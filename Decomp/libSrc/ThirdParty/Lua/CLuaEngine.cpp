//
//  CLuaEngine.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-25.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/drivers/app/android/JavaInterface.h"

#include "LuaEngine/CLuaEngine.h"
#include "LuaEngine/LMMessageRouter.h"
#include "LuaEngine/LuaUpdater.h"
#include "PvZ/PVZVersionNetwork.h"
#include "LuaEngine/tolua++.h"
#include "LawnApp.h"

using namespace Lua;

/////////////// Lifecycle ///////////////

CLuaEngine::CLuaEngine() : m_luaState(NULL), m_needReload(false), m_needReUpdate(false), m_updateState(0)
{
	m_luaState = luaL_newstate();
	luaL_openlibs(m_luaState);
	tolua_pvz2_Android_open(m_luaState);
	toluafix_open(m_luaState);
	AddLuaLoader(popcap_lua_loader);
	m_disableRun = true;
	gLuaEngine = this;
}

CLuaEngine::~CLuaEngine()
{
	lua_close(m_luaState);
	gLawnApp->DeleteGroup("InitLua");
}

bool CLuaEngine::Init()
{
	return true;
}

void CLuaEngine::Destroy()
{
}

void CLuaEngine::Update()
{
}

/////////////// Accessors ///////////////

std::string CLuaEngine::GetDataFolderPath()
{
	return GetFolder(Sexy::IFileDriver::PathType_SaveData);
}

std::string CLuaEngine::GetScriptDebugFolderPath() const
{
	std::string path;
	std::string externalDir = Android::Resources::GetExternalFilesDirectory(NULL);
	path = externalDir;
	return path + "lua_debug/";
}

Sexy::ScrollWidgetListener* CLuaEngine::GetScrollWidgetListener()
{
	return this;
}

void CLuaEngine::ReloadScripts()
{
	m_needReload = true;
}

void CLuaEngine::EnableRun(bool i_enable)
{
	m_disableRun = !i_enable;
}

bool CLuaEngine::IsGameRunning()
{
	return m_updateState == 4;
}

bool CLuaEngine::CheckUpdate()
{
	m_updateState = 3;
	return true;
}

bool CLuaEngine::DoReUpdate()
{
	return CheckUpdate();
}

void CLuaEngine::ReUpdate()
{
	m_needReUpdate = true;
}

void CLuaEngine::OnUpdateFinish()
{
	if (m_updateState == 2)
		m_updateState = 3;
}

/////////////// Scripts ///////////////

int CLuaEngine::LoadBuffer(lua_State* L, const char* i_buffer, int i_size, const char* i_name)
{
	return luaL_loadbuffer(L, i_buffer, i_size, i_name);
}

void CLuaEngine::AddLuaLoader(lua_CFunction i_func)
{
	if (!i_func)
		return;

	lua_getglobal(m_luaState, "package");
	lua_getfield(m_luaState, -1, "loaders");
	lua_pushcfunction(m_luaState, i_func);
	for (int i = lua_objlen(m_luaState, -2) + 1; i > 2; --i)
	{
		lua_rawgeti(m_luaState, -2, i - 1);
		lua_rawseti(m_luaState, -3, i);
	}
	lua_rawseti(m_luaState, -2, 2);
	lua_setfield(m_luaState, -2, "loaders");
	lua_pop(m_luaState, 1);
}

bool CLuaEngine::ExecuteTableFunction(const char* i_tableName, const char* i_funcName)
{
	if (m_disableRun)
		return false;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, i_tableName);
	if (!lua_istable(m_luaState, -1))
		return false;

	lua_getfield(m_luaState, -1, i_funcName);
	if (!lua_isfunction(m_luaState, -1))
		return false;

	lua_getglobal(m_luaState, i_tableName);
	if (popcap_lua_xpcall(m_luaState, 1, 0, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return false;
	}
	return true;
}

void CLuaEngine::AddSearchPath(const char* i_path)
{
	lua_getglobal(m_luaState, "package");
	lua_getfield(m_luaState, -1, "path");
	const char* curPath = lua_tostring(m_luaState, -1);
	lua_pushfstring(m_luaState, "%s?.lua;%s", i_path, curPath);
	lua_setfield(m_luaState, -3, "path");
	lua_pop(m_luaState, 2);
}

bool CLuaEngine::ExecuteFile(const char* i_fileName)
{
	if (m_disableRun)
		return true;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	std::string fileName(i_fileName);
	std::string code = Sexy::StrFormat(" require \"%s\"", fileName.c_str());
	luaL_loadstring(m_luaState, code.c_str());
	if (popcap_lua_xpcall(m_luaState, 0, 1, 0) != 0)
	{
		std::string error = lua_tostring(m_luaState, -1);
		return false;
	}
	return true;
}

bool CLuaEngine::OnFileDownload(const char* i_fileName)
{
	if (m_disableRun)
		return false;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, "OnFileCompleted");
	if (!lua_isfunction(m_luaState, -1))
		return false;

	tolua_pushstring(m_luaState, i_fileName);
	if (popcap_lua_xpcall(m_luaState, 1, 0, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return false;
	}
	return true;
}

void CLuaEngine::ExecuteListener(int i_handler, std::string i_msg, int i_value)
{
	if (m_disableRun)
		return;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	toluafix_get_function_by_refid(m_luaState, i_handler);
	if (!lua_isfunction(m_luaState, -1))
	{
		lua_pop(m_luaState, 1);
		return;
	}
	lua_pushstring(m_luaState, i_msg.c_str());
	lua_pushinteger(m_luaState, i_value);
	if (popcap_lua_xpcall(m_luaState, 2, 0, 0) != 0)
		lua_tostring(m_luaState, -1);
}

bool CLuaEngine::OnWorldMapUIMsg(std::string i_msg, int i_x, int i_y)
{
	if (m_disableRun)
		return false;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, "OnWorldMapUIMsg");
	if (!lua_isfunction(m_luaState, -1))
		return false;

	tolua_pushstring(m_luaState, i_msg.c_str());
	if (popcap_lua_xpcall(m_luaState, 1, 1, 0) != 0)
		lua_tostring(m_luaState, -1);
	if (lua_isboolean(m_luaState, -1))
		return lua_toboolean(m_luaState, -1);
	return false;
}

bool CLuaEngine::OnNetworkMsg(std::string i_msgId, NetWorkMsg& i_msg)
{
	if (m_disableRun)
		return false;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, "OnNetworkMsg");
	if (!lua_isfunction(m_luaState, -1))
		return false;

	tolua_pushstring(m_luaState, i_msgId.c_str());
	tolua_pushusertype(m_luaState, &i_msg, "_NetWorkMsg");
	if (popcap_lua_xpcall(m_luaState, 2, 1, 0) != 0)
		lua_tostring(m_luaState, -1);
	if (lua_isboolean(m_luaState, -1))
		return lua_toboolean(m_luaState, -1);
	return false;
}

bool CLuaEngine::ProcessWorldMapTouchEvent(const char* i_funcName, int i_x, int i_y, unsigned char i_touchType)
{
	if (m_disableRun)
		return false;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, "luaApp");
	if (!lua_istable(m_luaState, -1))
		return false;

	lua_getfield(m_luaState, -1, i_funcName);
	if (!lua_isfunction(m_luaState, -1))
		return false;

	lua_getglobal(m_luaState, "luaApp");
	tolua_pushnumber(m_luaState, i_x);
	tolua_pushnumber(m_luaState, i_y);
	tolua_pushnumber(m_luaState, i_touchType);
	if (popcap_lua_xpcall(m_luaState, 4, 1, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return false;
	}
	if (lua_isboolean(m_luaState, -1))
		return lua_toboolean(m_luaState, -1);
	return false;
}

Sexy::Widget* CLuaEngine::CreateLuaUI(const char* i_tableName, const char* i_funcName)
{
	if (m_disableRun)
		return NULL;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, i_tableName);
	if (!lua_istable(m_luaState, -1))
		return NULL;

	lua_getfield(m_luaState, -1, i_funcName);
	if (!lua_isfunction(m_luaState, -1))
		return NULL;

	if (popcap_lua_xpcall(m_luaState, 0, 1, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return NULL;
	}
	if (!lua_isuserdata(m_luaState, -1))
		return NULL;
	return (Sexy::Widget*)tolua_touserdata(m_luaState, -1, NULL);
}

Sexy::Widget* CLuaEngine::CreateWorldMap(const char* i_tableName, const char* i_funcName)
{
	if (m_disableRun)
		return NULL;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, i_tableName);
	if (!lua_istable(m_luaState, -1))
		return NULL;

	lua_getfield(m_luaState, -1, i_funcName);
	if (!lua_isfunction(m_luaState, -1))
		return NULL;

	if (popcap_lua_xpcall(m_luaState, 0, 1, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return NULL;
	}
	if (!lua_isuserdata(m_luaState, -1))
		return NULL;
	return (Sexy::Widget*)tolua_touserdata(m_luaState, -1, NULL);
}

void CLuaEngine::DidFinishPrepair()
{
	LMMessageRouter::GetInstance()->Init();
	gLawnApp->LoadGroup("LUA_Scripts_Src");
	CLuaEngine::GetInstance().EnableRun(true);
	CLuaEngine::GetInstance().ExecuteFile("main.lua");
	uint32 locSet = gLawnApp->mResourceManager->mCurLocSet;
	gLawnApp->mResourceManager->mCurLocSet = 0;
	gLawnApp->AddLocalizedLawnStringFile("properties/LawnStringsLUA.txt");
	gLawnApp->mResourceManager->mCurLocSet = locSet;
}

void CLuaEngine::LoadDLCRSB()
{
	std::string dlcVersion = LuaUpdater::GetInst()->GetDLCVersion();
	if (dlcVersion == "")
		return;

	int appVersion = PVZVersionNetworkManager::GetVersionToInt(Sexy::StrFormat("%d", Android::Info::SysGetProductVersionCode()));
	if (appVersion < PVZVersionNetworkManager::GetVersionToInt(dlcVersion))
	{
		std::string rsbPath = LuaUpdater::GetInst()->GetSavePath() + "update/rsb/" + "DLCUpdate.rsb";
		if (gSexyAppBase->FileExists(rsbPath))
			gLawnApp->mResourceManager->AddRsb(LuaUpdater::GetInst()->GetSavePath() + "update/rsb/", "DLCUpdate.rsb", "properties\\resourcesDLCUpdate.rton");
	}
}

bool CLuaEngine::ExecuteGlobalFunction(const char* i_funcName)
{
	if (m_disableRun)
		return false;

	int top = lua_gettop(m_luaState);
	StackClean clean(m_luaState, top);
	lua_getglobal(m_luaState, i_funcName);
	if (!lua_isfunction(m_luaState, -1))
		return false;

	if (popcap_lua_xpcall(m_luaState, 1, 0, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return false;
	}
	return true;
}

int CLuaEngine::ExecuteByHandler(int i_handler, int i_numArgs)
{
	toluafix_get_function_by_refid(m_luaState, i_handler);
	if (!lua_isfunction(m_luaState, -1))
	{
		lua_pop(m_luaState, 1);
		return 0;
	}
	if (i_numArgs > 0)
		lua_insert(m_luaState, -(i_numArgs + 1));
	if (popcap_lua_xpcall(m_luaState, i_numArgs, 0, 0) != 0)
	{
		lua_tostring(m_luaState, -1);
		return 0;
	}
	return 1;
}

void CLuaEngine::RemoveScriptHandler(int i_handler)
{
	toluafix_remove_function_by_refid(m_luaState, i_handler);
}

void CLuaEngine::Initialize()
{
}

void CLuaEngine::ScrollTargetReached(Sexy::ScrollWidget* scrollWidget)
{
}

void CLuaEngine::ScrollTargetInterrupted(Sexy::ScrollWidget* scrollWidget)
{
}

std::string CLuaEngine::GetDefineId()
{
	return "CLuaEngine";
}

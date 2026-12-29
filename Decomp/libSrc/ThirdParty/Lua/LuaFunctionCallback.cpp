//
//  LuaFunctionCallback.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"

#include "LuaEngine/LuaFunctionCallback.h"
#include "LuaEngine/CLuaEngine.h"
#include "LuaEngine/tolua++.h"

using namespace Lua;

/////////////// Lifecycle ///////////////

LuaFunctionCallback::~LuaFunctionCallback()
{
	if (m_state || m_threadState)
		End();
}

LuaFunctionCallback& LuaFunctionCallback::Begin()
{
	return Begin(gLuaEngine->m_luaState, gLuaEngine->m_luaState);
}

LuaFunctionCallback& LuaFunctionCallback::Begin(lua_State* i_state, lua_State* i_threadState)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		m_state = i_state;
		m_top = toluafix_gettop(i_state);
		m_threadState = i_threadState;
		m_numParams = 0;
	}
	return *this;
}

void LuaFunctionCallback::End()
{
	if (CLuaEngine::GetInstance().IsDisableRun())
		return;

	if (m_numResults > 0)
		lua_pop(m_threadState, m_numResults);
	lua_settop(m_state, m_top);
	m_state = NULL;
	m_threadState = NULL;
	m_top = 0;
	m_numParams = 0;
}

/////////////// Params ///////////////

LuaFunctionCallback& LuaFunctionCallback::PushParamInt(long i_value)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		lua_pushinteger(m_threadState, i_value);
		++m_numParams;
	}
	return *this;
}

LuaFunctionCallback& LuaFunctionCallback::PushParamBool(long i_value)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		tolua_pushboolean(m_threadState, i_value);
		++m_numParams;
	}
	return *this;
}

LuaFunctionCallback& LuaFunctionCallback::PushParamNumber(double i_value)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		tolua_pushnumber(m_threadState, i_value);
		++m_numParams;
	}
	return *this;
}

LuaFunctionCallback& LuaFunctionCallback::PushParamCString(const char* i_value)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		tolua_pushstring(m_threadState, i_value);
		++m_numParams;
	}
	return *this;
}

LuaFunctionCallback& LuaFunctionCallback::PushParamStdString(const std::string& i_value)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		tolua_pushstring(m_threadState, i_value.c_str());
		++m_numParams;
	}
	return *this;
}

LuaFunctionCallback& LuaFunctionCallback::PushParamUserTypePtr(const void* i_value, const char* i_type)
{
	if (!CLuaEngine::GetInstance().IsDisableRun())
	{
		tolua_pushusertype(m_threadState, (void*)i_value, i_type);
		++m_numParams;
	}
	return *this;
}


/////////////// Execute ///////////////

LuaFunctionCallback& LuaFunctionCallback::Execute(int i_handler, int i_numResults, bool* o_success)
{
	if (CLuaEngine::GetInstance().IsDisableRun() || !m_threadState)
	{
		if (o_success)
			*o_success = false;
		return *this;
	}

	toluafix_get_function_by_refid(m_threadState, i_handler);
	if (!lua_isfunction(m_threadState, -1))
	{
		lua_pop(m_threadState, 1);
		if (o_success)
			*o_success = false;
		return *this;
	}

	if (m_numParams > 0)
		lua_insert(m_threadState, -(m_numParams + 1));
	if (i_numResults < 0 || i_numResults > 10)
		m_numResults = 0;
	else
		m_numResults = i_numResults;
	if (popcap_lua_xpcall(m_threadState, m_numParams, m_numResults, 0) != 0)
	{
		lua_tostring(m_threadState, -1);
		if (o_success)
			*o_success = false;
		return *this;
	}
	if (o_success)
		*o_success = true;
	return *this;
}

LuaFunctionCallback& LuaFunctionCallback::Execute(const std::string& i_funcName, int i_numResults, bool* o_success)
{
	if (CLuaEngine::GetInstance().IsDisableRun() || !m_threadState)
	{
		if (o_success)
			*o_success = false;
		return *this;
	}

	std::string funcName;
	std::string tableName;
	size_t pos = i_funcName.find(':');
	if (pos != std::string::npos)
	{
		tableName = i_funcName.substr(0, pos);
		funcName = i_funcName.substr(pos + 1);
	}
	else
	{
		funcName = i_funcName;
	}

	if (!tableName.empty())
	{
		lua_getglobal(m_threadState, tableName.c_str());
		lua_getfield(m_threadState, -1, funcName.c_str());
		lua_pushvalue(m_threadState, -2);
		lua_remove(m_threadState, -3);
		lua_insert(m_threadState, -(m_numParams + 2));
		++m_numParams;
	}
	else
	{
		lua_getglobal(m_threadState, funcName.c_str());
	}

	if (!lua_isfunction(m_threadState, -1))
	{
		Sexy::OutputDebugStrF("[LUA ERROR] function [%s] does not reference a lua function", i_funcName.c_str());
		lua_pop(m_threadState, 1);
		if (o_success)
			*o_success = false;
		return *this;
	}

	if (m_numParams > 0)
		lua_insert(m_threadState, -(m_numParams + 1));
	if (i_numResults < 0 || i_numResults > 10)
		m_numResults = 0;
	else
		m_numResults = i_numResults;
	if (popcap_lua_xpcall(m_threadState, m_numParams, m_numResults, 0) != 0)
	{
		lua_tostring(m_threadState, -1);
		if (o_success)
			*o_success = false;
		return *this;
	}
	if (o_success)
		*o_success = true;
	return *this;
}

/////////////// Results ///////////////

int LuaFunctionCallback::PopParamInt(int i_default)
{
	if (CLuaEngine::GetInstance().IsDisableRun() || m_numResults <= 0)
		return i_default;

	if (lua_isnumber(m_threadState, -1))
	{
		int value = lua_tonumber(m_threadState, -1);
		lua_pop(m_threadState, 1);
		--m_numResults;
		return value;
	}
	Sexy::OutputDebugStrF("[LUA ERROR] return value is not int type");
	return i_default;
}

bool LuaFunctionCallback::PopParamBool(bool i_default)
{
	if (CLuaEngine::GetInstance().IsDisableRun() || m_numResults <= 0)
		return i_default;

	if (lua_isboolean(m_threadState, -1))
	{
		int value = lua_toboolean(m_threadState, -1);
		lua_pop(m_threadState, 1);
		--m_numResults;
		return value;
	}
	Sexy::OutputDebugStrF("[LUA ERROR] return value is not bool type");
	return i_default;
}

float LuaFunctionCallback::PopParamNumber(float i_default)
{
	if (CLuaEngine::GetInstance().IsDisableRun() || m_numResults <= 0)
		return i_default;

	if (lua_isnumber(m_threadState, -1))
	{
		float value = lua_tonumber(m_threadState, -1);
		lua_pop(m_threadState, 1);
		--m_numResults;
		return value;
	}
	Sexy::OutputDebugStrF("[LUA ERROR] return value is not number type");
	return i_default;
}

std::string LuaFunctionCallback::PopParamStdString(const std::string& i_default)
{
	if (CLuaEngine::GetInstance().IsDisableRun() || m_numResults <= 0)
		return "";

	if (!lua_isstring(m_threadState, -1))
	{
		Sexy::OutputDebugStrF("[LUA ERROR] return value is not string type");
		return "";
	}
	const char* value = lua_tostring(m_threadState, -1);
	lua_pop(m_threadState, 1);
	--m_numResults;
	return value ? value : "";
}

void* LuaFunctionCallback::PopParamUserTypePtr()
{
	void* value = NULL;
	if (!CLuaEngine::GetInstance().IsDisableRun() && m_numResults > 0)
	{
		if (lua_isuserdata(m_threadState, -1))
		{
			value = tolua_touserdata(m_threadState, -1, NULL);
			lua_pop(m_threadState, 1);
			--m_numResults;
		}
		else
		{
			Sexy::OutputDebugStrF("[LUA ERROR] return value is not userdata type");
		}
	}
	return value;
}

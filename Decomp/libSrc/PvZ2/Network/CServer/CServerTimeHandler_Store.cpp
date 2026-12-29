//
//  CServerTimeHandler_Store.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LawnApp.h"
#include "ServerTimeHandler.h"

/////////////// Lifecycle ///////////////

CServerTimeHandler_Store::CServerTimeHandler_Store(const std::string& strFocusCategory)
	: m_strFocusCategory(strFocusCategory)
{
}

CServerTimeHandler_Store::~CServerTimeHandler_Store()
{
}

/////////////// Server time ///////////////

void CServerTimeHandler_Store::OnServerTimeGet(bool bRet, long serverTime)
{
	gLawnApp->ShowStoreUINow(m_strFocusCategory);
}

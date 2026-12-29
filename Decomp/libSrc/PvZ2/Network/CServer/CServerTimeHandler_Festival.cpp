//
//  CServerTimeHandler_Festival.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-10.
//

#include "SexyAppFramework/Common.h"

#include "LawnApp.h"
#include "PVZ2UIDialog.h"
#include "ServerTimeHandler.h"

/////////////// Lifecycle ///////////////

CServerTimeHandler_Festival::CServerTimeHandler_Festival(int iIndex)
	: m_iIndex(iIndex)
{
}

CServerTimeHandler_Festival::~CServerTimeHandler_Festival()
{
}

/////////////// Server time ///////////////

void CServerTimeHandler_Festival::OnServerTimeGet(bool bRet, long serverTime)
{
	if (bRet)
	{
		gLawnApp->ShowFestivalEntranceUINow((FestivalGameMode)m_iIndex);
	}
	else
	{
		PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(L"[DAILY_REWARD_ERROR_TITLE]", L"[NET_WORK_FAILD]");
		dialog->AddButton(L"[DIALOG_STRING_OK]", Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
	}
}

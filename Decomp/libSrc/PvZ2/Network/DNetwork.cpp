//
//  DNetwork.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "DNodeWidget.h"
#include "GameEventMgr.h"
#include "DTimer.h"
#include "LawnApp.h"
#include "PVZ2UIDialog.h"
#include "NetworkMgr.h"
#include "NetworkMsgProcess.h"

namespace Message {
void ServerMsgError(const std::string&);
}

/////////////// Lifecycle ///////////////

DNetwork::DNetwork()
{
	gMessageRouter->Subscribe(&Message::ServerMsgError, Sexy::MakeDelegate(*this, &DNetwork::onServerMsgError));
}

DNetwork::~DNetwork()
{
	gMessageRouter->Unsubscribe(this);
}

/////////////// Logic ///////////////

void DNetwork::onServerMsgError(const std::string& i_reqID)
{
	flush(i_reqID);
}

void DNetwork::flush(const std::string& msgId)
{
	if (m_reconnectInfos.find(msgId) != m_reconnectInfos.end())
		m_reconnectInfos[msgId] = 0;
}

void DNetwork::removeRequestMsg(const std::string& msgId)
{
	INetworkMsgProcess* process = NetworkMgr::Instance()->GetNewNetWorkProcess();
	if (process)
		process->removeRequestMsg(msgId);
}

bool DNetwork::requestNetworkMsg(const std::string& msgId, std::map<std::string, std::string>& params, float timeout, const std::function<void(const std::string&)>& response, bool wait, bool requestPid)
{
	INetworkMsgProcess* process = NetworkMgr::Instance()->GetNewNetWorkProcess();
	if (!process)
		return false;
	process->requestMsg(msgId, params, response, wait, requestPid);
	DTimerManager::getInstane()->addTimer(msgId, [msgId, this, params, response, wait, requestPid, timeout](float) {
		INetworkMsgProcess* process = NetworkMgr::Instance()->GetNewNetWorkProcess();
		if (process)
			process->removeRequestMsg(msgId);
		if (m_reconnectInfos.find(msgId) != m_reconnectInfos.end() && m_reconnectInfos[msgId] > 0)
		{
			m_reconnectInfos[msgId]--;
			std::map<std::string, std::string> p = params;
			requestNetworkMsg(msgId, p, timeout, response, wait, requestPid);
		}
	}, timeout);
	return true;
}

bool DNetwork::requestMsg(const std::string& msgId, std::map<std::string, std::string>& params, float timeout, const std::function<void(const std::string&)>& response, bool wait, bool requestPid, const std::string& i_hint, int i_reconnectTimes)
{
	bool result = gLawnApp->IsConnected();
	if (result)
	{
		if (gLawnApp->IsServiceAvailable(Service_Reconnect))
			if (i_reconnectTimes > 0)
				m_reconnectInfos[msgId] = i_reconnectTimes;
		result = requestNetworkMsg(msgId, params, timeout, response, wait, requestPid);
	}
	else
		DTimerManager::getInstane()->addTimer("DNetwork_disconnect", [](float) {
			PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(SexyString(L"[NETWORK_NOT_CONNECTED_TITLE]"), SexyString(L"[NETWORK_NOT_CONNECTED_TEXT]"));
			dialog->AddButton(SexyString(L"[DIALOG_STRING_OK]"), Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
		}, 0.01f);
	return result;
}

//
//  CustomLevelDownloadMgr.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "CustomLevelDownloadMgr.h"
#include "CustomLevelMgr.h"
#include "LawnApp.h"
#include "ServerConfig.h"
#include "PVZDB.h"

/////////////// Lifecycle ///////////////

CustomLevelDownloadMgr::~CustomLevelDownloadMgr()
{
}

CustomLevelDownloadMgr::CustomLevelDownloadMgr()
{
    m_retriesLeft = 0;
    m_serverUrl = "";
    m_self = false;
    m_save = true;
}

/////////////// Logic ///////////////

void CustomLevelDownloadMgr::Fetch(int i_retries, const std::string& i_serverUrl, bool i_save, bool i_self)
{
    m_retriesLeft = i_retries;
    m_serverUrl = i_serverUrl;
    m_save = i_save;
    m_self = i_self;
    TryRequest();
}

void CustomLevelDownloadMgr::ServiceRequestCompleted(ImageLib::Image*&, const void* i_context)
{
}

void CustomLevelDownloadMgr::ServiceRequestCompleted(const Sexy::Buffer*, const void* i_context)
{
}

void CustomLevelDownloadMgr::ServiceRequestFailed(const Sexy::StructuredData*, const void* i_context)
{
    if (i_context == this)
    {
        RemoveNetConnectUI();
        TryRequest();
    }
}

void CustomLevelDownloadMgr::RemoveNetConnectUI()
{
    gLawnApp->KillNetConnectingUI();
}

void CustomLevelDownloadMgr::OnRequestFinished(std::string i_json)
{
    CustomLevelMgr::GetInstance().CreateNetworkLevelData(i_json, m_save, m_self);
}

void CustomLevelDownloadMgr::ServiceRequestCompleted(const Sexy::StructuredData* i_response, const void* i_context)
{
    if (i_context == this)
    {
        RemoveNetConnectUI();
        long statusCode = i_response->IntegerForPath("$.statusCode", -1);
        if (statusCode == -1 || statusCode == 200)
        {
            std::string response;
            response = i_response->StringForPath("$.response", "");
            OnRequestFinished(response);
        }
        else
        {
            ServiceRequestFailed(i_response, this);
        }
    }
}

void CustomLevelDownloadMgr::ShowNetConnectUI()
{
    gLawnApp->ShowNetConnectingUI(m_self ? "[NET_CONNECTING_FETCHING]" : "[NET_CONNECTING_DOWNLOAD]");
}

void CustomLevelDownloadMgr::TryRequest()
{
    if (m_serverUrl.empty() || m_retriesLeft < 0)
    {
        OnRequestFinished("");
        return;
    }

    Sexy::RtDbTable* table = PVZDB::GetInstance().GetTable(PVZDB::TABLE_SERVER_CONFIG);
    CustomLevelServerConfig* cfg = table->GetObjectForId(table->GetIdForAlias(Sexy::RtName(_S("CustomLevelServerConfig"))))->CastChecked<CustomLevelServerConfig>();
    std::string baseUrl = cfg->GetURL();
    if (baseUrl[baseUrl.size() - 1] != '/')
        baseUrl += "/";
    Sexy::StructuredData request;
    request.BeginObject();
    request.AddString("url", baseUrl + m_serverUrl);
    request.AddInteger("timeout", 10);
    request.EndObject();
    Sexy::NetworkServiceManager::DefaultNetworkServiceManager()->MakeRequest(&request, this, this);
    m_retriesLeft--;
    ShowNetConnectUI();
}

//
//  ServerConfigGetter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "ServerConfig.h"
#include "PVZDB.h"

/////////////// Accessors ///////////////

const std::string& ServerConfigGetter::IP()
{
	return getServerConfig()->ip;
}

const std::string& ServerConfigGetter::AppId()
{
	return getServerConfig()->fb_app_id;
}

const std::string& ServerConfigGetter::Permissions()
{
	return getServerConfig()->fb_permissions;
}

/////////////// Config ///////////////

ServerConfig* ServerConfigGetter::getServerConfig()
{
	Sexy::RtDbTable* table = PVZDB::GetInstance().GetTable(PVZDB::TABLE_SERVER_CONFIG);
	return table->GetObjectForId(table->GetIdForAlias(Sexy::RtName(_S("ServerConfig"))))->Cast<ServerConfig>();
}

//
//  ServerZombieID.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"

/////////////// Lifecycle ///////////////

ServerZombieID::ServerZombieID(int i_id)
{
	m_ID = 0;
	if (ZombieAlmanac::GetInstance().ContainsId(i_id))
	{
		m_ID = i_id;
	}
}

ServerZombieID::ServerZombieID(const std::string& i_name)
{
	m_ID = 0;
	if (ZombieAlmanac::GetInstance().ContainsName(i_name))
	{
		m_ID = ZombieAlmanac::GetInstance().GetIdForName(i_name);
	}
}

/////////////// Accessors ///////////////

int ServerZombieID::ToInt()
{
	return m_ID;
}

std::string ServerZombieID::ToString()
{
	if (m_ID > 0)
		return ZombieAlmanac::GetInstance().GetNameForId(m_ID);
	return "";
}

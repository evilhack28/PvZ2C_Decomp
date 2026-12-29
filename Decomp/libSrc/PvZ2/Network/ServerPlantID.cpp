//
//  ServerPlantID.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "NetworkData.h"
#include "NameMapper.h"

/////////////// Lifecycle ///////////////

ServerPlantID::ServerPlantID(int i_id)
{
	m_ID = 0;
	if (PlantNameMapper::IsIDValid(i_id))
	{
		std::string name = PlantNameMapper::GetInstance().GetNameForId(i_id);
		m_ID = PlantNameMapperServerID::GetInstance().GetIdForName(name);
	}
	else if (PlantNameMapperServerID::GetInstance().ContainsId(i_id))
	{
		m_ID = i_id;
	}
}

ServerPlantID::ServerPlantID(const std::string& i_name)
{
	m_ID = 0;
	if (PlantNameMapperServerID::GetInstance().ContainsName(i_name))
	{
		m_ID = PlantNameMapperServerID::GetInstance().GetIdForName(i_name);
	}
}

/////////////// Accessors ///////////////

int ServerPlantID::ToInt()
{
	return m_ID;
}

std::string ServerPlantID::ToString()
{
	if (m_ID > 0)
		return PlantNameMapperServerID::GetInstance().GetNameForId(m_ID);
	return "";
}

//
//  CustomLevelSettingManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "UICustomLevelSetting.h"
#include "ActivityManager.h"
#include "CustomLevelMgr.h"
#include "LawnApp.h"
#include "StringHelper.h"

/////////////// Lifecycle ///////////////

CustomLevelSettingManager::~CustomLevelSettingManager()
{
}

CustomLevelSettingManager::CustomLevelSettingManager()
    : m_relinkTimeStamp(0)
    , m_certificationState(0)
    , m_showAds(true)
    , m_showPlatform(true)
{
}

/////////////// Accessors ///////////////

int CustomLevelSettingManager::GetRelinkDays()
{
    long now = gLawnApp->GetRealServerTime();
    if (m_relinkTimeStamp < now)
        return -1;
    return (m_relinkTimeStamp - now) / 86400;
}

/////////////// Logic ///////////////

void CustomLevelSettingManager::SynizeData()
{
    CustomNetworkExtraData config;
    ActiveItem item = gActivityManager->GetActiveItem(Activity_CustomLevel);
    if (item.GetDataSerialized(config))
    {
        m_phoneNumber = config.PhoneNumber;
        m_relinkTimeStamp = StringHelper::ToInt(config.RelinkTimeStamp);
        m_certificationState = config.CertState;
        m_platformUrl = config.PlatformUrl;
        m_showAds = config.AdsSwitch != 0;
        m_showPlatform = config.PlatformSwitch != 0;
    }
}

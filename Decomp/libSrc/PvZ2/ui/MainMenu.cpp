//
//  MainMenu.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "MainMenu.h"
#include "LawnApp.h"
#include "ScaledApp.h"
#include "GameEventMgr.h"
#include "TGALogMgr.h"
#include "AudioMgr.h"
#include "TutorialMgr.h"
#include "gameNetWork/androidNetworkMsgProcess.h"
#include "SexyAppFramework/Crypt/SexyZlib.h"
#include "ConfigUpdateMgr.h"
#include "iosExtras.h"
#include "UIPrivacyDialog.h"
#include "GameCommon.h"
#include "StringHelper.h"
#include "ConfirmUrlButtonExtra.h"
#include "PrimeText_Game.h"
#include "IdentityMessages.h"
#include "OfflineBoard.h"
#include "AccountRemove.h"
#include "Social/Widgets/AccountBindDialog.h"
#include "SettingsDialog.h"
#include "PopAnimRig.h"
#include "NetworkItemMgr.h"
#include "NetworkProfileMgr.h"
#include "iCloud/ProfileSummaryComparer.h"
#include "LawnStringUpdater.h"
#include "NewPVPGame.h"
#include "CrazyNPCManager.h"
#include "TalkingGame/talking_game.h"
#include "SexyAppFramework/drivers/app/android/JavaInterface.h"
#include "MainMenu.h"
#include "MainMenu.h"

/////////////// Accessors ///////////////

float MainMenu::GetFirstDecompressTotalAmount()
{
	return 0.2f;
}

float MainMenu::GetSecondDecompressTotalAmount()
{
	return 0.8f;
}

void MainMenu::SetBindBtnEnable(bool show)
{
	if (m_bindUniqueIDButton)
		m_bindUniqueIDButton->SetVisible(show);
}

/////////////// Logic ///////////////

void MainMenu::gotoSystemSetting()
{
}

void MainMenu::TouchEnded(const Sexy::Touch& i_touch)
{
}

void MainMenu::onUploadFirstTimeFinish(bool i_success)
{
	 MainMenu::uploadLocalProfile();
}

void MainMenu::startGame()
{
	 MainMenu::tryStartGame();
}

void MainMenu::ScrollLeft()
{
	m_scrollingPaneWidget->ScrollLeft();
}

void MainMenu::onCloseNetworkErrorDialog()
{
	gLawnApp->KillPVZ2Dialog();
}

void MainMenu::reloadData()
{
	gMessageRouter->Post(Message::ForceReloadData);
}

void MainMenu::OnCheckMD5Failed()
{
	gLawnApp->KillPVZ2Dialog();
	Android::Device::ExitApp();
}

void MainMenu::checkOfflineNotice()
{
	LazySingleton<OfflineBoardMgr>::GetInstance().CheckForNotice();
	LazySingleton<LawnStringUpdater>::GetInstance().CheckForUpdates(1);
}

bool MainMenu::NeedCreateRedeemButton()
{
	return gLawnApp->GetPlatform() == 113;
}

void MainMenu::retryConnect()
{
	gLawnApp->KillPVZ2Dialog();
	m_hasWarningDialog = false;
}

void MainMenu::onUseLocalStorage()
{
	gLawnApp->KillPVZ2Dialog();
	startGame();
}

void MainMenu::onLoginComplete()
{
	gLawnApp->SetQiHooLogin(true);
	syncProfileSummaryWithServer();
}

void MainMenu::tryStartGame()
{
	if (NetworkItemMgr::GetInstance().HasNetworkCacheSyncComplete() || NetworkItemMgr::GetInstance().IsSyncComplete())
		NetworkProfileMgr::GetInstance().TrySync();
	else
		NetworkItemMgr::GetInstance().HandleSyncTask();
}

void MainMenu::closeDiffProfileSummary()
{
	if (m_profileSummaryComparer)
	{
		RemoveWidget(m_profileSummaryComparer);
		delete m_profileSummaryComparer;
		m_profileSummaryComparer = NULL;
	}
}

void MainMenu::onProfileListChanged()
{
	m_scrollingPaneWidget->Close();
	m_scrollingPaneWidget->SetDarkenLayer(false);
}

void MainMenu::updateBackgroundEffect()
{
	if (m_backgroundEffect)
		m_backgroundEffect->UpdateAnim(PVZ_T(), PVZ_Dt());
}

void MainMenu::createSettingsDialog()
{
	m_settingsDialog = new SettingsDialog();
	AddWidget(m_settingsDialog);
	gLawnApp->mWidgetManager->AddBaseModal(m_settingsDialog);
}

void MainMenu::CreateComplainDialog()
{
	m_pComplainDialog = new ComplainDialog();
	AddWidget(m_pComplainDialog);
	gLawnApp->mWidgetManager->AddBaseModal(m_pComplainDialog);
}

void MainMenu::CreateAgeTipDialog()
{
	m_ageTipDialog = new AgeTipDialog();
	AddWidget(m_ageTipDialog);
	gLawnApp->mWidgetManager->AddBaseModal(m_ageTipDialog);
}

void MainMenu::showDiffProfileSummary()
{
	if (!m_profileSummaryComparer)
	{
		m_profileSummaryComparer = new ProfileSummaryComparer(true);
		AddWidget(m_profileSummaryComparer);
	}
}

void MainMenu::createProfilesDialog()
{
	m_scrollingPaneWidget->SetDarkenLayer(true);
	m_scrollingPaneWidget->ScrollRight(new ProfilesDialog());
	BringToFront(m_scrollingPaneWidget);
}

void MainMenu::createAccountBindDialog()
{
	m_accountBindDialog = new AccountBindDialog();
	AddWidget(m_accountBindDialog);
	gLawnApp->mWidgetManager->AddBaseModal(m_accountBindDialog);
	m_accountBindDialog->Move((mWidth - m_accountBindDialog->mWidth) / 2, (mHeight - m_accountBindDialog->mHeight) / 2);
}

void MainMenu::onFinishCheckAccount(bool i_success)
{
	if (i_success)
	{
		if (m_settingsDialog && m_settingsDialog->mVisible)
		{
			RemoveWidget(m_settingsDialog);
			gLawnApp->mWidgetManager->RemoveBaseModal(m_settingsDialog);
			delete m_settingsDialog;
			m_settingsDialog = NULL;
		}
		continuePressStartGame();
	}
	else
	{
		AccountRemoveMgr::GetInstance().DisplayUI();
	}
}

void MainMenu::CreateWelcomeDialog(PlayerInfoPtr i_playerInfo)
{
	m_scrollingPaneWidget->ScrollRight(new EditProfileWidget(i_playerInfo));
	BringToFront(m_scrollingPaneWidget);
}

bool IsDDPP();

MainMenu::MainMenu()
{
	m_pComplainDialog = NULL;
	m_ageTipDialog = NULL;
	m_settingsDialog = NULL;
	m_accountBindDialog = NULL;
	m_changeNameButton = NULL;
	m_gameCenterButton = NULL;
	m_iFengFengButton = NULL;
	m_peripheryStoreButton = NULL;
	m_startedGame = false;
	m_loginingiCloud = false;
	m_startGameAfterSyncProfile = false;
	m_startGameButton = NULL;
	m_profileSummaryComparer = NULL;
	m_scrollingPaneWidget = NULL;
	m_bindUniqueIDButton = NULL;
	m_qihooLoginButton = NULL;
	m_redeemButton = NULL;
	m_waitingCD = PVZ_EOT();
	m_isNewUser = false;
	m_newUserLogin = false;
	m_hasWarningDialog = false;
	m_canCreateProfile = false;
	m_mainMenuClicked = false;
	m_areAllProfileValid = false;
	m_backgroundEffect = NULL;
	Resize(gLawnApp->mScreenBounds);
	gLawnApp->setCanDealProfile(false);
	if (IsDDPP() || gLawnApp->IsForbiddenPlatform())
		gMessageRouter->Post(&Message::Faiicck);
	m_needDecompressRsbs = false;
	m_totalRsbCount = 0;
	m_currentDecompressIndex = 0;
	m_currentLeftDuration = 0;
	m_backgrounImg = NULL;
	m_backgrounImgT = NULL;
	m_meterImg = NULL;
	m_fillImg = NULL;
	m_loaderImg = NULL;
	m_loadfillImg = NULL;
	m_loadBarProgress = 0;
	m_decompressBarProgress = 0;
	InitDecompressImage();
}

MainMenu::~MainMenu()
{
	if (m_accountBindDialog && !m_accountBindDialog->mVisible)
	{
		RemoveWidget(m_accountBindDialog);
		gLawnApp->mWidgetManager->RemoveBaseModal(m_accountBindDialog);
		delete m_accountBindDialog;
		m_accountBindDialog = NULL;
	}
	gMessageRouter->Unsubscribe(this);
	RemoveAllWidgets(true);
	ProfileMgr::GetInstance().setCanUploadProfileToiCloud(true);
	if (m_backgroundEffect)
	{
		delete m_backgroundEffect;
		m_backgroundEffect = NULL;
	}
}


void MainMenu::playBackgroundEffect()
{
	LawnApp* aApp = gLawnApp;
	bool aSpecial = aApp->IsUsingSpecialBackground();
	Sexy::ResourceManager* aManager = aApp->mResourceManager;
	Sexy::RtWeakPtr<Sexy::PopAnim> aPopAnim = aManager->GetResourceForStringIdT<Sexy::PopAnim>(aSpecial ? "POPANIM_EFFECTS_MAINMENU_BACKGROUND_SPECIAL" : "POPANIM_EFFECTS_MAINMENU_BACKGROUND", true);
	m_backgroundEffect = PopAnimRig::CreateRigOutsideTable(aPopAnim, PopAnimRig::StaticGetClass());
	m_backgroundEffect->PlayAndContinue("idle");
	std::string aScreenType = ::GetScreenType();
	if (aScreenType == "Large")
	{
		float aScale = m_backgroundEffect->GetDrawScale();
		m_backgroundEffect->SetDrawScale(aScale * 0.8f);
	}
}

void MainMenu::createWelcomeDialogIfNeeded()
{
	Sexy::OutputDebugStrF("ACLog - createWelcomeDialogIfNeeded, profiles num : %d", Sexy::LazySingleton<ProfileMgr>::GetInstance().GetNumProfiles());
	if (Sexy::LazySingleton<ProfileMgr>::GetInstance().GetNumProfiles() == 0)
	{
		CreateWelcomeDialog(NULL);
	}
	else
	{
		createMainButtons();
		PlayerInfo* aProfile = Sexy::LazySingleton<ProfileMgr>::GetInstance().GetCurrentProfile();
		if (aProfile != NULL && !aProfile->HasSyncDataWithServer())
			gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]");
	}
}

void MainMenu::onNetworkError(int erroId)
{
	if (!NetworkMgr::Instance()->GetNewNetWorkProcess()->IsLogined())
	{
		m_loginingiCloud = false;
		NetworkMgr::Instance()->GetNewNetWorkProcess()->SetICloudState(INetworkMsgProcess::INIT);
	}
	else if (gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]"))
		gLawnApp->CheckNetWorkWifiIssue();
}


void MainMenu::onPlayerInfoSyncFinish()
{
	m_startedGame = true;
	gMessageRouter->Post(&Message::StartButtonPressed);
	gMessageRouter->Post(&Message::GameStart);
	TGALogMgr::GetInstance().Log("10001", std::vector<std::string>());
	if (gLawnApp->GetIsNewUser())
		TGALogMgr::GetInstance().Log("10000", std::vector<std::string>());
	PlayerInfo* aProfile = ProfileUtils::Profile();
	aProfile->UpdateLoginCount();
	gGameStateMgr->WaitForNetworkLoad();
	aProfile->RefreshRechargeCurrency();
	gLawnApp->ResetDatas();
}

void MainMenu::ShowBindUniqueIDHint()
{
	int aWidth = UI_S(450);
	int aHeight = UI_S(220);
	PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(aWidth, aHeight);
	dialog->SetHeaderLabel(L"[BIND_UNIQUE_ID_TITLE]");
	dialog->SetFooterLabel(L"[BIND_UNIQUE_ID_HINT]");
	dialog->SetFooterAlign(DS_ALIGN_CENTER_VERTICAL_MIDDLE);
	dialog->SetFooterBottomPadding(UI_S(2));
	dialog->SetBackgroundDarken(true, 0.5f);
	dialog->AddButton(L"[OVERVIEW_CONFIRM]", Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
}

void MainMenu::ShowBindUniqueID()
{
	int aWidth;
	int aHeight;
	if (IsDeviceIPad())
	{
		aWidth = UI_S(600);
		aHeight = UI_S(320);
	}
	else
	{
		aWidth = UI_S(650);
		aHeight = UI_S(320);
	}
	PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(aWidth, aHeight);
	dialog->SetHeaderLabel(L"[BIND_UNIQUE_ID_TITLE]");
	dialog->SetFooterLabel(L"[BIND_UNIQUE_ID_DESC]");
	dialog->SetFooterAlign(DS_ALIGN_LEFT_VERTICAL_MIDDLE);
	dialog->SetFooterBottomPadding(UI_S(2));
	dialog->SetBackgroundDarken(true, 0.5f);
	dialog->AddButton(L"[OVERVIEW_CONFIRM]", Sexy::Delegate0(Sexy::MakeDelegate(*this, &MainMenu::RequesBindUniqueID)), PVZ2UIDialog::BUTTON_TYPE_GENERIC_PRIMARY);
}

void MainMenu::createPrivacyDialog()
{
	if (!UserPrefs::GetBool("AgreePravicy"))
		UISingletonDialog<UIPrivacyDialog>::ShowDialog();
}

void MainMenu::onSyncProfileToServer(bool i_success)
{
	if (!i_success)
		gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]");
}

void MainMenu::onSyncPlayerInfoFinish(bool i_success)
{
	if (i_success)
		onPlayerInfoSyncFinish();
	else
		gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]");
}

void MainMenu::onSyncProfileListFinish(bool i_success)
{
	if (i_success)
	{
		m_canCreateProfile = true;
		m_areAllProfileValid = true;
	}
	else
		gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]");
}

void MainMenu::UpdateProfieName()
{
	if (ProfileMgr::GetInstancePtr()->getNeedUpdateUI())
	{
		ProfileMgr::GetInstancePtr()->closeNeedUpdateUI();
		std::wstring aName = L"";
		if (ProfileMgr::GetInstance().HasValidProfile())
		{
			aName = ProfileMgr::GetInstance().GetCurrentProfile()->GetName();
			m_changeNameButton->mLabel = aName;
		}
	}
}

void MainMenu::onSyncProfileFromServer(bool i_success)
{
	if (i_success)
	{
		PlayerInfo* aProfile = ProfileUtils::Profile();
		if (aProfile != NULL)
			aProfile->SyncOfflineDataFromOnlineData();
		startGame();
	}
	else
		gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]");
}

int MainMenu::GetPreviousDecompressTime()
{
	int aTime = 0;
	for (int i = 0; i < m_currentDecompressIndex; i++)
		aTime = ceil(m_decompressPercents[i] * GetSecondDecompressTotalAmount() / (PVZ_Dt() * GetSecondDecompressTotalAmount() * 0.9f)) + aTime;
	return aTime;
}

int MainMenu::GetTotalDecompressTime()
{
	int aTime = 0;
	for (int i = 0; i < m_decompressPercents.size(); i++)
		aTime = ceil(m_decompressPercents[i] * GetSecondDecompressTotalAmount() / (PVZ_Dt() * GetSecondDecompressTotalAmount() * 0.9f)) + aTime;
	return aTime;
}

unsigned int MainMenu::GetTargetRSBDecompressSize(const std::string& i_rsbName)
{
	unsigned int aSize = 0;
	std::string aDir = gLawnApp->mFileDriver->GetLoadDataPath();
	std::string aPath = aDir + i_rsbName;
	Sexy::Buffer aBuffer;
	if (gSexyAppBase->ReadBufferFromFile(aPath, &aBuffer))
		aSize = SizeForUncompress2(aBuffer.GetDataPtr());
	return aSize;
}

void MainMenu::TryRedeem()
{
	ProfileMgr::GetInstance().GetPurchaseBroker()->CheckSpecialRedeem();
	m_waitingCD = PVZ_RealT() + 60.0f;
	if (m_redeemButton)
		m_redeemButton->SetDisabled(true);
}

void MainMenu::RequesBindUniqueID()
{
	std::string aUniqueID = ProfileMgr::GetInstance().GetPurchaseBroker()->GetUniqueID();
	std::string anAppName = gLawnApp->GetAppNameForiCloud();
	static_cast<androidNetworkMsgProcess*>(NetworkMgr::Instance()->GetNewNetWorkProcess())->ICloudRequestBindingUniqueID(anAppName, aUniqueID);
	gLawnApp->KillPVZ2Dialog();
}

void MainMenu::SplitString(std::wstring target, std::vector<std::wstring>& tokens, wchar_t delims)
{
	std::wstring aToken;
	for (size_t i = 0; i < target.length(); i++)
	{
		if (target[i] == delims)
		{
			tokens.push_back(aToken);
			aToken.clear();
		}
		else if (target[i] != L'\r' && target[i] != L'\n' && target[i] != L'\t')
			aToken.append(1, target[i]);
	}

	if (!aToken.empty())
		tokens.push_back(aToken);
}

void MainMenu::onNetworkProfileSyncFinish(bool i_success)
{
	if (i_success)
	{
		Sexy::LazySingleton<TutorialMgr>::GetInstance().TryProfileReset();
		NetworkMgr::Instance()->GetNewNetWorkProcess()->ICloudRequestSinglePlayerInfo();
	}
	else
		gLawnApp->ShowMessageDialog("[NETWORK_PROFILE_SYNC_FAILED_TITLE]", "[NETWORK_PROFILE_SYNC_FAILED_DESC]", Sexy::Delegate0(Sexy::MakeDelegate(*gLawnApp, &LawnApp::KillPVZ2Dialog)));
}

static CachedUIResourcePtr<Sexy::Image> sAgeTipsButtonImage("IMAGE_UI_MAINMENU_AGE_TIP");

PVZ2UIButton* MainMenu::createAgeTipsButton(const int i_xPos, const MainMenuButtons i_button, Image* i_buttonIcon, const bool i_fromLeft)
{
	PVZ2UIButton* button = new PVZ2UIButton(i_button, this, L"");
	button->SetDialogStates(PVZ2UIImage(sAgeTipsButtonImage, PVZ2UIIMAGE_SINGLE_STRETCHED), PVZ2UIImage(sAgeTipsButtonImage, PVZ2UIIMAGE_SINGLE_STRETCHED));
	button->Resize(mWidth - sAgeTipsButtonImage->GetWidth() / 5 * 1.5, sAgeTipsButtonImage->GetHeight() / 5 * 0.5, sAgeTipsButtonImage->GetWidth() / 5, sAgeTipsButtonImage->GetHeight() / 5);
	i_buttonIcon->GetWidth();
	i_buttonIcon->GetHeight();
	button->mClip = false;
	AddWidget(button);
	return button;
}

static CachedUIResourcePtr<Sexy::Image> sRedeemButtonDownImage("IMAGE_UI_GENERIC_BROWNBUTTON_DOWN");
static CachedUIResourcePtr<Sexy::Image> sRedeemButtonImage("IMAGE_UI_GENERIC_BROWNBUTTON");

void MainMenu::CreateComplainButton()
{
	if (!gLawnApp->IsServiceAvailable(Service_ShowGMInfoComplain))
		return;
	PVZ2UIButton* button = new PVZ2UIButton(MAINMENUBUTTON_COMPLAIN, this, L"[COMPLAIN_TITLE]");
	button->SetDialogStates(PVZ2UIImage(sRedeemButtonImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE), PVZ2UIImage(sRedeemButtonDownImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE));
	int aWidth = UI_S(118);
	int aHeight = sRedeemButtonImage->GetHeight();
	button->Resize(mWidth - aWidth - UI_S(20), UI_S(412), aWidth, aHeight);
	AddWidget(button);
	if (gLawnApp->GetPlatform() == 27 || gLawnApp->GetPlatform() == 79)
		button->SetVisible(false);
}

void MainMenu::CreateRedeemButton()
{
	if (NeedCreateRedeemButton())
	{
		m_redeemButton = new PVZ2UIButton(MAINMENUBUTTON_REDEEM, this, L"[REDEEM_TITLE]");
		m_redeemButton->SetDialogStates(PVZ2UIImage(sRedeemButtonImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE), PVZ2UIImage(sRedeemButtonDownImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE));
		int aWidth = UI_S(84);
		int aHeight = sRedeemButtonImage->GetHeight();
		m_redeemButton->Resize(mWidth - aWidth - UI_S(240), UI_S(412), aWidth, aHeight);
		AddWidget(m_redeemButton);
	}
}

PVZ2UIButton* MainMenu::createBottomButton(const int i_xPos, const MainMenuButtons i_button, Image* i_buttonIcon, const bool i_fromLeft)
{
	PVZ2UIButton* button = new PVZ2UIButton(i_button, this, L"");
	button->SetDialogStates(PVZ2UIImage(sRedeemButtonImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE), PVZ2UIImage(sRedeemButtonDownImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE));
	if (i_fromLeft)
		button->Resize(i_xPos + (i_buttonIcon->GetWidth() - UI_S(68)) / 2, UI_S(412), UI_S(68), sRedeemButtonImage->GetHeight());
	else
		button->Resize(mWidth - i_xPos + (-i_buttonIcon->GetWidth() - UI_S(68)) / 2, UI_S(412), UI_S(68), sRedeemButtonImage->GetHeight());
	int aX = (button->mWidth - i_buttonIcon->GetWidth()) / 2;
	int aY = (button->mHeight - i_buttonIcon->GetHeight()) / 2;
	PVZ2UIImage aIcon(i_buttonIcon, PVZ2UIIMAGE_SINGLE);
	button->AddImage(aIcon, Sexy::Rect(aX, aY, i_buttonIcon->GetWidth() / 2, i_buttonIcon->GetHeight() / 2));
	button->mClip = false;
	AddWidget(button);
	return button;
}

void MainMenu::InitDecompressImage()
{
	int aWidth = UI_S(720);
	int aHeight = UI_S(35);
	int aX = (mWidth - aWidth) / 2 - UI_S(45);
	int aY = UI_S(491);
	m_meterRect = Rect(aX, aY, aWidth, aHeight);
	m_meterImg = StringHelper::ToImage("IMAGE_UI_MAINMENU_LOADER_METER_DECOMPRESS");
	m_fillImg = StringHelper::ToImage("IMAGE_UI_MAINMENU_LOADER_METER_DECOMPRESS_FILL");
	int aOffsetX, aOffsetY, aShrinkX, aShrinkY;
	if (!m_meterImg || !m_fillImg)
	{
		aOffsetX = 30;
		aOffsetY = 30;
		aShrinkX = -60;
		aShrinkY = -60;
	}
	else
	{
		aOffsetX = (m_meterImg->GetWidth() - m_fillImg->GetWidth()) / 2;
		aOffsetY = (m_meterImg->GetHeight() - m_fillImg->GetHeight()) / 2;
		aShrinkX = aOffsetX * -2;
		aShrinkY = aOffsetY * -2;
	}
	m_fillRect = Rect(aX + aOffsetX, aY + aOffsetY, aWidth + aShrinkX, aHeight + aShrinkY);
	m_tips1Rect = Rect(UI_S(0), UI_S(441), mWidth, UI_S(55));
	m_tips2Rect = Rect(UI_S(0), UI_S(531), mWidth, UI_S(55));
	m_tipsPercentRect = Rect(m_meterRect.mX + m_meterRect.mWidth + UI_S(0), UI_S(489), UI_S(60), UI_S(55));
}

static CachedUIResourcePtr<Sexy::Image> sPlayButtonDownImage("IMAGE_UI_GENERIC_PURPLEBUTTON_DOWN");
static CachedUIResourcePtr<Sexy::Image> sChangeNameButtonImage("IMAGE_UI_MAINMENU_MM_NAMEENTRY");
static CachedUIResourcePtr<Sexy::Image> sBottomButtonIconImage("IMAGE_UI_MAINMENU_MM_SETTINGS");
static CachedUIResourcePtr<Sexy::Image> sChangeNameButtonIconImage("IMAGE_UI_MAINMENU_MM_PLAYERICON");
static CachedUIResourcePtr<Sexy::Image> sPlayButtonImage("IMAGE_UI_GENERIC_PURPLEBUTTON");

void MainMenu::CreateBindUniqueIDButton()
{
	bool aCreate = false;
	if (static_cast<androidNetworkMsgProcess*>(NetworkMgr::Instance()->GetNewNetWorkProcess())->EnableBindUniqueID())
		aCreate = m_bindUniqueIDButton == NULL;
	if (aCreate)
	{
		m_bindUniqueIDButton = new PVZ2UIButton(MAINMENUBUTTON_BIND_UNIQUE_ID, this, L"[BIND_UNIQUE_ID_TITLE]");
		m_bindUniqueIDButton->SetDialogStates(PVZ2UIImage(sPlayButtonImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE), PVZ2UIImage(sPlayButtonDownImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE));
		int aWidth = UI_S(144);
		int aX = (mWidth - UI_S(292)) / 2;
		m_bindUniqueIDButton->Resize(aX - aWidth - UI_S(5), UI_S(354), aWidth, sPlayButtonImage->GetHeight());
		AddWidget(m_bindUniqueIDButton);
		aCreate = m_scrollingPaneWidget != NULL;
	}
	if (aCreate)
		PutBehind(m_bindUniqueIDButton, m_scrollingPaneWidget);
}

void MainMenu::createMainButtons()
{
	if (NetworkItemMgr::GetInstance().HasNetworkCacheSyncComplete())
		NetworkItemMgr::GetInstance().SetAutoSyncComplete(true);
	m_startGameButton = new PVZ2UIButton(MAINMENUBUTTON_STARTGAME, this, L"[MAINMENU_PLAY]");
	m_startGameButton->SetDialogStates(PVZ2UIImage(sPlayButtonImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE), PVZ2UIImage(sPlayButtonDownImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE));
	int aPlayWidth = UI_S(144);
	m_startGameButton->Resize((mWidth - aPlayWidth) / 2, UI_S(412), aPlayWidth, sPlayButtonImage->GetHeight());
	AddWidget(m_startGameButton);
	ConfirmUrlButton* aConfirmUrlButton = new ConfirmUrlButton(19);
	float aScale = UI_S(110);
	aConfirmUrlButton->Resize((mWidth - (int)(aScale * 2.93475f)) / 2, mHeight - aScale * 0.3875f, aScale * 2.93475f, aScale * 0.175f);
	AddWidget(aConfirmUrlButton);
	ConfirmUrlButtonExtra* aConfirmUrlButtonExtra = new ConfirmUrlButtonExtra(20, "http://filead.talkyun.com.cn/tw/twys.htm", "IMAGE_UI_GENERIC_URL_EXTRA");
	aConfirmUrlButtonExtra->Resize(UI_S(5), UI_S(5), UI_S(455), UI_S(26));
	AddWidget(aConfirmUrlButtonExtra);
	CreateBindUniqueIDButton();
	int aNameWidth = UI_S(292);
	std::wstring aProfileName = L"-Invalid-";
	if (ProfileMgr::GetInstance().GetCurrentProfile())
	{
		Sexy::OutputDebugStrF("ACLog - createMainButtons, profile name");
		aProfileName = ProfileMgr::GetInstance().GetCurrentProfile()->GetName();
	}
	else
		Sexy::OutputDebugStrF("ACLog - createMainButtons, profile name -Invalid-");
	m_changeNameButton = new PVZ2UIButton(MAINMENUBUTTON_CHANGENAME, this, aProfileName, Sexy::Color::Black);
	m_changeNameButton->SetFont(FONT_WELCOME);
	PVZ2UIButton* aNameButton = m_changeNameButton;
	aNameButton->SetNormalStates(PVZ2UIImage(sChangeNameButtonImage, PVZ2UIIMAGE_3SLICE_SINGLE_IMAGE), PVZ2UIImage((Sexy::Image*)NULL, PVZ2UIIMAGE_SINGLE));
	aNameButton = m_changeNameButton;
	aNameButton->AddImage(PVZ2UIImage(sChangeNameButtonIconImage, PVZ2UIIMAGE_SINGLE), Sexy::Rect(aNameWidth - UI_S(6) - sChangeNameButtonIconImage->GetWidth(), (UI_S(45) - sChangeNameButtonIconImage->GetHeight()) / 2, sChangeNameButtonIconImage->GetWidth(), sChangeNameButtonIconImage->GetHeight()));
	m_changeNameButton->Resize((mWidth - aNameWidth) / 2, UI_S(354), aNameWidth, UI_S(45));
	AddWidget(m_changeNameButton);
	createBottomButton(UI_S(148), MAINMENUBUTTON_SETTINGS, sBottomButtonIconImage, false);
	createAgeTipsButton(UI_S(160), MAINMENUBUTTON_AGE_TIP, sAgeTipsButtonImage, false);
	CreateComplainButton();
	CreateRedeemButton();
	checkOfflineNotice();
}

static std::string sConfigFileName("dynamic.rsb");

void MainMenu::Initialize()
{
	TGAAppLaunch launch;
	launch._step = "7";
	TGALogMgr::GetInstance().LogAppLaunch(launch);
	gLawnApp->m_bNeedPopup = true;
	gLawnApp->GetNarrationSystem()->FinisAllTalking();
	ProfileMgr::GetInstance().setCanUploadProfileToiCloud(false);
	int aWidth = UI_S(425);
	int aY = UI_S(73);
	int aHeight = UI_S(446);
	m_scrollingPaneWidget = new PVZ2UIScrollingPaneWidget(Sexy::Rect((gLawnApp->mScreenBounds.mWidth - aWidth) / 2, aY, aWidth, aHeight), this, NULL);
	AddWidget(m_scrollingPaneWidget);
	if (ProfileMgr::GetInstance().GetNumProfiles() == 0)
		m_newUserLogin = true;
	NewPVPMgr::GetInstancePtr()->StartFrameCalc();
	talkingGame::GetInstancePtr()->setAccount();
	if (gLawnApp->GetPlatform() != PLATFORM_CHINA_UNICOM_WIDEBAND && gLawnApp->GetPlatform() != PLATFORM_CHINA_UNICOM_WIDEBAND_HD)
		talkingGame::GetInstancePtr()->setGameServer();
	if (ProfileMgr::GetInstance().GetNumProfiles() != 0 || gLawnApp->IsNetworkModuleOK())
	{
		createMainButtons();
		PlayerInfo* aProfile = ProfileMgr::GetInstance().GetCurrentProfile();
		if (aProfile && !aProfile->HasSyncDataWithServer())
		{
			bool isConnected = gLawnApp->CheckNetWork(L"[NETWORK_NOT_CONNECTED_TITLE]", L"[NETWORK_NOT_CONNECTED_TEXT_FOR_SYNC_PLAYERINFO]");
			if (!isConnected && gLawnApp->CheckProfileOpen())
			{
				std::string aOldKey;
				aProfile->UnserializeACLog(aOldKey);
			}
		}
	}
	else
	{
		Sexy::OutputDebugStrF("ACLog - ProfileMgr::GetInstance().GetNumProfiles() == 0");
		if (gLawnApp->isOppoNewerOptimizationOpen())
			m_isNewUser = true;
		CreateWelcomeDialog(NULL);
	}
	gMessageRouter->Subscribe(&Message::AccountIdChanged, Sexy::MakeDelegate(*this, &MainMenu::reloadData));
	gMessageRouter->Subscribe(&Message::ProfileListChanged, Sexy::MakeDelegate(*this, &MainMenu::onProfileListChanged));
	gMessageRouter->Subscribe(&Message::GameCenterAuthenticationChanged, Sexy::MakeDelegate(*this, &MainMenu::onGameCenterAuthenticationChanged));
	gMessageRouter->Subscribe(&Message::LoginiCloudServerFinish, Sexy::MakeDelegate(*this, &MainMenu::onLoginiCloudServerFinish));
	gMessageRouter->Subscribe(&Message::SyncProfileSummaryFinish, Sexy::MakeDelegate(*this, &MainMenu::onSyncProfileSummaryFinish));
	gMessageRouter->Subscribe(&Message::SyncProfileToServerFinish, Sexy::MakeDelegate(*this, &MainMenu::onSyncProfileToServer));
	gMessageRouter->Subscribe(&Message::SyncProfileFromServerFinish, Sexy::MakeDelegate(*this, &MainMenu::onSyncProfileFromServer));
	gMessageRouter->Subscribe(&Message::ProfileSummarySelectResult, Sexy::MakeDelegate(*this, &MainMenu::onProfileSummarySelectResult));
	gMessageRouter->Subscribe(&Message::MsgError, Sexy::MakeDelegate(*this, &MainMenu::onNetworkError));
	gMessageRouter->Subscribe(&Message::StartGameOffLine, Sexy::MakeDelegate(*this, &MainMenu::startGame));
	gMessageRouter->Subscribe(&Message::LoginComplete, Sexy::MakeDelegate(*this, &MainMenu::onLoginComplete));
	gMessageRouter->Subscribe(&Message::NetworkProfileSyncFinish, Sexy::MakeDelegate(*this, &MainMenu::onNetworkProfileSyncFinish));
	gMessageRouter->Subscribe(&Message::FinishCheckAccount, Sexy::MakeDelegate(*this, &MainMenu::onFinishCheckAccount));
	gMessageRouter->Subscribe(&Message::SyncPlayerInfoFinish, Sexy::MakeDelegate(*this, &MainMenu::onSyncPlayerInfoFinish));
	gMessageRouter->Subscribe(&Message::CheckRedeemFinished, Sexy::MakeDelegate(*this, &MainMenu::onCheckRedeemFinished));
	gMessageRouter->Subscribe(&Message::FinishUnsyncItems, Sexy::MakeDelegate(*this, &MainMenu::tryStartGame));
	gMessageRouter->Post(&Message::MainMenuLoaded);
	gMessageRouter->Post(&Message::GameReady);
	playBackgroundEffect();
	if (gLawnApp->IsServiceAvailable((ServiceFlags)67108864))
	{
		if (!CheckConfigFile(sConfigFileName))
		{
			PVZ2UIDialog* dialog = gLawnApp->ShowPVZ2Dialog(UI_S(400), UI_S(250));
			dialog->SetHeaderLabel(L"[MD5_CHECK_FAILED_TITLE]");
			dialog->SetFooterLabel(L"[MD5_CHECK_FAILED_DESC]");
			dialog->SetHeaderFont(FONT_CONFIRM_TITLE, PrimeText_Game::Color_Generic_Title);
			dialog->SetFooterFont(FONT_CONFIRM_DESCRIPTION, Sexy::Color::White);
			dialog->AddButton(L"[BUTTON_OK]", Sexy::Delegate0(Sexy::MakeDelegate(*this, &MainMenu::OnCheckMD5Failed)));
		}
	}
	PlayerInfo* aCurrentProfile = ProfileMgr::GetInstance().GetCurrentProfile();
	if (aCurrentProfile && aCurrentProfile->IsHighFPS())
		gLawnApp->SetFPS(true);
}


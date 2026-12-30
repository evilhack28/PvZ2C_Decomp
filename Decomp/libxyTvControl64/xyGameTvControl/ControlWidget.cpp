//
//  ControlWidget.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "ControlWidget.h"

#include <algorithm>
#include <limits>
#include <sstream>
#include <sys/time.h>

#define private public
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/SexyApp.h"
#include "SexyAppFramework/WidgetManager.h"
#include "PvZ/Board.h"
#include "PvZ/CamelMinigame.h"
#include "PvZ/Collectable.h"
#include "PvZ/CollectablePlantfood.h"
#include "PvZ/CollectableSun.h"
#include "PvZ/LawnApp.h"
#include "PvZ/LevelModuleManager.h"
#include "PvZ/MainMenu.h"
#include "PvZ/PVZDB.h"
#include "PvZ/PooyanModule.h"
#include "PvZ/PooyanShooter.h"
#include "PvZ/PrimeText_Game.h"
#include "PvZ/ResourceHelpers.h"
#include "PvZ/ScaledApp.h"
#include "PvZ/SettingsDialog.h"
#include "PvZ/Snake.h"
#include "PvZ/SnakeModule.h"
#include "PvZ/TimeMgr.h"
#include "PvZ/TodLib/TodStringFile.h"
#include "PvZ/UIHelper.h"
#include "PvZ/Zombie.h"
#include "PvZ/ZombieType.h"
#undef private

#include "../ThirdParty/cJSON/cJSON.h"

#include "GameFileParse.h"
#include "GameHelper.h"
#include "KeyEventListener.h"
#include "MessageListener.h"
#include "YTS.h"

static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_GENERIC_FINGER_XY("IMAGE_UI_GENERIC_FINGER_XY");
static CachedUIResourcePtr<Sexy::Image> IMAGE_UI_GENERIC_CHECK("IMAGE_UI_GENERIC_CHECK");

/////////////// Lifecycle ///////////////

ControlWidget::ControlWidget()
{
	mFlag = 1;
	mStartTick = 1;
	mConfigView = nullptr;
	mHandWidget = nullptr;
	mTick = 0;
	mIsTVOpt = true;
	mIsBackPause = false;
	mIsSunBombOnClick = false;
	mIsCamelMinigame = false;
	mLastDropPID = 0;
	mDraged = nullptr;
	mScaleX = 1.0;
	mScaleY = 1.0;
	mTipsShown.reset();
	mInited = false;
	mRecordNum = "";

	mDispatch = Dispatch::GetInstance();
	mDispatch->AddKeyEventListener(new KeyEventListener(std::bind(&ControlWidget::OnKeyEvent, this, std::placeholders::_1, std::placeholders::_2)));
	mDispatch->AddMessageListener(new MessageListener(std::bind(&ControlWidget::OnMessageEvent, this, std::placeholders::_1)));
}

ControlWidget::~ControlWidget()
{
	YTS::XYLOGI("ControlWidget::~ControlWidget()");
	if (mConfigView)
	{
		delete mConfigView;
		mConfigView = nullptr;
	}
	if (mHandWidget)
	{
		delete mHandWidget;
		mHandWidget = nullptr;
	}
	mDispatch = nullptr;
	mPackageName.clear();
	mDraged = nullptr;
}

void ControlWidget::Set(std::function<void(std::string&)> i_func)
{
	mSendMsgFunc = i_func;
	GameLogic::GetInstance()->SetSendMsgFunction(i_func);
}

void ControlWidget::Init()
{
	if (Sexy::gSexyApp == nullptr)
		return;

	YTS::XYLOGI("ControlWidget::Init()---0");
	mZOrder = 999999998;
	Resize(0, 0, Sexy::gSexyApp->mWidth, Sexy::gSexyApp->mHeight);
	mClip = false;
	mMouseVisible = false;
	if (Sexy::gSexyApp->mWidgetManager)
	{
		Sexy::gSexyApp->mWidgetManager->AddWidget(this);
		mInited = true;
		YTS::XYLOGI("ControlWidget::Init()---1");
	}

	mPackageName = gLawnApp->GetPackageName();
	GameFileParse::getInstance()->setPackageName(mPackageName);
	GameFileParse::getInstance()->loadConfigData();
	InitWidgets();

	mScaleX = (double)Sexy::gSexyApp->mOrigScreenWidth / Sexy::gSexyApp->mWidth;
	mScaleY = (double)Sexy::gSexyApp->mOrigScreenHeight / Sexy::gSexyApp->mHeight;
	GameLogic::GetInstance()->InitDev(Sexy::gSexyApp->mWidth, Sexy::gSexyApp->mHeight, Sexy::gSexyApp->mOrigScreenWidth, Sexy::gSexyApp->mOrigScreenHeight);
	GameLogic::GetInstance()->InitHand(mHandWidget);
	GameLogic::GetInstance()->InitConfigView(mConfigView);
	GameLogic::GetInstance()->SetGetDatasFunction(std::bind(&GameHelper::GetDatas, GameHelper::GetInstance()));
	YTS::XYLOGI("ControlWidget::Init()---2");
}

void ControlWidget::InitWidgets()
{
	YTS::XYLOGI("ControlWidget::InitWidgets()---0");
	mHandWidget = new HandWidget();
	YTS::XYLOGI("ControlWidget::InitWidgets()---1");
	AddWidget(mHandWidget);
	YTS::XYLOGI("ControlWidget::InitWidgets()---2");
	mConfigView = new GameConfigView();
	YTS::XYLOGI("ControlWidget::InitWidgets()---3");
	AddWidget(mConfigView);
	mConfigView->Resize(0, 0, mWidth, mHeight);
	mConfigView->mClip = false;
	mConfigView->SetVisible(false);
	YTS::XYLOGI("ControlWidget::InitWidgets()---4");
}

/////////////// Update ///////////////

void ControlWidget::Update()
{
	Sexy::Widget::Update();
}

void ControlWidget::UpdateF(float theFrac)
{
	Sexy::Widget::UpdateF(theFrac);
	if (mTick >= std::numeric_limits<long>::max() - 1000)
		mTick = mStartTick;
	mTick++;
	if (mTick <= mStartTick)
	{
		if (!(Sexy::Image*)IMAGE_UI_GENERIC_CHECK)
			mStartTick++;
		return;
	}

	if (mDispatch)
		mDispatch->Dispatching();

	if (mIsTVOpt)
	{
		UpdateTimeScale();
		UpdateSpecial();
		if (mTick % 10 == 0)
			AutoCollect();
		if (mTick % 15 == 0)
		{
			GameLogic::GetInstance()->Update();
			InitGridData();
			ShowTips();
		}
	}
	else
	{
		if (mTick % 15 == 0)
			GameLogic::GetInstance()->Update();
		if (mHandWidget)
			mHandWidget->SetHandVisible(false);
	}
}

void ControlWidget::UpdateTimeScale()
{
	if (Sexy::SexyApp::gTimer == nullptr)
	{
		YTS::XYLOGE("ControlWidget::UpdateTimeScale---SexyApp::gTimer==nullptr!!!");
		return;
	}
	if (gLawnApp == nullptr)
		return;

	Board* board = gLawnApp->m_board;
	if (board && (board->GetState() == BOARDSTATE_TUTORIAL || board->GetState() == BOARDSTATE_PLAYING_LEVEL))
	{
		if (board->GetState() == BOARDSTATE_PLAYING_LEVEL)
			if (!board->IsPaused())
				if (mIsBackPause != Sexy::SexyApp::gTimer->IsPaused())
				{
					if (mIsBackPause)
					{
						if (board->GetLevelModuleManager())
						{
							SnakeModule* module = board->GetLevelModuleManager()->GetModuleByClass<SnakeModule>();
							if (module)
							{
								for (SnakeNode* node = module->GetSnakeHead(); node; node = node->prior)
								{
									SnakeState state = node->getState();
									if (state != SnakeState_INIT)
										mSnakeStates[node->tag] = state;
									YTS::XYLOGI("ControlWidget::UpdateTimeScale---SnakeNode---1---tag:%d, State:%d", node->tag, node->getState());
								}
								module->stopAllSnake();
							}
						}
					}
					else
					{
						if (board->GetLevelModuleManager())
						{
							SnakeModule* module = board->GetLevelModuleManager()->GetModuleByClass<SnakeModule>();
							if (module)
							{
								for (SnakeNode* node = module->GetSnakeHead(); node; node = node->prior)
								{
									node->setState((SnakeState)mSnakeStates[node->tag]);
									YTS::XYLOGI("ControlWidget::UpdateTimeScale---SnakeNode---2---tag:%d, State:%d", node->tag, node->getState());
								}
							}
						}
					}
					Sexy::SexyApp::gTimer->Pause(mIsBackPause);
					YTS::XYLOGI("ControlWidget::UpdateTimeScale---mIsBackPause:%d", mIsBackPause);
				}

		if (!mIsCamelMinigame && board->GetLevelModuleManager() && board->GetLevelModuleManager()->GetModuleByClass<CamelMinigameModule>())
		{
			mIsCamelMinigame = true;
			if (Sexy::SexyApp::gTimer->GetTimeScale() >= 0.6f)
			{
				Sexy::SexyApp::gTimer->SetTimeScale(0.5f);
				YTS::XYLOGI("ControlWidget::UpdateTimeScale---CamelMinigame:%d---timeScale:%f", Sexy::SexyApp::gTimer->GetTimeScale());
			}
		}
	}
	else
	{
		mIsBackPause = false;
		mIsSunBombOnClick = false;
		if (mIsCamelMinigame)
		{
			mIsCamelMinigame = false;
			Sexy::SexyApp::gTimer->SetTimeScale(1.0f);
		}
	}
}

void ControlWidget::UpdateSpecial()
{
	if (gLawnApp == nullptr || gLawnApp->m_board == nullptr || gLawnApp->m_board->IsPaused()
		|| (gLawnApp->m_board->GetState() != BOARDSTATE_LEVEL_INTRO && gLawnApp->m_board->GetState() != BOARDSTATE_PLAYING_LEVEL))
	{
		mSnake = nullptr;
		mPooyanShooter = nullptr;
		if (mControl)
		{
			GameLogic::GetInstance()->SetHandVisible(true);
			mControl = false;
		}
		return;
	}
	SnakeNode* snake = nullptr;
	PooyanShooter* shooter = nullptr;
	LevelModuleManager* manager = gLawnApp->m_board->GetLevelModuleManager();
	if (manager)
	{
		SnakeModule* snakeModule = manager->GetModuleByClass<SnakeModule>();
		if (snakeModule)
		{
			SnakeNode* head = snakeModule->GetSnakeHead();
			if (head)
			{
				if (snakeModule->m_GameStarted)
				{
					snake = head;
				}
				else
				{
					mControl = false;
					if (mSnake)
						GameLogic::GetInstance()->SetHandVisible(true);
				}
			}
		}
		PooyanModule* pooyanModule = manager->GetModuleByClass<PooyanModule>();
		if (pooyanModule)
		{
			RtWeakPtr<PooyanShooter> pooyanShooter = pooyanModule->GetPooyanShooter();
			if (pooyanShooter.IsValid())
			{
				PooyanShooter* pooyan = pooyanShooter;
				if (pooyan)
				{
					if (!pooyan->IsDead())
					{
						shooter = pooyan;
					}
					else
					{
						mControl = false;
						if (mPooyanShooter)
							GameLogic::GetInstance()->SetHandVisible(true);
					}
				}
			}
		}
	}
	mSnake = snake;
	mPooyanShooter = shooter;

	mZombies.clear();
	for (RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_ZOMBIES); it; ++it)
	{
		RtWeakPtr<RtObject> object(*it);
		if (object.IsValid())
		{
			BoardEntity* entity = object->Cast<BoardEntity>();
			if (entity == nullptr)
				continue;
			Zombie* zombie = entity->Cast<Zombie>();
			if (zombie == nullptr)
				continue;
			RtWeakPtr<const ZombieType> type = zombie->GetType();
			if (type.IsValid())
			{
				std::string typeName = type->TypeName;
				if (typeName.compare("kongfu_rocket") == 0)
					mZombies.push_back(zombie);
			}
		}
	}
}

void ControlWidget::AutoCollect()
{
	if (gLawnApp == nullptr)
		return;
	Board* board = gLawnApp->m_board;
	if (board == nullptr)
		return;

	for (RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_COLLECTABLES); it; ++it)
	{
		BoardEntity* entity = RtWeakPtr<RtObject>(*it)->Cast<BoardEntity>();
		if (entity == nullptr)
			continue;

		Collectable* collectable = entity->Cast<Collectable>();
		CollectableSun* sun = entity->Cast<CollectableSun>();
		if (!mIsSunBombOnClick)
			mIsSunBombOnClick = sun && sun->GetSunType() == CollectableSun::SUN_BOMB;

		if (collectable)
			if (mTick % 30 == 0)
				if (!(sun && sun->GetSunType() == CollectableSun::SUN_BOMB))
				{
					collectable->TryToCollect();
					continue;
				}
		CollectablePlantfood* plantfood = entity->Cast<CollectablePlantfood>();
		if (plantfood)
			if (mTick % 10 == 0)
			{
				uint8 count = board->GetPlantfoodCount();
				uint8 max = count != 0 ? board->GetPlantfoodMax() : 0;
				if (count == 0 || count == max - 1)
					plantfood->TryToCollect();
			}
	}
}

void ControlWidget::InitGridData()
{
	std::vector<int> rows;
	std::vector<int> cols;
	mGridDatas.clear();
	std::vector<XYGameData*> datas = GameLogic::GetInstance()->GetDropObjs();
	for (std::vector<XYGameData*>::iterator it = datas.begin(); it != datas.end(); ++it)
	{
		XYGameData* data = *it;
		if (data && data->mType == 5)
		{
			if (!VectorContain(rows, data->mHitRect.y))
				rows.push_back(data->mHitRect.y);
			if (!VectorContain(cols, data->mHitRect.x))
				cols.push_back(data->mHitRect.x);
			mGridDatas.push_back(data);
		}
	}
	if (mGridDatas.size() > 1)
	{
		std::sort(mGridDatas.begin(), mGridDatas.end(), [this](XYGameData* i_a, XYGameData* i_b) {
			if (i_a && i_b)
				return i_a->mHitRect.x < i_b->mHitRect.x || (i_a->mHitRect.x == i_b->mHitRect.x && i_a->mHitRect.y < i_b->mHitRect.x);
			return i_a == nullptr;
		});
	}
	mGridSize.first = cols.size();
	mGridSize.second = rows.size();
	YTS::XYLOGI("ControlWidget::InitGridData---mGridDatas:%d, mGridSize:%d, %d", mGridDatas.size(), mGridSize.first, mGridSize.second);
}

/////////////// Draw ///////////////

void ControlWidget::Draw(Sexy::Graphics* g)
{
	Sexy::Widget::Draw(g);
	if ((Sexy::Image*)IMAGE_UI_GENERIC_CHECK)
	{
		if (mIsDrawAll)
			GameHelper::GetInstance()->DoDrawAll(g);
		if (mIsTVOpt)
			DrawRecordNum(g);
	}
}

void ControlWidget::DrawRecordNum(Sexy::Graphics* g)
{
	if (gLawnApp == nullptr)
		return;
	MainMenu* mainMenu = gLawnApp->GetMainMenu();
	if (mainMenu == nullptr)
		return;
	if (mainMenu->m_settingsDialog && mainMenu->m_settingsDialog->mVisible)
		return;
	if (mainMenu->m_pComplainDialog && mainMenu->m_pComplainDialog->mVisible)
		return;
	if (mainMenu->m_ageTipDialog && mainMenu->m_ageTipDialog->mVisible)
		return;

	if (mRecordNum.empty())
		return;
	if (mRecordNum.length() > 0)
	{
		Sexy::Rect rect(S(10), Sexy::gSexyApp->mHeight - S(25), mWidth, S(30));
		SexyString text = UTF8StringToSexyString(mRecordNum.c_str());
		WriteWordInRect(g, TodStringTranslate(text), rect, FONT_TOOLTIP, Sexy::Color::White, DS_ALIGN_LEFT, false);
	}
}

/////////////// Events ///////////////

bool ControlWidget::OnKeyEvent(int i_key, int i_action)
{
	YTS::XYLOGI("ControlWidget::OnKeyEvent---key:%d, action:%d", i_key, i_action);
	XYKeyCode key = Num2XYKeyCode(i_key);
	XYKeyAction action = Num2XYKeyAction(i_action);
	if (CheckKeyIsOk(i_key))
		OnOK(key, action);
	else if (CheckKeyIsDir(i_key))
		OnDirection(KeyCode2Dir(i_key), action);
	else if (CheckKeyIsBack(i_key))
		OnBack(key, action);
	else
		OnOtherKey(i_key, action);
	return true;
}

bool ControlWidget::OnMessageEvent(const std::string& i_message)
{
	YTS::XYLOGI("ControlWidget::OnMessageEvent---message:%s", i_message.c_str());
	if (i_message.empty())
		return false;
	cJSON* json = cJSON_Parse(i_message.c_str());
	if (json == nullptr)
		return false;

	cJSON* item = cJSON_GetObjectItem(json, "isTVOpt");
	if (item)
	{
		bool isTVOpt = item->valueint == 1;
		mIsTVOpt = isTVOpt;
		GameHelper::GetInstance()->SetTVOpt(isTVOpt);
		GameLogic::GetInstance()->SetTVOpt(isTVOpt);
		cJSON_Delete(json);
		return true;
	}
	item = cJSON_GetObjectItem(json, "gameBooster");
	if (item)
	{
		cJSON_Delete(json);
		return true;
	}
	item = cJSON_GetObjectItem(json, "gameClosedModule");
	if (item)
	{
		std::string module = item->valuestring;
		cJSON_Delete(json);
		return true;
	}
	item = cJSON_GetObjectItem(json, "recordNum");
	if (item)
	{
		std::string recordNum = item->valuestring;
		mRecordNum = recordNum;
		cJSON_Delete(json);
		return true;
	}
	cJSON_Delete(json);
	return false;
}

void ControlWidget::OnDirection(XYDirectionType i_dir, XYKeyAction i_action)
{
	YTS::XYLOGI("ControlWidget::OnDirection---key:%d, action:%d", i_dir, i_action);
	if (!OnDirectionSpecial(i_dir, i_action))
		GameLogic::GetInstance()->OnDirectionKey(i_dir, i_action);
}

void ControlWidget::OnOK(XYKeyCode i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("ControlWidget::OnOK---key:%d, action:%d", i_key, i_action);
	if (!OnOKSpecial(i_key, i_action) && !OnDragDrop(i_key, i_action))
		GameLogic::GetInstance()->OnConfirmKey(i_key, i_action);
}

void ControlWidget::OnBack(XYKeyCode i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("ControlWidget::OnBack---key:%d, action:%d", i_key, i_action);
	if (i_action == XYACTION_UP)
	{
		if (OnCancelDrag())
			return;
		std::string layer = GameLogic::GetInstance()->GetLayerName();
		YTS::XYLOGI("ControlWidget::OnBack---layer:%s", layer.c_str());
		if (layer.compare("Board") == 0 || layer.compare("RailCart") == 0 || layer.compare("SunBomb") == 0 || layer.compare("IceAge") == 0 || layer.compare("Snake") == 0 || layer.compare("PooyanShooter") == 0)
		{
			mIsBackPause = !mIsBackPause;
			ShowTips();
			return;
		}
		if (OnDragDrop(i_key, i_action))
			return;
		GameLogic::GetInstance()->OnBackKey(i_key, i_action);
	}
}

void ControlWidget::OnOtherKey(int i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("ControlWidget::OnOtherKey---key:%d, action:%d", i_key, i_action);
	if (i_action == XYACTION_DOWN)
		return;
	if (i_key == 145 || i_key == 8)
	{
		mIsDrawAll = !mIsDrawAll;
	}
	else if (i_key == 146 || i_key == 9)
	{
		YTS::XYGAME_LOG_ALL = !YTS::XYGAME_LOG_ALL;
	}
	else if (i_key == 148 || i_key == 11)
	{
		bool showLog = GameHelper::GetInstance()->mShowLog;
		GameHelper::GetInstance()->mShowLog = !showLog;
	}
	GameLogic::GetInstance()->OnOtherKey(i_key, i_action);
}

bool ControlWidget::OnDirectionSpecial(XYDirectionType i_dir, XYKeyAction i_action)
{
	if (Sexy::gSexyApp == nullptr || gLawnApp == nullptr || gLawnApp->m_board == nullptr)
		return false;

	if (mZombies.size() > 0)
	{
		XYGameData* pCur = GameLogic::GetInstance()->GetCurrentObj();
		if (pCur == nullptr || pCur->mType != 5)
			return false;
		Sexy::Rect rect(pCur->mHitRect.x, pCur->mHitRect.y, pCur->mHitRect.width * 2, pCur->mHitRect.height);
		for (size_t i = 0; i < mZombies.size(); i++)
		{
			Sexy::Rect zombieRect = mZombies[i]->GetCollisionRect();
			gLawnApp->m_board->TranslateBoardRectToScreenRect(zombieRect);
			if (rect.Contains(zombieRect.mX + zombieRect.mWidth / 2, zombieRect.mY + zombieRect.mHeight / 2))
			{
				GameLogic::GetInstance()->SendMsgDown(pCur->mHitRect.x, pCur->mHitRect.y + pCur->mHitRect.height / 2);
				GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width, pCur->mHitRect.y + pCur->mHitRect.height / 2);
				GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width * 2, pCur->mHitRect.y + pCur->mHitRect.height / 2);
				GameLogic::GetInstance()->SendMsgUp(pCur->mHitRect.x + pCur->mHitRect.width * 2, pCur->mHitRect.y + pCur->mHitRect.height / 2);
			}
		}
		return false;
	}

	if (!mControl)
		return false;
	if (mSnake == nullptr && mPooyanShooter == nullptr)
		return false;

	int width = Sexy::gSexyApp->mWidth;
	int height = Sexy::gSexyApp->mHeight;
	if (mSnake)
	{
		int centerX = width / 2;
		int centerY = height / 2;
		if (i_action == XYACTION_DOWN)
		{
			GameLogic::GetInstance()->SendMsgDown(centerX, centerY);
		}
		else if (i_action == XYACTION_UP)
		{
			int stepX = width / 4;
			int stepY = height / 4;
			int x = centerX;
			int y = centerY;
			switch (i_dir)
			{
			case XYDIR_UP:
				y = centerY - stepY;
				break;
			case XYDIR_DOWN:
				y = centerY + stepY;
				break;
			case XYDIR_LEFT:
				x = centerX - stepX;
				break;
			case XYDIR_RIGHT:
				x = centerX + stepX;
				break;
			}
			GameLogic::GetInstance()->SendMsgMove(x, y);
			GameLogic::GetInstance()->SendMsgUp(x, y);
		}
	}
	if (mPooyanShooter)
	{
		int centerX = width / 2;
		int centerY = height / 2;
		int stepX = width / 20;
		int stepY = height / 20;
		if (gLawnApp->m_board->GetState() == BOARDSTATE_LEVEL_INTRO)
		{
			stepX = width / 4;
			stepY = height / 4;
		}
		if (i_action == XYACTION_DOWN)
		{
			int x = centerX;
			int y = centerY;
			switch (i_dir)
			{
			case XYDIR_UP:
				y = centerY - stepY;
				break;
			case XYDIR_DOWN:
				y = centerY + stepY;
				break;
			case XYDIR_LEFT:
				x = centerX - stepX;
				break;
			case XYDIR_RIGHT:
				x = centerX + stepX;
				break;
			}
			GameLogic::GetInstance()->SendMsgDown(centerX, centerY);
			GameLogic::GetInstance()->SendMsgMove(x, y);
			GameLogic::GetInstance()->SendMsgUp(x, y);
		}
	}
	return true;
}

bool ControlWidget::OnOKSpecial(XYKeyCode i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("ControlWidget::OnOKSpecial---");
	if (gLawnApp == nullptr || gLawnApp->m_board == nullptr)
	{
		YTS::XYLOGI("ControlWidget::OnOKSpecial---0");
		return false;
	}

	if (mIsSunBombOnClick && mHandWidget)
	{
		YTS::XYLOGE("ControlWidget::OnOKSpecial---mIsSunBombOnClick:%d", mIsSunBombOnClick);
		Board* board = gLawnApp->m_board;
		if (board->GetState() == BOARDSTATE_PLAYING_LEVEL)
			if (i_action == XYACTION_UP)
			{
				std::pair<double, double> handPos = mHandWidget->GetHandPosLeftTop();
				for (RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_COLLECTABLES); it; ++it)
				{
					BoardEntity* entity = RtWeakPtr<RtObject>(*it)->Cast<BoardEntity>();
					if (entity == nullptr)
						continue;
					CollectableSun* sun = entity->Cast<CollectableSun>();
					if (sun && sun->GetSunType() == CollectableSun::SUN_BOMB)
					{
						Sexy::Rect rect = sun->GetCollisionRect();
						board->TranslateBoardRectToScreenRect(rect);
						double x = rect.mX + rect.mWidth / 2;
						double y = rect.mY + rect.mHeight / 2;
						if (x >= handPos.first - 80.0 && x <= handPos.first + 80.0 && y >= handPos.second - 80.0 && y <= handPos.second + 80.0)
						{
							sun->TryToCollect();
							return true;
						}
					}
				}
			}
	}

	XYGameData* pCur = GameLogic::GetInstance()->GetCurrentObj();
	if (pCur == nullptr)
	{
		YTS::XYLOGI("ControlWidget::OnOKSpecial---2");
		return false;
	}

	if (pCur->mType == 12)
	{
		YTS::XYLOGI("ControlWidget::OnOKSpecial---AIRMISSILE");
		if (i_action == XYACTION_UP)
		{
			GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width / 2, pCur->mHitRect.y + pCur->mHitRect.height / 2);
			GameLogic::GetInstance()->SendMsgUp(pCur->mHitRect.x + pCur->mHitRect.width / 2, pCur->mHitRect.y + pCur->mHitRect.height / 2);
		}
		else
		{
			GameLogic::GetInstance()->SendMsgDown(pCur->mHitRect.x + pCur->mHitRect.width / 2, pCur->mHitRect.y + pCur->mHitRect.height / 2);
			GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width * 3 / 4, pCur->mHitRect.y + pCur->mHitRect.height / 4);
			GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width / 4, pCur->mHitRect.y + pCur->mHitRect.height * 3 / 4);
			GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width * 3 / 4, pCur->mHitRect.y + pCur->mHitRect.height / 4);
			GameLogic::GetInstance()->SendMsgMove(pCur->mHitRect.x + pCur->mHitRect.width / 4, pCur->mHitRect.y + pCur->mHitRect.height * 3 / 4);
		}
		return true;
	}

	if (mSnake == nullptr && mPooyanShooter == nullptr)
	{
		YTS::XYLOGI("ControlWidget::OnOKSpecial---1");
		return false;
	}
	if ((mSnake && pCur->mType != 10) || (mPooyanShooter && pCur->mType != 11))
	{
		YTS::XYLOGI("ControlWidget::OnOKSpecial---3");
		return false;
	}

	if (i_action == XYACTION_UP)
	{
		YTS::XYLOGI("ControlWidget::OnOKSpecial---UP---mControl:%d, mSnake:%p, mPooyanShooter:%p", mControl, mSnake, mPooyanShooter);
		if (mControl)
		{
			mControl = false;
			GameLogic::GetInstance()->SetHandVisible(!mControl);
			return true;
		}
		if (mSnake)
		{
			mControl = true;
			GameLogic::GetInstance()->SetHandVisible(!mControl);
		}
		if (mPooyanShooter)
		{
			mControl = !mControl;
			GameLogic::GetInstance()->SetHandVisible(!mControl);
		}
	}
	return true;
}

/////////////// Drag and drop ///////////////

bool ControlWidget::OnDragDrop(int i_key, XYKeyAction i_action)
{
	YTS::XYLOGI("ControlWidget::OnDragDrop---key:%d, action:%d", i_key, i_action);
	if (CheckKeyIsOk(i_key))
	{
		YTS::XYLOGI("ControlWidget::OnDragDrop---OK");
		XYGameData* pCur = GameLogic::GetInstance()->GetCurrentObj();
		if (pCur == nullptr)
		{
			YTS::XYLOGI("ControlWidget::OnDragDrop---OK---!pCur");
			return false;
		}
		if (i_action == XYACTION_DOWN)
			return false;
		bool dragState = GameLogic::GetInstance()->GetDragstate();
		int type = pCur->mDragType;
		YTS::XYLOGI("ControlWidget::OnDragDrop---OK---dragState:%d, type:%d", dragState, type);
		if (type == 0)
			return false;
		if (mGridDatas.size() == 0)
			return false;
		if (type == 1)
		{
			if (dragState)
				OnDrop(pCur);
			else
				OnDrag(pCur);
		}
		else if (type == 2)
		{
			OnDrag(pCur);
		}
		else if (type == 3)
		{
			if (!dragState)
				return false;
			OnDrop(pCur);
		}
		YTS::XYLOGI("ControlWidget::OnDragDrop---OK---end");
		return true;
	}
	YTS::XYLOGI("ControlWidget::OnDragDrop---end");
	return false;
}

void ControlWidget::OnDrag(XYGameData* i_data)
{
	YTS::XYLOGI("ControlWidget::OnDrag---");
	if (i_data == nullptr)
		return;

	GameLogic::GetInstance()->SetDragstate(true);
	GameLogic::GetInstance()->SetDragObj(i_data);
	std::pair<double, double> center = i_data->GetHitRectCenter();
	GameLogic::GetInstance()->SendMsgDown(center);
	mDraged = i_data;
	YTS::XYLOGI("ControlWidget::OnDrag---mType:%d", i_data->mType);
	if (i_data->mType == 6 || i_data->mType == 7 || i_data->mType == 8)
	{
		XYGameData* pData = GetDropPos();
		if (pData)
		{
			std::pair<double, double> pos = pData->GetHitRectCenter();
			YTS::XYLOGI("ControlWidget::OnDrag---pData:%s", pData->ToString2().c_str());
			GameLogic::GetInstance()->SendMsgMove(Sexy::gSexyApp->mWidth / 200 + pos.first, pos.second);
			GameLogic::GetInstance()->SendMsgMove(pos.first, pos.second - Sexy::gSexyApp->mHeight / 100);
			GameLogic::GetInstance()->SendMsgMove(pos.first, pos.second);
			GameLogic::GetInstance()->SetDragObj(pData);
			GameLogic::GetInstance()->SetCurrentObj(pData);
			GameLogic::GetInstance()->MoveHandTo(pData);
		}
	}
	YTS::XYLOGI("ControlWidget::OnDrag---end");
}

void ControlWidget::OnDrop(XYGameData* i_data)
{
	YTS::XYLOGI("ControlWidget::OnDrop---");
	if (i_data == nullptr)
		return;

	GameLogic::GetInstance()->SetDragstate(false);
	GameLogic::GetInstance()->SetDragObj(nullptr);
	GameLogic::GetInstance()->SendMsgUp(i_data->GetHitRectCenter());
	mLastDropPID = i_data->mPID;
	if (mDraged && (mDraged->mType == 6 || mDraged->mType == 7 || mDraged->mType == 8))
	{
		YTS::XYLOGI("ControlWidget::OnDrop---mDraged:%p, %s", mDraged, mDraged->ToString2().c_str());
		GameLogic::GetInstance()->MoveHandTo(mDraged);
		GameLogic::GetInstance()->SetCurrentObj(mDraged);
		mDraged = nullptr;
	}
	YTS::XYLOGI("ControlWidget::OnDrop---end---mLastDropPID:%d", mLastDropPID);
}

bool ControlWidget::OnCancelDrag()
{
	YTS::XYLOGI("ControlWidget::OnCancelDrag---");
	bool dragState = GameLogic::GetInstance()->GetDragstate();
	if (dragState)
	{
		GameLogic::GetInstance()->SetDragstate(false);
		std::pair<double, double> pos = GameLogic::GetInstance()->GetHandPosLeftTop();
		if (mDraged)
		{
			int uiType = mDraged->mType;
			int plantType = mDraged->mPlantType;
			YTS::XYLOGI("ControlWidget::OnCancelDrag---mDraged:%p, uiType:%d, plantType:%d, %s", mDraged, uiType, plantType, mDraged->ToString2().c_str());
			if (uiType == 6 || uiType == 7 || uiType == 8)
			{
				GameLogic::GetInstance()->MoveHandTo(mDraged);
				GameLogic::GetInstance()->SetCurrentObj(mDraged);
				pos = mDraged->GetHitRectCenter();
				GameLogic::GetInstance()->SendMsgMove(pos);
			}
			else if (plantType & 19)
			{
				XYGameData* dragObj = GameLogic::GetInstance()->GetDragObj();
				GameLogic::GetInstance()->SetCurrentObj(dragObj);
			}
			mDraged = nullptr;
		}
		GameLogic::GetInstance()->SendMsgUp(pos);
	}
	else
	{
		YTS::XYLOGI("ControlWidget::OnCancelDrag---end");
	}
	return dragState;
}

XYGameData* ControlWidget::GetDropPos()
{
	if (mLastDropPID != 0)
	{
		YTS::XYLOGI("ControlWidget::GetDropPos---mLastDropPID:%d, mGridDatas:%d", mLastDropPID, mGridDatas.size());
		for (std::vector<XYGameData*>::iterator it = mGridDatas.begin(); it != mGridDatas.end(); ++it)
		{
			XYGameData* data = *it;
			if (data && data->mPID == mLastDropPID)
			{
				YTS::XYLOGI("ControlWidget::GetDropPos---%s", data->ToString2().c_str());
				return data;
			}
		}
	}
	YTS::XYLOGI("ControlWidget::GetDropPos---mLastDropPID:%d, mGridDatas:%d, mGridSize:%d, %d", mLastDropPID, mGridDatas.size(), mGridSize.first, mGridSize.second);
	if (mGridDatas.size() == mGridSize.first * mGridSize.second)
	{
		int index = mGridSize.second + (mGridSize.second + 1) / 2;
		if (mGridDatas.size() > index)
		{
			XYGameData* data = mGridDatas[index];
			if (data)
			{
				YTS::XYLOGI("ControlWidget::GetDropPos---index:%d---%s", index, data->ToString2().c_str());
				return data;
			}
		}
	}
	return nullptr;
}

bool ControlWidget::VectorContain(const std::vector<int>& i_vector, int i_value)
{
	for (std::vector<int>::const_iterator it = i_vector.begin(); it != i_vector.end(); ++it)
	{
		if (*it == i_value)
			return true;
	}
	return false;
}

/////////////// Tips ///////////////

void ControlWidget::ShowTips()
{
	if (!mIsTVOpt)
		return;

	long shortTime = 5000;
	long longTime = 10000;
	timeval tv;
	gettimeofday(&tv, nullptr);
	long now = tv.tv_sec % 86400 * 1000 + tv.tv_usec / 1000;
	std::string layer = GameLogic::GetInstance()->GetLayerName();
	if (layer.compare("Board") == 0)
	{
		if (!mTipsShown.test(1))
		{
			mTipsShown.set(1);
			std::string path = "/data/data/" + mPackageName + "/files/1.png";
			ShowTips("tipsPvz2Pause", true, path);
			mTipsShowTime[1] = now;
		}
		else
		{
			YTS::XYLOGI("ControlWidget::ShowTips---layer:%s, mTipsShowTime[1]:%d", layer.c_str(), mTipsShowTime[1]);
			if (mTipsShown.test(1) && mTipsShowTime[1] > 0 && now >= mTipsShowTime[1] + shortTime)
			{
				ShowTips("tipsPvz2Pause", false, "");
				mTipsShowTime[1] = 0;
			}
		}
		if (mIsBackPause)
			if (!mTipsShown.test(2))
			{
				mTipsShown.set(2);
				if (mTipsShown.test(1) && mTipsShowTime[1] > 0)
				{
					ShowTips("tipsPvz2Pause", false, "");
					mTipsShowTime[1] = 0;
				}
				std::string path = "/data/data/" + mPackageName + "/files/2.png";
				ShowTips("tipsPvz2Pause", true, path);
				mTipsShowTime[2] = now;
			}
		if (mTipsShown.test(2) && mTipsShowTime[2] > 0 && now >= mTipsShowTime[2] + shortTime)
		{
			ShowTips("tipsPvz2Pause", false, "");
			mTipsShowTime[2] = 0;
		}
	}
	else if (layer.compare("RailCart") == 0)
	{
		if (!mTipsShown.test(3))
		{
			mTipsShown.set(3);
			std::string path = "/data/data/" + mPackageName + "/files/3.png";
			ShowTips("tipsPvz2Rail", true, path);
			mTipsShowTime[3] = now;
		}
		else if (long showTime = mTipsShowTime[3])
		{
			if (showTime > 0 && now >= showTime + longTime)
			{
				ShowTips("tipsPvz2Rail", false, "");
				mTipsShowTime[3] = 0;
			}
		}
	}
	else if (layer.compare("SunBomb") == 0)
	{
		if (!mTipsShown.test(4))
		{
			mTipsShown.set(4);
			std::string path = "/data/data/" + mPackageName + "/files/4.png";
			ShowTips("tipsPvz2SunBomb", true, path);
			mTipsShowTime[4] = now;
		}
		else if (long showTime = mTipsShowTime[4])
		{
			if (showTime > 0 && now >= showTime + longTime)
			{
				ShowTips("tipsPvz2SunBomb", false, "");
				mTipsShowTime[4] = 0;
			}
		}
	}
	else if (layer.compare("Snake") == 0)
	{
		if (!mTipsShown.test(5))
		{
			mTipsShown.set(5);
			std::string path = "/data/data/" + mPackageName + "/files/5.png";
			ShowTips("tipsPvz2Snake8", true, path);
			mTipsShowTime[5] = now;
		}
		else if (long showTime = mTipsShowTime[5])
		{
			if (showTime > 0 && now >= showTime + longTime)
			{
				ShowTips("tipsPvz2Snake8", false, "");
				mTipsShowTime[5] = 0;
			}
		}
	}
	else if (layer.compare("PooyanShooter") == 0)
	{
		if (!mTipsShown.test(6))
		{
			mTipsShown.set(6);
			std::string path = "/data/data/" + mPackageName + "/files/6.png";
			ShowTips("tipsPvz2Sky10", true, path);
			mTipsShowTime[6] = now;
		}
		else if (long showTime = mTipsShowTime[6])
		{
			if (showTime > 0 && now >= showTime + longTime)
			{
				ShowTips("tipsPvz2Sky10", false, "");
				mTipsShowTime[6] = 0;
			}
		}
	}
	else
	{
		if (mTipsShown.test(1) && mTipsShowTime[1] > 0)
		{
			ShowTips("tipsPvz2Pause", false, "");
			mTipsShowTime[1] = 0;
		}
		if (mTipsShown.test(2) && mTipsShowTime[2] > 0)
		{
			ShowTips("tipsPvz2Pause", false, "");
			mTipsShowTime[2] = 0;
		}
		if (mTipsShown.test(3) && mTipsShowTime[3] > 0)
		{
			ShowTips("tipsPvz2Rail", false, "");
			mTipsShowTime[3] = 0;
		}
		if (mTipsShown.test(4) && mTipsShowTime[4] > 0)
		{
			ShowTips("tipsPvz2SunBomb", false, "");
			mTipsShowTime[4] = 0;
		}
		if (mTipsShown.test(5) && mTipsShowTime[5] > 0)
		{
			ShowTips("tipsPvz2Snake8", false, "");
			mTipsShowTime[5] = 0;
		}
		if (mTipsShown.test(6) && mTipsShowTime[6] > 0)
		{
			ShowTips("tipsPvz2Sky10", false, "");
			mTipsShowTime[6] = 0;
		}
	}
}

void ControlWidget::ShowTips(std::string i_type, bool i_show, std::string i_image)
{
	double x = Sexy::gSexyApp->mWidth * 0.5f;
	double y = Sexy::gSexyApp->mHeight * 0.5f;
	SendMsgTips(i_type.c_str(), i_show, x, y, i_image, false);
}

void ControlWidget::SendMsgTips(std::string i_type, bool i_show, double i_x, double i_y, std::string i_image, bool i_isClick)
{
	double x = i_x * mScaleX;
	double y = i_y * mScaleY;
	std::stringstream posX;
	posX << (int)x;
	std::stringstream posY;
	posY << (int)y;
	std::stringstream show;
	show << (int)i_show;
	std::stringstream isClick;
	isClick << (int)i_isClick;

	std::string message = "{\"showType\":\"" + i_type + "\",";
	message += "\"showTips\":" + show.str() + ",";
	message += "\"showPosX\":" + posX.str() + ",";
	message += "\"showPosY\":" + posY.str() + ",";
	if (!i_image.empty())
		message += "\"localImage\":\"" + i_image + "\",";
	else
		message += "\"localImage\":\"\",";
	message += "\"isClick\":" + isClick.str();
	message += "}";
	posX.str("");
	posY.str("");
	show.str("");
	isClick.str("");

	YTS::XYLOGONLINE("YsdkMsg::requestTips---%s", message.c_str());
	if (mSendMsgFunc)
		mSendMsgFunc(message);
}

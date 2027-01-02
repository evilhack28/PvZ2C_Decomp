//
//  GameHelper.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-30.
//

#include "GameHelper.h"

#include <android/log.h>
#include <bitset>
#include <sstream>
#include <stdlib.h>
#include <string.h>

#define private public
#define protected public
#include "SexyAppFramework/ButtonWidget.h"
#include "SexyAppFramework/Image.h"
#include "SexyAppFramework/SexyApp.h"
#include "SexyAppFramework/Slider.h"
#include "SexyAppFramework/Widget.h"
#include "SexyAppFramework/WidgetManager.h"
#include "SexyAppFramework/drivers/misc/iphoneos/ScrollWidget.h"
#include "PvZ/AnimationControllerHelpers.h"
#include "PvZ/Board.h"
#include "PvZ/BoardArtifactButton.h"
#include "PvZ/BoardEntity.h"
#include "PvZ/BoardTransforms.h"
#include "PvZ/CamelMinigame.h"
#include "PvZ/Collectable.h"
#include "PvZ/CollectableSun.h"
#include "PvZ/DNode/DNode.h"
#include "PvZ/DNode/DNodeWidget.h"
#include "PvZ/DNode/DScrollView.h"
#include "PvZ/DNode/DTextField.h"
#include "PvZ/DNode/DTouchListener.h"
#include "PvZ/Effect_BouncingArrow.h"
#include "PvZ/Effect_PopAnim.h"
#include "PvZ/EliminateItem.h"
#include "PvZ/EliminateModule.h"
#include "PvZ/EntityFinder.h"
#include "PvZ/GameIds.h"
#include "PvZ/GameMaskUI.h"
#include "PvZ/GridItem.h"
#include "PvZ/GridItemType.h"
#include "PvZ/LawnApp.h"
#include "PvZ/MainMenu.h"
#include "PvZ/MapEventItem.h"
#include "PvZ/MapPopupDialog.h"
#include "PvZ/NewPVPSeedBankModule.h"
#include "PvZ/NostalgiaPVZGameView.h"
#include "PvZ/PlantfoodPurchaseTutorialIntro.h"
#include "PvZ/PlantfoodTutorialIntro.h"
#include "PvZ/PlantfoodUI.h"
#include "PvZ/PlantDisplayBoard.h"
#include "PvZ/PlantLevelUpListView.h"
#include "PvZ/PlantTrialViewUI.h"
#include "PvZ/PooyanModule.h"
#include "PvZ/PooyanShooter.h"
#include "PvZ/PopAnimRig.h"
#include "PvZ/PrimeText_Game.h"
#include "PvZ/PVP/PVPMapUI.h"
#include "PvZ/PVZ2UIButton.h"
#include "PvZ/PVZDB.h"
#include "PvZ/ResourceHelpers.h"
#include "PvZ/ScaledApp.h"
#include "PvZ/SeedBankModule.h"
#include "PvZ/SeedChooser.h"
#include "PvZ/SeedPacket.h"
#include "PvZ/SettingsDialog.h"
#include "PvZ/Snake.h"
#include "PvZ/SnakeModule.h"
#include "PvZ/StandaloneEffect.h"
#include "PvZ/TodLib/TodStringFile.h"
#include "PvZ/UIEditor/UIWidgetAnim.h"
#include "PvZ/UIEditor/UIWidgetText.h"
#include "PvZ/UIHelper.h"
#include "PvZ/UIWidget.h"
#include "PvZ/UniverseMap.h"
#include "PvZ/WorldData.h"
#include "PvZ/WorldMap.h"
#include "PvZ/WorldMapCamera.h"
#include "PvZ/ZombieAirMissile.h"
#undef protected
#undef private

#include "../ThirdParty/cJSON/cJSON.h"

#include "GameLogic.h"

GameHelper* GameHelper::msGameHelper = nullptr;
static CachedUIResourcePtr<Sexy::Image> sDividerVerticalImage("IMAGE_UI_MAINMENU_MM_DIVIDER_VERTICAL");

/////////////// Lifecycle ///////////////

GameHelper::GameHelper()
{
	mShowLog = false;
	mIsTest = false;
	mIsConveyor = false;
	mIsPVP = false;
	mIsBoard = false;
	mNodeScaleX = 1.0f;
	mNodeScaleY = 1.0f;
	mNodeOffsetX = 0.0f;
	mNodeOffsetY = 0.0f;
	mLayerName = "Nomal";
	mIsTVOpt = true;
	mHasStartGameButton = false;
}

GameHelper::~GameHelper()
{
	DoClearData();
}

GameHelper* GameHelper::GetInstance()
{
	if (msGameHelper == nullptr)
		msGameHelper = new GameHelper();
	return msGameHelper;
}

/////////////// Accessors ///////////////

std::pair<std::string, std::vector<XYGameData*>> GameHelper::GetDatas()
{
	GetInstance()->DoFindAllItem(nullptr);
	std::vector<XYGameData*> datas;
	for (std::vector<XYGameData*>::iterator it = mDatas.begin(); it != mDatas.end(); it++)
	{
		XYGameData* pData = *it;
		if (pData != nullptr)
			datas.push_back(pData);
	}
	return std::pair<std::string, std::vector<XYGameData*>>(mLayerName, datas);
}

std::string GameHelper::GetLayerName()
{
	return mLayerName;
}

void GameHelper::SetTVOpt(bool i_isTVOpt)
{
	mIsTVOpt = i_isTVOpt;
}

void GameHelper::Test()
{
	PrintLog("---TEST---");
	if (mIsTest)
	{
		mIsTest = false;
		PrintLog("---TEST---end");
	}
}

/////////////// Find ///////////////

bool GameHelper::DoFindAllItem(Sexy::Graphics* g)
{
	PrintLog("---DoFindAllItem---m_mainMenu:%p, m_dialog:%p", gLawnApp->m_mainMenu, gLawnApp->m_dialog);
	PrintLog("---DoFindAllItem---m_isNewUser:%d, m_bShownNotice_:%d", gLawnApp->m_isNewUser, gLawnApp->m_bShownNotice_);
	DoClearData();
	DoRemoveSettings(g);
	DoFindArrowGuide(g);
	Sexy::Rect rectParent = GetLastRectParent();
	mRectParents.push_back(rectParent);
	Sexy::WidgetManager* manager = Sexy::gSexyApp->mWidgetManager;
	int flags = manager->mWidgetFlags;
	Sexy::ModFlags(flags, manager->mWidgetFlagsMod);
	std::vector<Sexy::Rect> rects;
	std::vector<Sexy::Rect> rectUncle = GetLastRectUncle();
	bool hasUncle = false;
	bool isMask = false;
	Sexy::WidgetList::const_reverse_iterator it = manager->mWidgets.rbegin(), end = manager->mWidgets.rend();
	while (it != end)
	{
		Sexy::Widget* widget = *it;
		if (widget != nullptr)
		{
			int widgetFlags = flags;
			Sexy::ModFlags(widgetFlags, widget->mWidgetFlagsMod);
			if (!(widgetFlags & Sexy::WIDGETFLAGS_ALLOW_MOUSE) || !widget->mVisible || widget->mZOrder == 999999998)
			{
				++it;
				continue;
			}
			Sexy::Rect rect = GetHitRect(widget);
			if (widget->mClip)
			{
				Sexy::Rect visibleRect = rectParent.Intersection(rect);
				if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
				{
					mRectParents.push_back(visibleRect);
					isMask = DoFindAllWidget(widget, widgetFlags, g);
					mRectParents.pop_back();
				}
			}
			else
			{
				mRectParents.push_back(rectParent);
				isMask = DoFindAllWidget(widget, widgetFlags, g);
				mRectParents.pop_back();
			}
			rects.push_back(rect);
			if (!hasUncle)
			{
				mRectUncles.push_back(rects);
				hasUncle = true;
			}
		}
		if (isMask)
			break;
		++it;
	}
	if (hasUncle)
		mRectUncles.pop_back();
	mRectParents.pop_back();
	PrintLog("---DoFindAllItem---DoArrangeData---%d", mDatas.size());
	DoDrawAll(g);
	PrintLog("---DoFindAllItem---end---%d", mDatas.size());
	PrintLog("---DoFindAllItem---end---mLayerName:%s", mLayerName.c_str());
	return isMask;
}

bool GameHelper::DoFindAllWidget(Sexy::Widget* i_widget, int i_depth, Sexy::Graphics* g)
{
	PrintLog("---DoFindAllWidget---0");
	if (i_widget == nullptr)
	{
		PrintLog("---DoFindAllWidget---0---root == nullptr");
		return false;
	}
	PrintLog(i_widget, ANDROID_LOG_DEBUG);
	if (!i_widget->mVisible)
	{
		PrintLog("---DoFindAllWidget---0---!mVisible");
		return false;
	}
	std::string className = i_widget->GetClass()->GetName();
	if (className.compare("UIScrollWidgetComponent") == 0)
	{
		PrintLog("---DoFindAllWidget---0---UIScrollWidgetComponent");
		std::string hashID = GetHashID(i_widget);
		if (hashID.compare("1085963499") == 0)
		{
			PrintLog("---DoFindAllWidget---0---特殊处理  主界面左下角展示滑动列表");
			Sexy::Rect rect = GetHitRect(i_widget);
			AddData(hashID, (long)i_widget, rect, rect, XYUI_NOMAL, g, "");
			return false;
		}
	}
	else if (className.compare("ButtonWidget") == 0)
	{
		Sexy::ButtonWidget* button = i_widget->CastChecked<Sexy::ButtonWidget>();
		const SexyString& label = button->mLabel == L"" ? L"NULL" : button->mLabel;
		std::string text = Sexy::SexyStringToUTF8String(label);
		if (text.compare("开始游戏") == 0)
			mLayerName = "LoginUI";
		else if (text.compare("返回地图") == 0 || text.compare("保存并退出") == 0)
			mLayerName = "Pause";
		if (i_widget->mParent != nullptr)
		{
			std::string parentName = i_widget->mParent->GetClass()->GetName();
			if (parentName.compare("Widget") == 0)
			{
				Sexy::Widget* parent = (Sexy::Widget*)i_widget->mParent;
				if (parent->mWidgetType.compare("Widget") == 0 && parent->mWidgetName.compare("ButtonContainer") == 0)
				{
					PrintLog("---DoFindAllWidget---0---特殊处理 潘妮纪行 过滤多余点");
					PrintLog(i_widget, ANDROID_LOG_INFO);
					AddData(i_widget, g);
					return false;
				}
			}
		}
		if (i_widget->mWidgetManager != nullptr && i_widget->mParent == i_widget->mWidgetManager->mFocusWidget)
		{
			if (CheckButtonWidgetIsPVZ2UIButton(button))
			{
				PrintLog("---DoFindAllWidget---0---特殊处理 PVZ2UIButton---");
				PVZ2UIButton* uiButton = button->CastChecked<PVZ2UIButton>();
				PrintLog("---DoFindAllWidget---0---特殊处理 m_imageType:%d", uiButton->m_normalImage.m_imageType);
				if (uiButton->m_normalImage.m_imageType == PVZ2UIIMAGE_SINGLE_STRETCHED)
				{
					PrintLog("---DoFindAllWidget---0---特殊处理 m_normalImage");
					Sexy::Image* image = uiButton->m_normalImage.m_singleImage;
					if (image != nullptr)
					{
						PrintLog("---DoFindAllWidget---0---特殊处理 mFilePath:%s", image->mFilePath.c_str());
						if (image->mFilePath.compare("images\\1200\\UIActive\\UI\\hud_worldmap\\new_pvp_icon") != 0 && image->mFilePath.compare("images\\1200\\UIActive\\UI\\hud_worldmap\\activity_home_special_event") == 0)
							i_widget->SetVisible(false);
					}
				}
			}
		}
	}
	else if (className.compare("Widget") == 0)
	{
		if (i_widget->mWidgetName.compare("Widget_ZombieMain") == 0)
		{
			mLayerName = "Widget_ZombieMain";
		}
		else if (i_widget->mWidgetName.compare("UIText_0") == 0)
		{
			if (i_widget->mWidgetType.compare("UIText") == 0)
			{
				const SexyString& str = ((UIWidgetText*)i_widget)->GetString();
				const SexyString& label = str == L"" ? L"NULL" : str;
				std::string text = Sexy::SexyStringToUTF8String(label);
				if (text.compare("潘妮纪行") == 0)
				{
					mLayerName = "Widget_PanNiJiXing";
					PrintLog("---DoFindAllWidget---0---特殊处理 潘妮纪行---mLayerName:%s", mLayerName.c_str());
				}
				else if (text.compare("公告") == 0)
				{
					PrintLog("---DoFindAllWidget---0---公告:%p", i_widget->mParent->mParent);
					mLayerName = "Widget_Gonggao";
				}
			}
		}
	}
	Sexy::Rect rectParent = GetLastRectParent();
	Sexy::Rect rect = GetHitRect(i_widget);
	bool belowModal = false;
	bool hasUncle = false;
	std::vector<Sexy::Rect> rects;
	std::vector<Sexy::Rect> rectUncle = GetLastRectUncle();
	Sexy::ModFlags(i_depth, i_widget->mWidgetFlagsMod);
	bool isMask = false;
	Sexy::WidgetList::const_reverse_iterator it = i_widget->mWidgets.rbegin(), end = i_widget->mWidgets.rend();
	while (it != end)
	{
		Sexy::Widget* widget = *it;
		if (widget == nullptr)
		{
			PrintLog("---DoFindAllWidget---0---wg == nullptr");
			++it;
			continue;
		}
		int flags = i_depth;
		Sexy::ModFlags(flags, widget->mWidgetFlagsMod);
		if (belowModal)
			Sexy::ModFlags(flags, i_widget->mWidgetManager->mBelowModalFlagsMod);
		if (flags & Sexy::WIDGETFLAGS_ALLOW_MOUSE)
		{
			if (widget->mVisible)
			{
				Sexy::Rect widgetRect = GetHitRect(widget);
				if (widget->mClip)
				{
					Sexy::Rect visibleRect = rectParent.Intersection(widgetRect);
					if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
					{
						mRectParents.push_back(visibleRect);
						isMask = DoFindAllWidget(widget, flags, g);
						mRectParents.pop_back();
					}
				}
				else
				{
					mRectParents.push_back(rectParent);
					isMask = DoFindAllWidget(widget, flags, g);
					mRectParents.pop_back();
				}
				if (widget->mMouseVisible)
				{
					rects.push_back(widgetRect);
					if (!hasUncle)
					{
						hasUncle = true;
						mRectUncles.push_back(rects);
					}
				}
				if (isMask)
					break;
			}
			else
			{
				PrintLog("---DoFindAllWidget---0---!mVisible");
			}
		}
		else
		{
			PrintLog("---DoFindAllWidget---0---!WIDGETFLAGS_ALLOW_MOUSE");
		}
		if (widget == widget->mWidgetManager->mBaseModalWidget && widget->mVisible)
			belowModal = true;
		++it;
	}
	if (hasUncle)
		mRectUncles.pop_back();
	if (isMask)
	{
		PrintLog("---DoFindAllWidget---0---isMask---1");
		return true;
	}
	if (i_widget->mMouseVisible)
	{
		LawnApp* lawnApp = gLawnApp;
		if (i_widget == lawnApp->GetPlantTrialView())
		{
			PrintLog("---DoFindAllWidget---0---GetPlantTrialView");
			DoFindPlantTrialViewUI(i_widget->CastChecked<PlantTrialViewUI>(), g);
			return true;
		}
		if (i_widget == lawnApp->GetGameMaskUI())
		{
			PrintLog("---DoFindAllWidget---0---GameMaskUI");
			DoFindGameMaskUI(i_widget->CastChecked<GameMaskUI>(), g);
			return true;
		}
		if (i_widget == lawnApp->GetPVPMapUI())
		{
			PrintLog("---DoFindAllWidget---0---GetPVPMapUI");
			DoFindPVPMapUI(i_widget->CastChecked<PVPMapUI>(), g);
			isMask = true;
		}
		else if (i_widget == lawnApp->GetPVZ2Dialog())
		{
			PrintLog("---DoFindAllWidget---0---GetPVZ2Dialog");
			PVZ2UIDialog* dialog = i_widget->CastChecked<PVZ2UIDialog>();
			if (dialog != nullptr && dialog->mVisible && dialog->m_buttonList != nullptr)
			{
				Sexy::Widget* buttonList = dialog->m_buttonList;
				if (buttonList->mClip)
				{
					Sexy::Rect visibleRect = rectParent.Intersection(rect);
					if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
					{
						mRectParents.push_back(visibleRect);
						isMask = DoFindAllWidget(buttonList, i_depth, g);
						mRectParents.pop_back();
					}
				}
				else
				{
					mRectParents.push_back(rectParent);
					isMask = DoFindAllWidget(buttonList, i_depth, g);
					mRectParents.pop_back();
				}
			}
		}
		else if (i_widget == lawnApp->GetNostalgiaPVZGameView())
		{
			PrintLog("---DoFindAllWidget---0---GetNostalgiaPVZGameView");
			DoFindNostalgiaPVZGameViewUI(i_widget->CastChecked<NostalgiaPVZGameView>(), g);
			isMask = true;
		}
		else if (className.compare("WorldMap") == 0)
		{
			PrintLog(i_widget, ANDROID_LOG_DEBUG);
			DoFindWorldMap(i_widget->CastChecked<WorldMap>(), g);
			isMask = true;
		}
		else if (className.compare("Board") == 0)
		{
			DoFindBoard(i_widget->CastChecked<Board>(), g);
			isMask = true;
		}
		else if (className.compare("UniverseMap") == 0)
		{
			UniverseMap* universeMap = i_widget->CastChecked<UniverseMap>();
			if (universeMap != nullptr && universeMap->IsActived())
			{
				DoFindUniverseMap(universeMap, g);
				isMask = true;
			}
		}
		else if (className.compare("DNodeWidget") == 0)
		{
			DNodeWidget* nodeWidget = i_widget->CastChecked<DNodeWidget>();
			if (nodeWidget != nullptr)
			{
				PrintLog("---DoFindAllWidget---0---DNodeWidget");
				PrintLog(nodeWidget, ANDROID_LOG_INFO);
				DTransformNode* mainNode = nodeWidget->mainNode;
				PrintLog(mainNode, ANDROID_LOG_INFO);
				Sexy::FRect nodeRect = mainNode->getContextRect();
				mNodeScaleX = nodeWidget->mWidth / nodeRect.mWidth;
				mNodeScaleY = nodeWidget->mHeight / nodeRect.mHeight;
				mNodeOffsetX = rect.mX;
				mNodeOffsetY = rect.mY;
				PrintLog("---DoFindAllWidget---0---DNodeWidget---rect:%d,%d,%d,%d", rect.mX, rect.mY, rect.mWidth, rect.mHeight);
				PrintLog("---DoFindAllWidget---0---DNodeWidget---mainNode:%f,%f,%f,%f", nodeRect.mX, nodeRect.mY, nodeRect.mWidth, nodeRect.mHeight);
				PrintLog("---DoFindAllWidget---0---DNodeWidget---mainNode INV_S:%f,%f,%f,%f", S(nodeRect.mX), S(nodeRect.mY), S(nodeRect.mWidth), S(nodeRect.mHeight));
				PrintLog("---DoFindAllWidget---0---DNodeWidget---m_transformNodeScaleX:%f, m_transformNodeScaleY:%f", mNodeScaleX, mNodeScaleY);
				mRectParents.push_back(rect);
				isMask = DoFindAllNode(mainNode, g);
				mRectParents.pop_back();
			}
		}
		else if (className.compare("ScrollWidget") == 0 || className.compare("PVZ2UIScrollingWidget") == 0)
		{
			PrintLog("---DoFindAllWidget---0---ScrollWidget");
			DoFindScrollWidget(i_widget->CastChecked<Sexy::ScrollWidget>(), g);
			PrintLog("---DoFindAllWidget---0---ScrollWidget---end");
		}
		else if (className.compare("JoustLandingScreenTopHUD") == 0)
		{
			PrintLog("---DoFindAllWidget---0---JoustLandingScreenTopHUD");
			isMask = DoFindUIWidgets(g);
		}
		if (CheckMaskPanel(i_widget))
		{
			PrintLog("---DoFindAllWidget---0---isMask---2");
			PrintLog(i_widget, ANDROID_LOG_INFO);
			isMask = true;
		}
		else
		{
			if (CheckRectIn(rectUncle, rect))
			{
				PrintLog("---DoFindAllWidget---0---CheckRectIn---rectUncle");
			}
			else if (!CheckRectIn(rectParent, rect))
			{
				PrintLog("---DoFindAllWidget---0---!CheckRectIn---rectParent");
			}
			else if (!CheckRectNeeded(rect))
			{
				PrintLog("---DoFindAllWidget---0---!CheckRectNeeded");
			}
			else if (i_widget->mDisabled)
			{
				PrintLog("---DoFindAllWidget---0---mDisabled");
			}
			else if (!CheckUnnecessary(i_widget))
			{
				PrintLog(i_widget, ANDROID_LOG_INFO);
				AddData(i_widget, g);
			}
			else
			{
				PrintLog("---DoFindAllWidget---0---!CheckUnnecessary");
			}
			PrintLog("---DoFindAllWidget---0---end");
		}
	}
	else
	{
		PrintLog("---DoFindAllWidget---0---!mMouseVisible");
	}
	return isMask;
}

bool GameHelper::DoFindAllWidget(Sexy::Widget* i_widget, Sexy::Graphics* g)
{
	PrintLog("---DoFindAllWidget---1");
	if (i_widget == nullptr)
		return false;
	if (!i_widget->mVisible)
	{
		PrintLog("---DoFindAllWidget---1---!mVisible");
		return false;
	}
	std::string className = i_widget->GetClass()->GetName();
	if (className.compare("ScrollWidget") == 0 || className.compare("PVZ2UIScrollingWidget") == 0)
	{
		PrintLog("---DoFindAllWidget---1---ScrollWidget");
		DoFindScrollWidget(i_widget->CastChecked<Sexy::ScrollWidget>(), g);
		PrintLog("---DoFindAllWidget---1---ScrollWidget---end");
		return false;
	}
	Sexy::Rect rectParent = GetLastRectParent();
	Sexy::Rect rect = GetHitRect(i_widget);
	bool isMask = false;
	Sexy::WidgetList::const_reverse_iterator it = i_widget->mWidgets.rbegin(), end = i_widget->mWidgets.rend();
	while (it != end)
	{
		Sexy::Widget* child = *it;
		if (child == nullptr)
		{
			++it;
			continue;
		}
		if (child->mVisible)
		{
			Sexy::Rect childRect = GetHitRect(child);
			if (child->mClip)
			{
				Sexy::Rect visibleRect = rectParent.Intersection(childRect);
				if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
				{
					mRectParents.push_back(visibleRect);
					isMask = DoFindAllWidget(child, g);
					mRectParents.pop_back();
				}
			}
			else
			{
				mRectParents.push_back(rectParent);
				isMask = DoFindAllWidget(child, g);
				mRectParents.pop_back();
			}
			if (isMask)
				break;
		}
		++it;
	}
	PrintLog(i_widget, ANDROID_LOG_DEBUG);
	if (!CheckRectIn(rectParent, rect))
	{
		PrintLog("---DoFindAllWidget---1---!CheckRectIn");
		return isMask;
	}
	if (isMask)
	{
		PrintLog("---DoFindAllWidget---1---isMask---1");
		return true;
	}
	if (CheckMaskPanel(i_widget))
	{
		PrintLog("---DoFindAllWidget---1---CheckMaskPanel");
		return true;
	}
	if (!CheckRectNeeded(rect))
	{
		PrintLog("---DoFindAllWidget---1---!CheckRectNeeded");
	}
	else if (!i_widget->mMouseVisible)
	{
		PrintLog("---DoFindAllWidget---1---!mMouseVisible");
	}
	else if (i_widget->mDisabled)
	{
		PrintLog("---DoFindAllWidget---1---mDisabled");
	}
	else if (!CheckUnnecessary(i_widget))
	{
		AddData(i_widget, g);
		PrintLog(i_widget, ANDROID_LOG_INFO);
	}
	else
	{
		PrintLog("---DoFindAllWidget---1---!CheckUnnecessary");
	}
	return false;
}

bool GameHelper::DoFindAllNode(DTransformNode* i_node, Sexy::Graphics* g)
{
	PrintLog("---DoFindAllNode---");
	if (i_node == nullptr)
		return false;
	if (!i_node->isVisible())
	{
		PrintLog("---DoFindAllNode---!isVisible");
		return false;
	}
	Sexy::Rect rectParent = GetLastRectParent();
	Sexy::Rect rect = GetHitRect(i_node);
	std::string name = i_node->getName();
	if (name.compare("scrollView") == 0)
		return DoFindDScrollView((DScrollView*)i_node, g);
	std::vector<Sexy::Rect> rects;
	std::vector<Sexy::Rect> rectUncle = GetLastRectUncle();
	i_node->getChildrenCount();
	DArray<DTransformNode*> children = i_node->getChildren();
	bool isMask = false;
	for (DArray<DTransformNode*>::reverse_iterator it = children.rbegin(); it != children.rend(); it++)
	{
		DTransformNode* child = *it;
		if (!child->isVisible())
			continue;
		Sexy::Rect childRect = GetHitRect(child);
		isMask = DoFindAllNode(child, g);
		if (isMask)
			break;
	}
	if (isMask)
	{
		PrintLog("---DoFindAllNode---isMask");
		return true;
	}
	DTouchEventDispatcher* dispatcher = i_node->getTouchDispatcher();
	if (dispatcher == nullptr || dispatcher->m_touchListeners.size() == 0)
	{
		PrintLog("---DoFindAllNode---!getTouchDispatcher");
	}
	else if (CheckRectIn(rectUncle, rect))
	{
		PrintLog("---DoFindAllNode---CheckRectIn---rectUncle");
	}
	else if (!CheckRectNeeded(rect))
	{
		PrintLog("---DoFindAllNode---!CheckRectNeeded");
	}
	else if (!CheckUnnecessary(i_node))
	{
		AddData(i_node, g);
		PrintLog(i_node, ANDROID_LOG_INFO);
	}
	else
	{
		PrintLog("---DoFindAllNode---!CheckUnnecessary");
	}
	PrintLog(i_node, ANDROID_LOG_DEBUG);
	if (CheckMaskPanel(i_node))
	{
		PrintLog("---DoFindAllNode---CheckMaskPanel---isMask");
		return true;
	}
	return false;
}

void GameHelper::DoFindScrollWidget(Sexy::ScrollWidget* i_widget, Sexy::Graphics* g)
{
	PrintLog("---DoFindScrollWidget---start---");
	if (i_widget == nullptr || !i_widget->mVisible)
		return;
	Sexy::Rect rectParent = GetLastRectParent();
	Sexy::Rect rect = GetHitRect(i_widget);
	std::string className = i_widget->GetClass()->GetName();
	if (className.compare("PVZ2UIScrollingWidget") == 0)
		rect.mX = rect.mX - INV_S(20);
	std::string hashID = GetHashID(i_widget);
	XYScrollType scrollType = (XYScrollType)i_widget->mScrollPractical;
	Sexy::Widget* client = i_widget->GetClientWidget();
	Sexy::Rect containerRect = rect;
	if (client != nullptr)
	{
		PrintLog("---DoFindScrollWidget---client");
		PrintLog(client, ANDROID_LOG_DEBUG);
		PrintLog("---DoFindScrollWidget---client---end");
		containerRect = GetHitRect(client);
		mRectParents.push_back(rect);
		std::string clientName = client->GetClass()->GetName();
		bool isUniverse = false;
		if (clientName.compare("UniverseScrollingArea") == 0)
			isUniverse = true;
		if (!isUniverse)
		{
			PrintLog("---DoFindScrollWidget---AddDataScroll---hashID:%s", hashID.c_str());
			XYGameData* pData = AddDataScroll(hashID, (long)i_widget, rect, containerRect, scrollType, g);
			mScrollDatas.push_back(pData);
		}
		for (Sexy::WidgetList::const_reverse_iterator it = client->mWidgets.rbegin(), end = client->mWidgets.rend(); it != end; ++it)
		{
			Sexy::Widget* widget = *it;
			if (widget != nullptr)
				DoFindAllWidget(widget, g);
		}
		if (!isUniverse)
			mScrollDatas.pop_back();
		mRectParents.pop_back();
	}
	PrintLog("---DoFindScrollWidget---end---");
}

bool GameHelper::DoFindDScrollView(DScrollView* i_scrollView, Sexy::Graphics* g)
{
	PrintLog("---DoFindDScrollView---");
	if (i_scrollView == nullptr)
		return false;
	if (!i_scrollView->isVisible())
		return false;
	Sexy::Rect rect = GetHitRect(i_scrollView);
	Sexy::Rect rectParent = GetLastRectParent();
	std::string hashID = GetHashID(i_scrollView);
	Sexy::Rect containerRect = rect;
	DScrollView::Direction direction = i_scrollView->getDirection();
	bool isMask = false;
	DTouchLayer* container = i_scrollView->getContainer();
	if (container != nullptr)
	{
		containerRect = GetHitRect(container);
		PrintLog("---DoFindDScrollView---AddDataScroll---DScrollView---hashID:%s", hashID.c_str());
		XYGameData* pData = AddDataScroll(hashID, (long)i_scrollView, rect, containerRect, (XYScrollType)((int)direction + 1), g);
		mScrollDatas.push_back(pData);
		DArray<DTransformNode*> children = container->getChildren();
		for (DArray<DTransformNode*>::reverse_iterator it = children.rbegin(); it != children.rend(); it++)
		{
			DTransformNode* child = *it;
			if (child->isVisible())
			{
				Sexy::Rect visibleRect = rectParent.Intersection(rect);
				if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
				{
					mRectParents.push_back(visibleRect);
					isMask = DoFindDScrollItem(child, g);
					mRectParents.pop_back();
				}
			}
			if (isMask)
				break;
		}
		mScrollDatas.pop_back();
		PrintLog(container, ANDROID_LOG_DEBUG);
	}
	PrintLog(i_scrollView, ANDROID_LOG_DEBUG);
	if (!CheckRectNeeded(rect))
	{
		PrintLog("---DoFindDScrollView---!CheckRectNeeded");
	}
	else if (!CheckRectIn(rectParent, rect))
	{
		PrintLog("---DoFindDScrollView---!Contains");
	}
	else if (!CheckUnnecessary(i_scrollView))
	{
		AddData(i_scrollView, g);
		PrintLog(i_scrollView, ANDROID_LOG_INFO);
	}
	else
	{
		PrintLog("---DoFindDScrollView---!CheckUnnecessary");
	}
	return isMask;
}

bool GameHelper::DoFindDScrollItem(DTransformNode* i_node, Sexy::Graphics* g)
{
	PrintLog("---DoFindDScrollItem---");
	if (i_node == nullptr)
		return false;
	Sexy::Rect rect = GetHitRect(i_node);
	Sexy::Rect rectParent = GetLastRectParent();
	std::string name = i_node->getName();
	bool isMask = false;
	if (name.compare("scrollView") == 0)
	{
		Sexy::Rect visibleRect = rectParent.Intersection(rect);
		if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
		{
			mRectParents.push_back(visibleRect);
			isMask = DoFindDScrollView((DScrollView*)i_node, g);
			mRectParents.pop_back();
		}
		return isMask;
	}
	i_node->getChildrenCount();
	DArray<DTransformNode*> children = i_node->getChildren();
	for (DArray<DTransformNode*>::reverse_iterator it = children.rbegin(); it != children.rend(); it++)
	{
		DTransformNode* child = *it;
		if (child->isVisible())
		{
			Sexy::Rect visibleRect = rectParent.Intersection(rect);
			if (visibleRect.mWidth > 0 && visibleRect.mHeight > 0)
			{
				mRectParents.push_back(visibleRect);
				isMask = DoFindDScrollItem(child, g);
				mRectParents.pop_back();
			}
		}
		if (isMask)
			break;
	}
	PrintLog(i_node, ANDROID_LOG_DEBUG);
	if (!i_node->isVisible())
	{
		PrintLog("---DoFindDScrollItem---!isVisible");
		return false;
	}
	if (isMask)
	{
		PrintLog("---DoFindDScrollItem---isMask");
		return true;
	}
	if (!CheckRectNeeded(rect))
	{
		PrintLog("---DoFindDScrollItem---!CheckRectNeeded");
	}
	else if (!CheckRectIn(rectParent, rect))
	{
		PrintLog("---DoFindDScrollItem---!Contains");
	}
	else if (!CheckUnnecessary(i_node))
	{
		AddData(i_node, g);
		PrintLog(i_node, ANDROID_LOG_INFO);
	}
	else
	{
		PrintLog("---DoFindDScrollItem---!CheckUnnecessary");
	}
	if (CheckMaskPanel(i_node))
	{
		PrintLog("---DoFindDScrollItem---CheckMaskPanel---isMask");
		return true;
	}
	return false;
}

void GameHelper::DoFindWorldMap(WorldMap* i_worldMap, Sexy::Graphics* g)
{
	PrintLog("---DoFindWorldMap---");
	if (i_worldMap == nullptr || !i_worldMap->mVisible)
		return;
	if (DoFindUIWidgets(g))
		return;

	std::vector<Sexy::Rect> rectUncle = GetLastRectUncle();
	Sexy::Rect rectScreen = GetFullScreenRect();
	Sexy::Rect worldRect = i_worldMap->GetWorldBoundingRect();
	WorldMapCamera* camera = i_worldMap->GetCamera();
	Sexy::SexyVector2 cameraPos = i_worldMap->GetCameraPosition();
	Sexy::Rect popupRect;
	MapPopupDialog* popup = i_worldMap->m_popupDialog;
	if (popup != nullptr && popup->IsVisible())
	{
		int width = popup->m_width;
		int height = popup->m_height;
		Sexy::Point location = popup->m_location;
		Sexy::FPoint pos = TransformWorldMapPointToScreen(camera, cameraPos, (float)location.mX + (float)i_worldMap->mX, (float)location.mY + (float)i_worldMap->mY);
		popupRect = Sexy::Rect((int)pos.mX, (int)pos.mY, width, height);
		if (popup->m_okayButton != nullptr && popup->m_okayButton->mVisible && popup->m_okayButton->mMouseVisible)
		{
			Sexy::Point absPos = popup->m_okayButton->GetAbsPos();
			Sexy::FPoint buttonPos = TransformWorldMapPointToScreen(camera, cameraPos, absPos.mX, absPos.mY);
			Sexy::Rect buttonRect((int)buttonPos.mX, (int)buttonPos.mY, popup->m_okayButton->mWidth, popup->m_okayButton->mHeight);
			XYUIType type = (XYUIType)CheckCloseUI(popup->m_okayButton);
			std::string hashID = GetHashID(popup->m_okayButton);
			PrintLog("---DoFindWorldMap---AddData---MapPopupDialog---hashID:%s", hashID.c_str());
			AddData(hashID, (long)popup->m_okayButton, buttonRect, buttonRect, type, g, "");
			PrintLog(popup->m_okayButton, ANDROID_LOG_INFO);
		}
		rectUncle.push_back(popupRect);
	}
	PrintLog("---DoFindWorldMap--- WorldData");
	WorldData* worldData = i_worldMap->GetCurrentWorld();
	if (worldData != nullptr)
	{
		Sexy::Rect boundingRect = worldData->m_boundingRect;
		Sexy::Rect scaledRect = S(boundingRect);
		PrintLog("---DoFindWorldMap---m_boundingRect:(%d,%d,%d,%d)=>(%d,%d,%d,%d)", boundingRect.mX, boundingRect.mY, boundingRect.mWidth, boundingRect.mHeight, scaledRect.mX, scaledRect.mY, scaledRect.mWidth, scaledRect.mHeight);
		std::string hashID = GetHashID(i_worldMap);
		PrintLog("---DoFindWorldMap---cameraPos:%f,%f=>%f,%f", cameraPos.x, cameraPos.y, S(cameraPos.x), S(cameraPos.y));
		Sexy::Rect contentRect((int)(i_worldMap->mX + (scaledRect.mX - cameraPos.x)), (int)(i_worldMap->mY + (scaledRect.mY - cameraPos.y)), scaledRect.mWidth, scaledRect.mHeight);
		PrintLog("---DoFindWorldMap---contentRect:%d,%d,%d,%d", contentRect.mX, contentRect.mY, contentRect.mWidth, contentRect.mHeight);
		mLayerName = "MainUI";
		PrintLog("---DoFindWorldMap---AddDataScroll---WorldData---hashID:%s", hashID.c_str());
		XYGameData* pData = AddDataScroll(hashID, (long)i_worldMap, Sexy::Rect(0, 0, Sexy::gSexyApp->mWidth, Sexy::gSexyApp->mHeight), contentRect, XYSCROLL_HORIZONTAL, g);
		mScrollDatas.push_back(pData);
		std::vector<MapEventItem> events = worldData->m_eventList;
		for (int i = 0; i < events.size(); i++)
		{
			MapEventItem item = events.at(i);
			float scaleX = item.GetScaleX();
			float scaleY = item.GetScaleY();
			Sexy::ImagePtr image = nullptr;
			Sexy::Point offset;
			int width = 100;
			int height = 100;
			item.GetImageData(image, offset);
			if (image.IsValid())
			{
				width = image.GetPtr()->GetWidth() * scaleX;
				height = image.GetPtr()->GetHeight() * scaleY;
			}
			PrintLog("---DoFindWorldMap---MapEventItem---hasImage:%d, m_drawLayer:%d", item.HasImageData(), item.m_drawLayer);
			const Sexy::SexyVector2& itemPos = item.GetPosition();
			Sexy::FPoint pos = TransformWorldMapPointToScreen(camera, cameraPos, S(itemPos.x), S(itemPos.y));
			Sexy::Rect rect((int)(pos.mX - width / 2), (int)(pos.mY - height / 2), width, height);
			if (item.IsVisible() && item.m_drawLayer >= 0)
			{
				if (CheckRectIn(rectUncle, rect))
				{
					PrintLog("---DoFindWorldMap---CheckRectIn---rectUncle---关卡---");
				}
				else if (!CheckRectIn(rectScreen, rect))
				{
					PrintLog("---DoFindWorldMap---!CheckRectIn---关卡");
				}
				else if (!CheckRectNeeded(rect))
				{
					PrintLog("---DoFindWorldMap---!CheckRectNeeded");
				}
				else
				{
					std::string itemHash = GetHashID(&item);
					PrintLog("---DoFindWorldMap---AddData---关卡---hashid:%s", itemHash.c_str());
					AddData(itemHash, atoi(itemHash.c_str()), rect, rect, XYUI_NOMAL, g, "");
				}
			}
		}
		mScrollDatas.pop_back();
	}
}

void GameHelper::DoFindUniverseMap(UniverseMap* i_universeMap, Sexy::Graphics* g)
{
	PrintLog("---DoFindUniverseMap---");
	if (i_universeMap != nullptr && i_universeMap->mVisible)
		DoFindUIWidgets(g);
}

bool GameHelper::DoFindUIWidgets(Sexy::Graphics* g)
{
	PrintLog("---DoFindUIWidgets---");
	std::vector<Sexy::Rect> rectUncle = GetLastRectUncle();
	Sexy::Rect rectParent = GetFullScreenRect();
	UIWidget* screen = UIWidget::GetWidgetBySheetName("UIScreen");
	if (screen == nullptr)
	{
		PrintLog("---DoFindUIWidgets---UIScreen==null");
		return false;
	}
	return DoFindUIWidgets(screen, g);
}

void GameHelper::DoFindSeedChooser(SeedChooser* i_seedChooser, Sexy::Graphics* g)
{
	if (i_seedChooser == nullptr)
		return;
	PrintLog("---DoFindSeedChooser---");
	if (!i_seedChooser->IsVisible())
		return;
	PrintLog(i_seedChooser, ANDROID_LOG_INFO);
	Sexy::Widget* widget = i_seedChooser->m_buttonReady;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	PVZ2UIButton* buttonReset = i_seedChooser->m_buttonReset;
	if (buttonReset != nullptr && buttonReset->mVisible && buttonReset->mMouseVisible)
	{
		PrintLog("---DoFindSeedChooser---m_buttonReset");
		Sexy::Rect contentsRect = buttonReset->getContentsRect();
		PrintLog("---DoFindSeedChooser---m_buttonReset---rect:%d,%d,%d,%d", contentsRect.mX, contentsRect.mY, contentsRect.mWidth, contentsRect.mHeight);
		Sexy::Rect rect = GetHitRect(buttonReset);
		std::string hashID = GetHashID(buttonReset);
		rect.mWidth = INV_S(rect.mWidth);
		rect.mHeight = INV_S(rect.mHeight);
		AddData(hashID, (long)buttonReset, rect, rect, XYUI_NOMAL, g, "");
		PrintLog(buttonReset, ANDROID_LOG_INFO);
	}
	widget = i_seedChooser->m_buttonFavorite;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	widget = i_seedChooser->m_buttonArtifactDetails;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	widget = i_seedChooser->m_buttonBuyPlant;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	widget = i_seedChooser->m_unk238;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	widget = i_seedChooser->m_unk268;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	widget = i_seedChooser->m_seedInfoWidget;
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog(widget, ANDROID_LOG_INFO);
	}
	if (!i_seedChooser->m_hideChooser)
	{
		std::string hashID = GetHashID(i_seedChooser);
		int pid = atoi(hashID.c_str());
		Sexy::Rect areaRect = i_seedChooser->m_seedPacketArea;
		Sexy::Rect tabRect = i_seedChooser->m_tabFrameRect;
		PrintLog("---DoFindSeedChooser---m_scrollArea:%d, m_scrollOffset:%d, m_pvz1Segmentation:%d", i_seedChooser->m_scrollArea, i_seedChooser->m_scrollOffset, i_seedChooser->m_pvz1Segmentation);
		areaRect.mX = areaRect.mX + tabRect.mX;
		areaRect.mY = areaRect.mY + tabRect.mY;
		Sexy::Rect containerRect = areaRect;
		containerRect.mHeight = containerRect.mHeight + i_seedChooser->m_scrollArea;
		containerRect.mY = containerRect.mY - i_seedChooser->m_scrollOffset;
		std::vector<ChooserPacketData> chooserPackets = i_seedChooser->m_chooserPackets;
		if (chooserPackets.size() > 0)
		{
			PrintLog("---DoFindSeedChooser---AddDataScroll---ChooserPacketVector---hashID:%s", hashID.c_str());
			XYGameData* pData = AddDataScroll(hashID, pid, areaRect, containerRect, XYSCROLL_VERTICAL, g);
			mScrollDatas.push_back(pData);
			for (int i = 0; i < chooserPackets.size(); i++)
			{
				ChooserPacketData packetData = chooserPackets[i];
				SeedPacketPtr seedPacketPtr = packetData.AttachedSeedPacket;
				SeedPacket* seedPacket = seedPacketPtr.Get();
				const Sexy::Rect& packetRect = seedPacket->GetRect();
				if (CheckRectIn(areaRect, packetRect))
					AddData(seedPacket, g);
			}
			mScrollDatas.pop_back();
		}
		std::vector<ChooserPacketData> bankPackets = i_seedChooser->m_bankPackets;
		if (bankPackets.size() > 0)
		{
			for (int i = 0; i < bankPackets.size(); i++)
			{
				ChooserPacketData packetData = bankPackets[i];
				SeedPacketPtr seedPacketPtr = packetData.AttachedSeedPacket;
				AddData(seedPacketPtr.Get(), g);
			}
		}
	}
}

bool GameHelper::DoFindUIWidgets(UIWidget* i_widget, Sexy::Graphics* g)
{
	if (i_widget == nullptr)
		return false;
	PrintLog(i_widget, ANDROID_LOG_INFO);
	if (!i_widget->IsVisible())
		return false;

	Sexy::Rect rectScreen = GetFullScreenRect();
	Sexy::Rect rect = i_widget->GetHitRect();
	std::string className = i_widget->GetClass()->GetName();
	if (className.compare("SeedChooser") == 0 || className.compare("DangerRoomSeedChooser") == 0 || className.compare("UnchartedSeedChooser") == 0)
	{
		DoFindSeedChooser(i_widget->CastChecked<SeedChooser>(), g);
		return true;
	}
	if (className.compare("CustomLevelAppraiseUI") == 0)
	{
		std::string hashID1 = GetHashID(std::string("CustomLevelAppraiseUI_1"));
		std::string hashID2 = GetHashID(std::string("CustomLevelAppraiseUI_2"));
		std::string hashID3 = GetHashID(std::string("CustomLevelAppraiseUI_3"));
		std::string hashID4 = GetHashID(std::string("CustomLevelAppraiseUI_4"));
		Sexy::Rect rect1(rect.mX, rect.mY, rect.mWidth / 4, rect.mHeight);
		Sexy::Rect rect2(rect.mX + rect.mWidth / 4, rect.mY, rect.mWidth / 4, rect.mHeight);
		Sexy::Rect rect3(rect.mX + rect.mWidth / 2, rect.mY, rect.mWidth / 4, rect.mHeight);
		Sexy::Rect rect4(rect.mX + rect.mWidth / 2 + rect.mWidth / 4, rect.mY, rect.mWidth / 4, rect.mHeight);
		AddData(hashID1, atoi(hashID1.c_str()), rect1, rect1, XYUI_NOMAL, g, "");
		AddData(hashID2, atoi(hashID2.c_str()), rect2, rect2, XYUI_NOMAL, g, "");
		AddData(hashID3, atoi(hashID3.c_str()), rect3, rect3, XYUI_NOMAL, g, "");
		AddData(hashID4, atoi(hashID4.c_str()), rect4, rect4, XYUI_NOMAL, g, "");
	}
	else if (className.compare("StartGameButton") == 0)
	{
		mHasStartGameButton = true;
	}
	bool isMask = false;
	int count = i_widget->GetChildCount();
	for (int i = 0; i < count; i++)
	{
		Sexy::RtId childId = i_widget->GetChildId(i);
		UIWidget* child = UIWidget::GetUIWidgetByRtId(childId);
		isMask = child->IsVisible() ? DoFindUIWidgets(child, g) : false;
		if (isMask)
			break;
	}
	if (className.compare("PlantfoodUI") == 0)
	{
		PlantfoodUI* plantfoodUI = i_widget->CastChecked<PlantfoodUI>();
		if (plantfoodUI->m_showPlusButton)
		{
			Sexy::Rect plusRect = plantfoodUI->CalcPlusButtonRect();
			std::string hashID = GetHashID(std::string("PlantfoodUI->m_showPlusButton"));
			PrintLog("---DoFindUIWidgets---AddData---PlantfoodUI---m_showPlusButton---hashID:%s", hashID.c_str());
			AddData(hashID, atoi(hashID.c_str()), plusRect, plusRect, XYUI_NOMAL, g, "");
		}
		if (plantfoodUI->m_plusButtonPrimed)
		{
			Sexy::Rect confirmRect = plantfoodUI->CalcConfirmationRect();
			std::string hashID = GetHashID(std::string("PlantfoodUI->m_plusButtonPrimed"));
			PrintLog("---DoFindUIWidgets---AddData---PlantfoodUI---m_plusButtonPrimed---hashID:%s", hashID.c_str());
			AddData(hashID, atoi(hashID.c_str()), confirmRect, confirmRect, XYUI_NOMAL, g, "");
		}
	}
	if (isMask)
		return true;
	if (!i_widget->IsClickable())
	{
		PrintLog("---DoFindUIWidgets---!IsClickable");
	}
	else if (!CheckRectIn(rectScreen, rect))
	{
		PrintLog("---DoFindUIWidgets---!CheckRectIn");
	}
	else if (!CheckRectNeeded(rect))
	{
		PrintLog("---DoFindUIWidgets---!CheckRectNeeded");
	}
	else if (!CheckUnnecessary(i_widget))
	{
		AddData(i_widget, g);
		PrintLog(i_widget, ANDROID_LOG_INFO);
	}
	else
	{
		PrintLog("---DoFindUIWidgets---!CheckUnnecessary");
	}
	bool isPanel = CheckMaskPanel(i_widget);
	if (isPanel)
		PrintLog("---DoFindUIWidgets---CheckMaskPanel---break");
	return isPanel;
}

void GameHelper::DoFindGameMaskUI(GameMaskUI* i_maskUI, Sexy::Graphics* g)
{
	if (i_maskUI == nullptr)
		return;

	Sexy::Rect rect((int)(i_maskUI->m_vMaskWorldPos.x + 0.5f), (int)(i_maskUI->m_vMaskWorldPos.y + 0.5f), i_maskUI->m_iTargetRadius, i_maskUI->m_iTargetRadius);
	std::string hashID = GetHashID(i_maskUI);
	PrintLog("---DoFindGameMaskUI---AddDataGuide---hashID:%s", hashID.c_str());
	AddDataGuide(hashID, (long)i_maskUI, rect, rect, false, g);
	PrintLog(i_maskUI, ANDROID_LOG_INFO);
}

void GameHelper::DoFindPlantTrialViewUI(PlantTrialViewUI* i_viewUI, Sexy::Graphics* g)
{
	PrintLog("---DoFindPlantTrialViewUI---");
	if (i_viewUI == nullptr)
		return;

	PrintLog("---DoFindPlantTrialViewUI---baseX:%d, baseY:%d", i_viewUI->m_iBaseX, i_viewUI->m_iBaseY);
	Sexy::Widget* widget = i_viewUI->m_buy;
	PrintLog(widget, ANDROID_LOG_INFO);
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog("---DoFindPlantTrialViewUI---AddData---m_buy");
	}
	widget = i_viewUI->m_left;
	PrintLog(widget, ANDROID_LOG_INFO);
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog("---DoFindPlantTrialViewUI---AddData---m_left");
	}
	widget = i_viewUI->m_right;
	PrintLog(widget, ANDROID_LOG_INFO);
	if (widget != nullptr && widget->mVisible && widget->mMouseVisible && !widget->mDisabled)
	{
		AddData(widget, g);
		PrintLog("---DoFindPlantTrialViewUI---AddData---m_right");
	}
	widget = i_viewUI->m_curtainContainer;
	PrintLog(widget, ANDROID_LOG_INFO);
	DoFindAllWidget(widget, g);
}

void GameHelper::DoFindNostalgiaPVZGameViewUI(NostalgiaPVZGameView* i_view, Sexy::Graphics* g)
{
	PrintLog("---DoFindNostalgiaPVZGameViewUI---");
	if (i_view == nullptr || !i_view->mVisible)
		return;

	NostalgiaMainView* mainView = i_view->m_mainView;
	Sexy::Point pos = mainView->GetAbsPos();
	PrintLog(mainView, ANDROID_LOG_INFO);
	PrintLog("---DoFindNostalgiaPVZGameViewUI---pos:%d,%d", pos.mX, pos.mY);
	std::map<int, std::vector<Sexy::Point>> polygons = mainView->m_polygonCheckMap;
	std::map<int, std::vector<Sexy::Point>>::iterator it = polygons.begin();
	for (it = polygons.begin(); it != polygons.end(); it++)
	{
		int id = it->first;
		std::vector<Sexy::Point> points = it->second;
		int left = Sexy::gSexyApp->mWidth;
		int top = Sexy::gSexyApp->mHeight;
		int right = 0;
		int bottom = 0;
		for (size_t i = 0; i < points.size(); i++)
		{
			Sexy::Point point = points.at(i);
			if (left > point.mX)
				left = point.mX;
			if (top > point.mY)
				top = point.mY;
			if (right < point.mX)
				right = point.mX;
			if (bottom < point.mY)
				bottom = point.mY;
		}
		std::string name = "NostalgiaMainView" + std::to_string(id);
		std::string hashID = GetHashID(name);
		Sexy::Rect rect(left + pos.mX, top + pos.mY, right - left, bottom - top);
		AddData(hashID, atoi(hashID.c_str()), rect, rect, XYUI_NOMAL, g, "");
	}
}

void GameHelper::DoFindPVPMapUI(PVPMapUI* i_mapUI, Sexy::Graphics* g)
{
	PrintLog("---DoFindPVPMapUI---");
	if (i_mapUI == nullptr || !i_mapUI->mVisible)
		return;

	std::string hashID = GetHashID(i_mapUI);
	Sexy::Rect rect = GetHitRect(i_mapUI);
	mRectParents.push_back(rect);
	XYGameData* pData = AddDataScroll(hashID, atoi(hashID.c_str()), rect, rect, XYSCROLL_BOTH, g);
	mScrollDatas.push_back(pData);
	WorldMapCamera* camera = i_mapUI->m_camera;
	Sexy::SexyVector2 origin = i_mapUI->m_cameraPosition;
	int minX = 0;
	int minY = 0;
	int maxX = 0;
	int maxY = 0;
	for (int i = 0; i < PVPMapHouseNum; i++)
	{
		PVPHouseData* house = i_mapUI->m_houseData[i];
		int width = house->btn_rect.mWidth;
		int height = house->btn_rect.mHeight;
		if (house->btn_imageA)
		{
			width = house->btn_imageA.Get()->mWidth;
			height = house->btn_imageA.Get()->mHeight;
		}
		Sexy::FPoint pos = TransformWorldMapPointToScreen(camera, origin, S(house->pos.x), S(house->pos.y));
		Sexy::Rect houseRect((int)pos.mX, (int)pos.mY, width, height);
		std::string houseHash = GetHashID(house, i_mapUI);
		PrintLog("---DoFindPVPMapUI---AddData---PVPHouseData---hashID:%s", houseHash.c_str());
		AddData(houseHash, (long)house, houseRect, houseRect, XYUI_NOMAL, g, "");
		if (minX > pos.mX)
			minX = pos.mX;
		if (minY > pos.mY)
			minY = pos.mY;
		if (maxX < pos.mX + width)
			maxX = pos.mX + width;
		if (maxY < pos.mY + height)
			maxY = pos.mY + height;
	}
	XYRect containerRect(minX, minY, maxX - minX, maxY - minX);
	pData->mContainerRect = containerRect;
	mScrollDatas.pop_back();
	mRectParents.pop_back();
}

void GameHelper::DoFindBoard(Board* i_board, Sexy::Graphics* g)
{
	PrintLog("---DoFindBoard---");
	if (i_board == nullptr)
		return;
	mIsBoard = true;
	if (i_board->GetState() == BOARDSTATE_TUTORIAL)
	{
		if (DoFindBoardGuide(i_board, g))
			return;
	}

	LevelModuleManager* manager = i_board->GetLevelModuleManager();
	if (manager != nullptr)
	{
		SeedBankModule* seedBank = manager->GetModuleByClass<SeedBankModule>();
		if (seedBank != nullptr)
		{
			LevelModulePropertiesPtr props = seedBank->GetPropsPtr();
			if (props.IsValid())
			{
				std::string propsName = props->GetClass()->GetName();
				if (propsName.compare("ConveyorSeedBankProperties") == 0)
					mIsConveyor = true;
			}
		}
	}
	if (DoFindUIWidgets(g))
		return;
	if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
		mLayerName = "Board";
	if (manager != nullptr)
	{
		SnakeModule* snake = manager->GetModuleByClass<SnakeModule>();
		if (snake != nullptr)
		{
			SnakeNode* head = snake->GetSnakeHead();
			if (head != nullptr)
			{
				Sexy::Rect rect = head->GetAttackRect();
				i_board->TranslateBoardRectToScreenRect(rect);
				std::string hashID = GetHashID(head, PVZDB::TABLE_COLLECTABLES);
				AddData(hashID, (long)head, rect, rect, XYUI_SNAKE, g, "");
				PrintLog("---DoFindBoard---BoardEntity---AddData---SnakeNode:%d,%d,%d,%d", rect.mX, rect.mY, rect.mWidth, rect.mHeight);
			}
		}
		PooyanModule* pooyan = manager->GetModuleByClass<PooyanModule>();
		if (pooyan != nullptr)
		{
			Sexy::RtWeakPtr<PooyanShooter> shooterPtr = pooyan->GetPooyanShooter();
			if (shooterPtr.IsValid())
			{
				PooyanShooter* shooter = shooterPtr;
				if (shooter != nullptr)
				{
					std::string hashID = GetHashID(shooter, PVZDB::TABLE_COLLECTABLES);
					Sexy::Rect rect = shooter->GetPooyanShooterRect();
					i_board->TranslateBoardRectToScreenRect(rect);
					PrintLog("---DoFindBoard---BoardEntity---AddData---rectPooyan:%d,%d,%d,%d", rect.mX, rect.mY, rect.mWidth, rect.mHeight);
					AddData(hashID, (long)shooter, rect, rect, XYUI_POOYAN, g, "");
				}
			}
		}
		std::vector<Sexy::RtWeakPtr<LevelModule> > modules = manager->m_modules;
		for (size_t i = 0; i < modules.size(); i++)
		{
			Sexy::RtWeakPtr<LevelModule> module = modules[i];
			if (module.IsValid())
			{
				LevelModulePropertiesPtr props = module->GetPropsPtr();
				if (props.IsValid())
				{
					std::string propsName = props->GetClass()->GetName();
					PrintLog("---DoFindBoard---LevelModulePropertiesPtr:%s", propsName.c_str());
					if (propsName.compare("SnakeProperties") == 0)
					{
						if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "Snake";
						return;
					}
					else if (propsName.compare("PooyanProperties") == 0)
					{
						if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "PooyanShooter";
						return;
					}
					else if (propsName.compare("SunBombChallengeProperties") == 0)
					{
						if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "SunBomb";
					}
					else if (propsName.compare("EliminateProperties") == 0)
					{
						if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "IceAge";
					}
					else if (propsName.compare("NewPVPGameModuleProperties") == 0)
					{
						if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
						{
							mIsPVP = true;
							mLayerName = "PVP";
						}
					}
				}
			}
		}
	}

	for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_COLLECTABLES); it; ++it)
	{
		Sexy::RtWeakPtr<Sexy::RtObject> object(*it);
		if (!object.IsValid())
			continue;
		BoardEntity* entity = object->Cast<BoardEntity>();
		if (entity == nullptr)
			continue;
		PrintLog("---DoFindBoard---BoardEntity:%d", entity->GetBoardEntityType());
		Collectable* collectable = entity->Cast<Collectable>();
		if (collectable != nullptr)
		{
			PrintLog("---DoFindBoard---BoardEntity---AddData---Collectable");
			CollectableTypePtr type = collectable->GetType();
			if (type.IsValid())
			{
				std::string typeName = type->TypeName;
				PrintLog("---DoFindBoard---BoardEntity---AddData---Collectable:%s", typeName.c_str());
				if (typeName.compare("vasebreaker_packet") == 0)
				{
					Sexy::Rect rect = GetHitRect(entity, i_board);
					std::string hashID = GetHashID(entity, PVZDB::TABLE_COLLECTABLES);
					AddData(hashID, (long)entity, rect, rect, XYUI_SEEDPACKET, g, "");
				}
			}
		}
	}

	std::vector<BoardEntity*> entities;
	Sexy::Rect missileRect;
	if (manager != nullptr)
	{
		if (manager->GetModuleByClass<CamelMinigameModule>() != nullptr)
		{
			entities.clear();
			EntityFinder::GetEntities(entities, ENTITYTYPE_ZOMBIE);
			Sexy::Rect screenRect = GetFullScreenRect();
			for (BoardEntity* object : entities)
			{
				BoardEntity* entity = object->Cast<BoardEntity>();
				if (entity == nullptr)
					continue;
				std::string className = entity->GetClass()->GetName();
				PrintLog("---DoFindBoard---gridItem:%s", className.c_str());
				Sexy::Rect rect = GetHitRect(entity, i_board);
				if (CheckRectIn(screenRect, rect))
				{
					std::string hashID = GetHashID(entity, ENTITYTYPE_ZOMBIE);
					PrintLog("---DoFindBoard---AddData---ENTITYTYPE_PLANTGROUP---hashID:%s", hashID.c_str());
					AddData(hashID, (long)entity, rect, rect, XYUI_NOMAL, g, "");
				}
			}
			entities.clear();
			return;
		}
		if (manager->GetModuleByClass<EliminateModule>() != nullptr)
		{
			if (i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
			{
				entities.clear();
				EntityFinder::GetEntities(entities, ENTITYTYPE_OTHERBOARDENTITIES);
				Sexy::Rect screenRect = GetFullScreenRect();
				for (BoardEntity* object : entities)
				{
					BoardEntity* entity = object->Cast<BoardEntity>();
					if (entity == nullptr)
						continue;
					std::string className = entity->GetClass()->GetName();
					PrintLog("---DoFindBoard---ENTITYTYPE_OTHERBOARDENTITIES---gridItem:%s", className.c_str());
					if (className.compare("EliminateItem") == 0)
					{
						EliminateItem* item = entity->CastChecked<EliminateItem>();
						if (!item->CanTouchable())
							continue;
						Sexy::Rect rect = item->GetAttackRect();
						i_board->TranslateBoardRectToScreenRect(rect);
						if (CheckRectIn(screenRect, rect))
						{
							std::string hashID = GetHashID(entity, ENTITYTYPE_OTHERBOARDENTITIES);
							PrintLog("---DoFindBoard---AddData---EliminateItem---hashID:%s", hashID.c_str());
							XYGameData* pData = AddData(hashID, (long)entity, rect, rect, XYUI_NOMAL, g, "");
							pData->mDragType = 1;
						}
					}
				}
				entities.clear();
			}
			return;
		}
		if (manager->GetModuleByClass<AirMissileGuide>() != nullptr)
		{
			entities.clear();
			EntityFinder::GetEntities(entities, ENTITYTYPE_ZOMBIE);
			Sexy::Rect screenRect = GetFullScreenRect();
			for (BoardEntity* object : entities)
			{
				BoardEntity* entity = object->Cast<BoardEntity>();
				if (entity == nullptr)
					continue;
				std::string className = entity->GetClass()->GetName();
				PrintLog("---DoFindBoard---boardEntity:%s", className.c_str());
				if (className.compare("AirMissileLauncher") == 0 || className.compare("ZombieAirMissile") == 0)
				{
					mLayerName = "AirMissile";
					missileRect = GetHitRect(entity, i_board);
					std::string hashID = GetHashID(entity, ENTITYTYPE_ZOMBIE);
					PrintLog("---DoFindBoard---AddData---boardEntity---hashID:%s", hashID.c_str());
					AddData(hashID, (long)entity, missileRect, missileRect, XYUI_AIRMISSILE, g, "");
				}
			}
			entities.clear();
		}
	}

	int gridSizeX = i_board->m_gridSizeX;
	int gridSizeY = i_board->m_gridSizeY;
	for (int col = 0; col < gridSizeX; col++)
	{
		for (int row = 0; row < gridSizeY; row++)
		{
			Sexy::Rect rect = BoardTransforms::GridToBoardSpaceRect(col, row);
			i_board->TranslateBoardRectToScreenRect(rect);
			Plant* plant = i_board->GetPlantAt(col, row);
			GridSquareType squareType = i_board->GetGridSquareType(col, row);
			if (mIsPVP && rect.mY + rect.mHeight > Sexy::gSexyApp->mHeight / 2)
				continue;

			std::string hashID = GetHashID(i_board, col, row);
			std::bitset<32> plantType = 0;
			if (plant != nullptr)
				plantType.set(0);
			std::vector<GridItem*> gridItems;
			i_board->GetGridItemsAt(col, row, gridItems);
			for (size_t i = 0; i < gridItems.size(); i++)
			{
				GridItemTypePtr type = gridItems.at(i)->GetType();
				if (type.IsValid())
				{
					std::string itemClass = type->GridItemClass;
					if (itemClass.compare("GridItemRailcart") == 0)
					{
						plantType.set(1);
						if (i_board->GetState() == BOARDSTATE_TUTORIAL || i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "RailCart";
					}
					else if (itemClass.compare("GridItemMechanismPlank") == 0)
					{
						plantType.set(2);
						if (i_board->GetState() == BOARDSTATE_TUTORIAL || i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "RailCart";
					}
					else if (itemClass.compare("CarGridItem") == 0)
					{
						plantType.set(1);
						if (i_board->GetState() == BOARDSTATE_TUTORIAL || i_board->GetState() == BOARDSTATE_PLAYING_LEVEL)
							mLayerName = "RailCart";
					}
				}
			}
			if (squareType == GRIDSQUARE_GRASS)
				plantType.set(16);
			else if (squareType == GRIDSQUARE_DIRT)
				plantType.set(17);
			else if (squareType == GRIDSQUARE_WATER)
				plantType.set(18);
			else if (squareType == GRIDSQUARE_RAIL)
				plantType.set(19);
			else if (squareType == GRIDSQUARE_FUTURETILE)
				plantType.set(20);
			else if (squareType == GRIDSQUARE_GEAR)
				plantType.set(21);
			else if (squareType == GRIDSQUARE_TD_ROAD)
				plantType.set(22);
			else if (squareType == GRIDSQUARE_TD_PLANTED)
				plantType.set(23);
			else if (squareType == GRIDSQUARE_WORLDCUP)
				plantType.set(24);
			else if (squareType == GRIDSQUARE_ROOF)
				plantType.set(25);
			rect.mY -= rect.mHeight / 10;
			if (mHasStartGameButton && (col == 6 || col == 7) && row == 0)
				rect.mY += rect.mHeight / 10 + rect.mHeight / 4;
			if (mLayerName == "AirMissile")
			{
				if (!missileRect.Contains(rect.mX + rect.mWidth / 2, rect.mY + rect.mHeight / 2))
					AddGridData(hashID, atoi(hashID.c_str()), rect, rect, plantType.to_ulong(), g, "");
			}
			else
				AddGridData(hashID, atoi(hashID.c_str()), rect, rect, plantType.to_ulong(), g, "");
		}
	}
	PrintLog("---DoFindBoard---mLayerName:%s", mLayerName.c_str());
}

bool GameHelper::DoFindBoardGuide(Board* i_board, Sexy::Graphics* g)
{
	std::string level = i_board->GetLevel();
	PrintLog(ANDROID_LOG_INFO, "---DoFindBoardGuide---BOARDSTATE_TUTORIAL---level:%s", level.c_str());
	LevelModuleManager* manager = i_board->GetLevelModuleManager();
	if (manager != nullptr)
	{
		std::vector<Sexy::RtWeakPtr<LevelModule> > modules = manager->m_modules;
		for (std::vector<Sexy::RtWeakPtr<LevelModule> >::iterator it = modules.begin(); it != modules.end(); ++it)
		{
			Sexy::RtWeakPtr<LevelModule> levelModule = *it;
			if (levelModule.IsValid())
			{
				std::string className = levelModule.Get()->GetClass()->GetName();
				PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide---LevelModule:%s", className.c_str());
				LevelModulePropertiesPtr props = levelModule.Get()->GetPropsPtr();
				if (props.IsValid())
				{
					std::string propsName = props->GetClass()->GetName();
					PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------LevelModuleProperties---clzName:%s", propsName.c_str());
				}
				if (className.compare("PlantfoodPurchaseTutorialIntro") == 0)
				{
					PlantfoodPurchaseTutorialIntro* module = levelModule->CastChecked<PlantfoodPurchaseTutorialIntro>();
					StateMachine<PowerupCukeTutorialState> state = module->m_powerupCukeTutorialState;
					bool active = module->m_plantfoodPurchaseTutorialActive;
					int state2 = module->m_plantfoodPurchaseTutorialState;
					bool needCuke = module->needCukeTutorial();
					PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------PlantfoodPurchaseTutorialIntro---active:%d, state2:%d, state:%d, needCukeTutorial:%d", active, state2, state.GetState(), needCuke);
					if (module->m_finger.IsActive())
					{
						SexyVector2 flyStart = module->m_finger.m_flyStart;
						SexyVector2 flyEnd = module->m_finger.m_flyEnd;
						float startX = INV_S(flyStart.x);
						float startY = INV_S(flyStart.y);
						float endX = INV_S(flyEnd.x);
						float endY = INV_S(flyEnd.y);
						float posX = module->m_finger.m_tutorialFingerPosX;
						float posY = module->m_finger.m_tutorialFingerPosY;
						float invPosX = INV_S(posX);
						float invPosY = INV_S(posY);
						PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------TutorialFinger---pos:%.2f,%.2f=>INV_S:%.2f,%.2f, start:%.2f,%.2f=>INV_S:%.2f,%.2f, end:%.2f,%.2f=>INV_S:%.2f,%.2f", posX, posY, invPosX, invPosY, flyStart.x, flyStart.y, startX, startY, flyEnd.x, flyEnd.y, endX, endY);
						Effect_PopAnim* effect = module->m_finger.GetHandEffect();
						if (effect != nullptr && effect->GetVisibility())
						{
							PopAnimRig* rig = effect->GetPopAnimRig();
							Sexy::Rect rigRect;
							rig->CalcRigDrawingRect(rigRect);
							Sexy::Rect rect = INV_S(rigRect);
							Sexy::Rect startRect((int)(startX - rect.mWidth * 0.5f), (int)(startY - rect.mHeight * 0.5f), rect.mWidth, rect.mHeight);
							i_board->TranslateBoardRectToScreenRect(startRect);
							std::string startName = className + "Guide" + "m_flyStart";
							std::string startHashID = GetHashID(startName);
							PrintLog("---DoFindBoardGuide---AddDataGuide---PopAnimRig---m_flyStart---hashID:%s", startHashID.c_str());
							AddDataGuide(startHashID, atoi(startHashID.c_str()), startRect, startRect, false, g);
							Sexy::Rect endRect((int)(endX - rect.mWidth * 0.5f), (int)(endY - rect.mHeight * 0.5f), rect.mWidth, rect.mHeight);
							i_board->TranslateBoardRectToScreenRect(endRect);
							std::string endName = className + "Guide" + "m_flyEnd";
							std::string endHashID = GetHashID(endName);
							PrintLog("---DoFindBoardGuide---AddDataGuide---PopAnimRig---m_flyEnd---hashID:%s", endHashID.c_str());
							AddData(endHashID, atoi(endHashID.c_str()), endRect, endRect, XYUI_NOMAL, g, "");
							return true;
						}
					}
				}
				else if (className.compare("PowerupCukeTutorialIntro") == 0)
				{
					PowerupCukeTutorialIntro* module = levelModule->CastChecked<PowerupCukeTutorialIntro>();
					StateMachine<PowerupCukeTutorialState> state = module->m_powerupCukeTutorialState;
					bool needCuke = module->needCukeTutorial();
					PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------PowerupCukeTutorialIntro---state:%d, needCukeTutorial:%d", state.GetState(), needCuke);
					if (module->m_finger.IsActive())
					{
						SexyVector2 flyStart = module->m_finger.m_flyStart;
						SexyVector2 flyEnd = module->m_finger.m_flyEnd;
						float startX = INV_S(flyStart.x);
						float startY = INV_S(flyStart.y);
						float endX = INV_S(flyEnd.x);
						float endY = INV_S(flyEnd.y);
						float posX = module->m_finger.m_tutorialFingerPosX;
						float posY = module->m_finger.m_tutorialFingerPosY;
						float invPosX = INV_S(posX);
						float invPosY = INV_S(posY);
						PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------TutorialFinger---pos:%.2f,%.2f=>INV_S:%.2f,%.2f, start:%.2f,%.2f=>INV_S:%.2f,%.2f, end:%.2f,%.2f=>INV_S:%.2f,%.2f", posX, posY, invPosX, invPosY, flyStart.x, flyStart.y, startX, startY, flyEnd.x, flyEnd.y, endX, endY);
						Effect_PopAnim* effect = module->m_finger.GetHandEffect();
						if (effect != nullptr && effect->GetVisibility())
						{
							PopAnimRig* rig = effect->GetPopAnimRig();
							Sexy::Rect rigRect;
							rig->CalcRigDrawingRect(rigRect);
							Sexy::Rect rect = INV_S(rigRect);
							Sexy::Rect startRect((int)(startX - rect.mWidth * 0.5f), (int)(startY - rect.mHeight * 0.5f), rect.mWidth, rect.mHeight);
							i_board->TranslateBoardRectToScreenRect(startRect);
							std::string startName = className + "Guide" + "m_flyStart";
							std::string startHashID = GetHashID(startName);
							PrintLog("---DoFindBoardGuide---AddDataGuide---Effect_PopAnim---m_flyStart---hashID:%s", startHashID.c_str());
							AddDataGuide(startHashID, atoi(startHashID.c_str()), startRect, startRect, false, g);
							Sexy::Rect endRect((int)(endX - rect.mWidth * 0.5f), (int)(endY - rect.mHeight * 0.5f), rect.mWidth, rect.mHeight);
							i_board->TranslateBoardRectToScreenRect(endRect);
							std::string endName = className + "Guide" + "m_flyEnd";
							std::string endHashID = GetHashID(endName);
							PrintLog("---DoFindBoardGuide---AddDataGuide---Effect_PopAnim---m_flyEnd---hashID:%s", endHashID.c_str());
							AddData(endHashID, atoi(endHashID.c_str()), endRect, endRect, XYUI_NOMAL, g, "");
							return true;
						}
					}
				}
				else if (className.compare("PlantfoodTutorialIntro") == 0)
				{
					PlantfoodTutorialIntro* module = levelModule->CastChecked<PlantfoodTutorialIntro>();
					PlantfoodTutorialIntro::State state = module->m_state;
					PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------PlantfoodTutorialIntro---state:%d, active:%d, pos:%.2f,%.2f", state, module->m_isTutorialFingerActive, module->m_tutorialFingerPosX, module->m_tutorialFingerPosY);
					if (state == PlantfoodTutorialIntro::STATE_TUTORIAL_WAITING_FIRST_SUN_CLICKED)
					{
						Sexy::RtWeakPtr<CollectableSun> sunPtr = module->m_sunPtr;
						if (sunPtr.IsValid())
						{
							CollectableSun* sun = sunPtr.Get();
							Sexy::Rect rect = GetHitRect(sun, i_board);
							PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------CollectableSun---rect:%d,%d,%d,%d", rect.mX, rect.mY, rect.mWidth, rect.mHeight);
							std::string hashID = GetHashID(sun, PVZDB::TABLE_COLLECTABLES);
							PrintLog("---DoFindBoardGuide---AddDataGuide---CollectableSun---hashID:%s", hashID.c_str());
							AddDataGuide(hashID, (long)sun, rect, rect, true, g);
							return true;
						}
					}
					else if (state == PlantfoodTutorialIntro::STATE_TUTORIAL_WAITING_FOR_COLLECTING_PLANTFOOD)
					{
						for (Sexy::RtDbTable::Iterator itr = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_COLLECTABLES); itr; ++itr)
						{
							Sexy::RtWeakPtr<Sexy::RtObject> object(*itr);
							if (!object.IsValid())
								continue;
							BoardEntity* entity = object->Cast<BoardEntity>();
							if (entity != nullptr)
							{
								Sexy::Rect rect = GetHitRect(entity, i_board);
								std::string hashID = GetHashID(entity, PVZDB::TABLE_COLLECTABLES);
								PrintLog("---DoFindBoardGuide---AddDataGuide---TABLE_COLLECTABLES---hashID:%s", hashID.c_str());
								AddData(hashID, (long)entity, rect, rect, XYUI_NOMAL, g, "");
								return true;
							}
						}
						return true;
					}
					if (module->m_finger.IsActive())
					{
						SexyVector2 flyStart = module->m_finger.m_flyStart;
						SexyVector2 flyEnd = module->m_finger.m_flyEnd;
						float startX = INV_S(flyStart.x);
						float startY = INV_S(flyStart.y);
						float endX = INV_S(flyEnd.x);
						float endY = INV_S(flyEnd.y);
						float posX = module->m_finger.m_tutorialFingerPosX;
						float posY = module->m_finger.m_tutorialFingerPosY;
						float invPosX = INV_S(posX);
						float invPosY = INV_S(posY);
						PrintLog(ANDROID_LOG_INFO, "DoFindBoardGuide------TutorialFinger---active:%d, pos:%.2f,%.2f=>INV_S:%.2f,%.2f, start:%.2f,%.2f=>INV_S:%.2f,%.2f, end:%.2f,%.2f=>INV_S:%.2f,%.2f", module->m_finger.m_isTutorialFingerActive, posX, posY, invPosX, invPosY, flyStart.x, flyStart.y, startX, startY, flyEnd.x, flyEnd.y, endX, endY);
						Effect_PopAnim* effect = module->m_finger.GetHandEffect();
						if (effect != nullptr && effect->GetVisibility())
						{
							PopAnimRig* rig = effect->GetPopAnimRig();
							Sexy::Rect rigRect;
							rig->CalcRigDrawingRect(rigRect);
							Sexy::Rect rect = INV_S(rigRect);
							Sexy::Rect startRect((int)(startX - rect.mWidth * 0.5f), (int)(startY - rect.mHeight * 0.5f), rect.mWidth, rect.mHeight);
							i_board->TranslateBoardRectToScreenRect(startRect);
							std::string startName = className + "Guide" + "m_flyStart";
							std::string startHashID = GetHashID(startName);
							PrintLog("---DoFindBoardGuide---AddDataGuide---PopAnimRig---m_flyStart---hashID:%s", startHashID.c_str());
							AddDataGuide(startHashID, atoi(startHashID.c_str()), startRect, startRect, false, g);
							Sexy::Rect endRect((int)(endX - rect.mWidth * 0.5f), (int)(endY - rect.mHeight * 0.5f), rect.mWidth, rect.mHeight);
							i_board->TranslateBoardRectToScreenRect(endRect);
							std::string endName = className + "Guide" + "m_flyEnd";
							std::string endHashID = GetHashID(endName);
							PrintLog("---DoFindBoardGuide---AddDataGuide---PopAnimRig---m_flyEnd---hashID:%s", endHashID.c_str());
							AddData(endHashID, atoi(endHashID.c_str()), endRect, endRect, XYUI_NOMAL, g, "");
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}

bool GameHelper::DoFindArrowGuide(Sexy::Graphics* g)
{
	for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_EFFECTS); it; ++it)
	{
		Sexy::RtWeakPtr<Sexy::RtObject> object(*it);
		if (object.IsValid())
		{
			std::string className = object->GetClass()->GetName();
			PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_EFFECTS---className:%s-----------addr:%p", className.c_str(), object.Get());
			if (className.compare("Effect_BouncingArrow") != 0)
				continue;
			Effect_BouncingArrow* arrow = object->CastChecked<Effect_BouncingArrow>();
			bool visible = arrow->GetVisibility();
			Sexy::ImagePtr image = arrow->m_image;
			float rotation = arrow->m_rotationRads;
			float minHeight = arrow->m_minBounceHeightScreenSpace;
			float maxHeight = arrow->m_maxBounceHeightScreenSpace;
			bool isTrans = arrow->m_IsTransX;
			arrow->GetDimensions();
			RealObject* attachedTo = arrow->GetAttachedTo();
			const Sexy::SexyVector2& origin = arrow->GetScreenSpaceOrigin();
			Sexy::SexyVector2 boardOrigin = arrow->GetBoardSpaceOrigin();
			Sexy::SexyVector2 offset = arrow->GetAttachmentOffset();
			bool isScreen = arrow->IsScreenSpaceEffect();
			Sexy::Rect clip = arrow->m_clipRect;
			PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_EFFECTS------Effect_BouncingArrow---visible:%d, rotation:%.2f, min:%.2f, max:%.2f, isTrans:%d, offset:%.2f,%.2f, AttachedTo:%p, isScreen:%d", visible, rotation, minHeight, maxHeight, isTrans, offset.x, offset.y, attachedTo, isScreen);
			PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_EFFECTS------Effect_BouncingArrow---clip:%d,%d,%d,%d", clip.mX, clip.mY, clip.mWidth, clip.mHeight);
			PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_EFFECTS------Effect_BouncingArrow---origin:%.2f,%.2f, boardOrigin:%.2f,%.2f", origin.x, origin.y, boardOrigin.x, boardOrigin.y);
			int width = 52;
			int height = 42;
			if (image.IsValid())
			{
				width = image.Get()->mWidth;
				height = image.Get()->mHeight;
			}
			if (visible)
			{
				Sexy::Rect rt((int)INV_S(origin.x), (int)INV_S(origin.y), width, height);
				if (gLawnApp->m_board != nullptr)
					gLawnApp->m_board->TranslateBoardRectToScreenRect(rt);
				if (!isTrans)
				{
					Sexy::Rect rect((int)(boardOrigin.x - width / 2), (int)(boardOrigin.y - height / 2), width, height);
					PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_EFFECTS------Effect_BouncingArrow---rect:%d,%d,%d,%d", rect.mX, rect.mY, rect.mWidth, rect.mHeight);
					if (gLawnApp->m_board != nullptr)
						gLawnApp->m_board->TranslateBoardRectToScreenRect(rect);
					PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_EFFECTS------Effect_BouncingArrow---rt:%d,%d,%d,%d rect:%d,%d,%d,%d", rt.mX, rt.mY, rt.mWidth, rt.mHeight, rect.mX, rect.mY, rect.mWidth, rect.mHeight);
					rt = rect;
				}
				int rot = (int)(rotation + 0.5f);
				Sexy::Rect hitRect = rt;
				if (rot == 0)
					hitRect.mY = hitRect.mY + height * 3 / 2;
				else if (rot == 90)
					hitRect.mX = hitRect.mX + width * 3 / 2;
				else if (rot == 180)
					hitRect.mY = hitRect.mY - height * 3 / 2;
				else if (rot == 270)
					hitRect.mX = hitRect.mX - width * 3 / 2;
				std::string hashID = GetHashID(arrow);
				PrintLog("---DoFindArrowGuide---AddDataGuide---TABLE_EFFECTS---hashID:%s", hashID.c_str());
				AddDataGuide(hashID, (long)arrow, hitRect, hitRect, false, g);
				return true;
			}
		}
	}
	for (Sexy::RtDbTable::Iterator it = PVZDB::GetInstance().GetObjectIteratorForTable(PVZDB::TABLE_GAMEOBJECTS); it; ++it)
	{
		Sexy::RtWeakPtr<Sexy::RtObject> object(*it);
		if (!object.IsValid())
			continue;
		std::string className = object->GetClass()->GetName();
		if (className.compare("BouncingArrow") == 0)
		{
			BouncingArrow* arrow = object->CastChecked<BouncingArrow>();
			if (arrow != nullptr)
			{
				Sexy::Point& pt = arrow->m_Pos;
				int offsetY = arrow->m_OffsetY;
				int rot = arrow->m_Rot;
				int order = arrow->m_RenderOrder;
				PopAnimRigPtr& arrowRig = arrow->m_arrowRig;
				PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_GAMEOBJECTS------BouncingArrow---pt:%d,%d, offsetY:%d, rot:%d, order:%d", pt.mX, pt.mY, offsetY, rot, order);
				int width = 52;
				int height = 42;
				if (arrowRig.IsValid())
				{
					Sexy::Rect rigRect(0, 0, 0, 0);
					arrowRig->CalcRigDrawingRect(rigRect);
					Sexy::Rect rect = INV_S(rigRect);
					width = rect.mWidth;
					height = rect.mHeight;
					PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_GAMEOBJECTS------BouncingArrow---pt:%d,%d, rect:%d,%d,%d,%d", pt.mX, pt.mY, rect.mX, rect.mY, width, height);
				}
				else
				{
					PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_GAMEOBJECTS------PopAnimRigPtr---IsValid");
				}
				Sexy::Rect rt(INV_S(pt.mX) - width / 2, INV_S(pt.mY) - height / 2, width, height);
				Sexy::Rect hitRect = rt;
				if (rot == 0)
					hitRect.mY = hitRect.mY + height * 3 / 2;
				else if (rot == 90)
					hitRect.mX = hitRect.mX + width * 3 / 2;
				else if (rot == 180)
					hitRect.mY = hitRect.mY - height * 3 / 2;
				else if (rot == 270)
					hitRect.mX = hitRect.mX - width * 3 / 2;
				PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_GAMEOBJECTS------BouncingArrow---pt:%d,%d, rect:%d,%d,%d,%d", pt.mX, pt.mY, rt.mX, rt.mY, rt.mWidth, rt.mHeight);
				if (gLawnApp->m_board != nullptr)
				{
					gLawnApp->m_board->TranslateBoardRectToScreenRect(rt);
					gLawnApp->m_board->TranslateBoardRectToScreenRect(hitRect);
				}
				PrintLog(ANDROID_LOG_INFO, "DoFindArrowGuide---TABLE_GAMEOBJECTS------BouncingArrow---pt:%d,%d, rect:%d,%d,%d,%d", pt.mX, pt.mY, rt.mX, rt.mY, rt.mWidth, rt.mHeight);
				std::string hashID = GetHashID(arrow);
				PrintLog("---DoFindArrowGuide---AddDataGuide---TABLE_GAMEOBJECTS---hashID:%s", hashID.c_str());
				if (hashID.compare("1429785092") != 0)
					AddDataGuide(hashID, (long)arrow, hitRect, hitRect, false, g);
				return true;
			}
		}
	}
	return false;
}

void GameHelper::DoRemoveSettings(Sexy::Graphics* g)
{
	MainMenu* mainMenu = gLawnApp->GetMainMenu();
	if (mainMenu != nullptr)
	{
		SettingsDialog* dialog = mainMenu->m_settingsDialog;
		if (dialog != nullptr)
		{
			SettingsWidgetList* list = dialog->m_settingsList;
			if (list != nullptr)
			{
				Sexy::Widget* client = list->m_scrollingWidget->GetClientWidget();
				std::vector<Sexy::Widget*> widgets = list->m_widgets;
				bool removed = false;
				for (size_t i = 0; i < widgets.size(); i++)
				{
					Sexy::Widget* widget = widgets[i];
					if (widget->mParent == client)
					{
						Sexy::ButtonWidget* button = widget->CastChecked<Sexy::ButtonWidget>();
						if (button != nullptr && button->mLabel.compare(LANG_TRANS_SEXY_STRING("[SETTINGS_DEFINEID_TITLE]")) != 0
								&& button->mLabel.compare(LANG_TRANS_SEXY_STRING("[SETTINGS_DATASHARING_TITLE]")) != 0
								&& button->mLabel.compare(LANG_TRANS_SEXY_STRING("[SETTINGS_GAMECREDITS_TITLE]")) != 0
								&& button->mLabel.compare(LANG_TRANS_SEXY_STRING("[SETTINGS_HELP_TITLE]")) != 0
								&& button->mLabel.compare(LANG_TRANS_SEXY_STRING("[SETTING_LOGOUT_TITLE]")) != 0)
						{
							client->RemoveWidget(widget);
							removed = true;
						}
					}
				}
				if (removed)
				{
					int y = 0;
					Sexy::WidgetList::const_iterator it = client->mWidgets.begin();
					Sexy::WidgetList::const_iterator end = client->mWidgets.end();
					while (it != end)
					{
						Sexy::Widget* widget = *it;
						if (widget == nullptr)
						{
							++it;
							continue;
						}
						widget->Move(0, y + sDividerVerticalImage->mHeight);
						y += widget->mHeight;
						++it;
					}
					client->Resize(0, 0, list->mWidth, y);
					Sexy::Rect rect((int)UI_S(25.0f), (int)UI_S(80.0f), (int)UI_S(408.0f), (int)UI_S(360.0f));
					list->Resize(rect.mX, rect.mY, rect.mWidth, rect.mHeight);
				}
			}
		}
	}
}

/////////////// Data ///////////////

void GameHelper::DoClearData()
{
	mIsConveyor = false;
	mIsPVP = false;
	mIsBoard = false;
	mHasStartGameButton = false;
	mNodeScaleX = 1.0f;
	mNodeScaleY = 1.0f;
	mNodeOffsetX = 0.0f;
	mNodeOffsetY = 0.0f;
	mLayerName = "Nomal";
	if (mDatas.size() > 0)
	{
		for (std::vector<XYGameData*>::iterator it = mDatas.begin(); it != mDatas.end(); it++)
		{
			XYGameData* pData = *it;
			if (pData != nullptr)
				delete pData;
		}
		mDatas.clear();
	}
	if (mScrollDatas.size() > 0)
	{
		for (std::vector<XYGameData*>::iterator it = mScrollDatas.begin(); it != mScrollDatas.end(); it++)
		{
			XYGameData* pData = *it;
			if (pData != nullptr)
				delete pData;
		}
		mScrollDatas.clear();
	}
	mRectParents.clear();
	mRectUncles.clear();
}

void GameHelper::DoArrangeData()
{
	if (mDatas.size() > 1)
		DoArrangeXYGameDatas(&mDatas);
}

void GameHelper::DoArrangeXYGameDatas(std::vector<XYGameData*>* i_datas)
{
	if (mLayerName == "Widget_ZombieMain" || mLayerName == "RailCart")
		return;
	if (i_datas->size() > 1)
	{
		Sexy::Rect rect(0, 0, 0, 0);
		Sexy::Rect otherRect(0, 0, 0, 0);
		for (int i = 0; i < i_datas->size() - 1; i++)
		{
			XYGameData* pData = i_datas->at(i);
			rect.mX = pData->mDrawRect.x;
			rect.mY = pData->mDrawRect.y;
			rect.mWidth = pData->mDrawRect.width;
			rect.mHeight = pData->mDrawRect.height;
			if (pData->mType == XYUI_SCROLL)
				DoArrangeXYGameDatas(pData->mChildren);
			for (int j = i + 1; j < i_datas->size(); j++)
			{
				XYGameData* pOther = i_datas->at(j);
				otherRect.mX = pOther->mDrawRect.x;
				otherRect.mY = pOther->mDrawRect.y;
				otherRect.mWidth = pOther->mDrawRect.width;
				otherRect.mHeight = pOther->mDrawRect.height;
				if (pOther->mType != XYUI_SCROLL && CheckRectContains(otherRect, rect))
				{
					std::vector<XYGameData*>::iterator it = i_datas->begin() + j;
					XYGameData* pRemove = *it;
					i_datas->erase(it);
					j--;
					if (pRemove != nullptr)
						delete pRemove;
				}
				else if (pData->mType != XYUI_SCROLL && CheckRectContains(rect, otherRect))
				{
					std::vector<XYGameData*>::iterator it = i_datas->begin() + i;
					XYGameData* pRemove = *it;
					i_datas->erase(it);
					i--;
					if (pRemove != nullptr)
						delete pRemove;
					break;
				}
			}
		}
	}
	else if (i_datas->size() == 1)
	{
		XYGameData* pData = i_datas->at(0);
		if (pData->mType == XYUI_SCROLL)
			DoArrangeXYGameDatas(pData->mChildren);
	}
}

void GameHelper::DoCopyData()
{
	if (mScrollDatas.size() > 0)
		GameLogic::GetInstance()->AddDatas(mScrollDatas, nullptr);
	if (mDatas.size() > 0)
		GameLogic::GetInstance()->AddDatas(mDatas, nullptr);
}

void GameHelper::AddData(DTransformNode* i_node, Sexy::Graphics* g)
{
	XYUIType type = CheckUIType(i_node);
	Sexy::Rect rect = GetHitRect(i_node);
	std::string hashID = GetHashID(i_node);
	if (type == XYUI_SCROLL)
	{
		PrintLog("---AddData---DTransformNode---1---SCROLL");
	}
	else
	{
		type = CheckCloseUI(i_node) ? XYUI_CLOSE : XYUI_NOMAL;
		PrintLog("---AddData---DTransformNode---1---else---hashID:%s", hashID.c_str());
		AddData(hashID, (long)i_node, rect, rect, type, g, "");
	}
}

void GameHelper::AddData(UIWidget* i_widget, Sexy::Graphics* g)
{
	Sexy::Rect rect = GetHitRect(i_widget);
	Sexy::Rect drawRect = i_widget->GetDrawRect();
	std::string hashID = GetHashID(i_widget);
	XYUIType type = CheckUIType(i_widget);
	XYGameData* pData = nullptr;
	if (type == XYUI_SCROLL)
	{
		PrintLog("---AddData---UIWidget---1---SCROLL");
	}
	else
	{
		PrintLog("---AddData---UIWidget---1---else---hashID:%s", hashID.c_str());
		std::string className = i_widget->GetClass()->GetName();
		if (className.compare("SunBank") == 0 || className.compare("GemBank") == 0)
		{
			pData = AddData(hashID, (long)i_widget, rect, rect, type, g, className);
		}
		else if (className.compare("WorldMap_GemBank") == 0)
		{
			Sexy::Rect bankRect(rect.mX, drawRect.mY, rect.mWidth, drawRect.mHeight);
			pData = AddData(hashID, (long)i_widget, bankRect, rect, type, g, className);
		}
		else if (className.compare("WorldMap_ZMatchTicketBank") == 0)
		{
			Sexy::Rect bankRect(rect.mX + rect.mWidth / 8, drawRect.mY, rect.mWidth, drawRect.mHeight);
			pData = AddData(hashID, (long)i_widget, bankRect, rect, type, g, className);
		}
		else if (className.compare("WorldMap_CoinBank") == 0)
		{
			Sexy::Rect bankRect(drawRect.mX + drawRect.mWidth * 3 / 8, drawRect.mY, drawRect.mWidth, drawRect.mHeight);
			pData = AddData(hashID, (long)i_widget, bankRect, rect, type, g, className);
		}
		else if (className.compare("PlantfoodUI") == 0)
		{
			Sexy::Rect bankRect(drawRect.mX - drawRect.mWidth / 4, drawRect.mY, drawRect.mWidth, drawRect.mHeight);
			pData = AddData(hashID, (long)i_widget, bankRect, rect, type, g, className);
		}
		else if (className.compare("UINewPVPSunIncreaseBank") == 0)
		{
			Sexy::Rect buttonRect = i_widget->CastChecked<UINewPVPSunIncreaseBank>()->m_buttonRect;
			Sexy::Rect bankRect(buttonRect.mX, buttonRect.mY, buttonRect.mWidth, buttonRect.mHeight);
			pData = AddData(hashID, (long)i_widget, buttonRect, buttonRect, type, g, className);
		}
		else if (className.compare("UIAnniversaryInfoButton") == 0)
		{
			Sexy::Rect bankRect(rect.mX - drawRect.mWidth * 3 / 8, rect.mY - drawRect.mWidth / 16, rect.mWidth, rect.mHeight);
			pData = AddData(hashID, (long)i_widget, bankRect, rect, type, g, className);
		}
		else
		{
			pData = AddData(hashID, (long)i_widget, drawRect, rect, type, g, className);
		}
	}
	if (pData != nullptr)
	{
		if (type == XYUI_SEEDPACKET || type == XYUI_PLANTFOOD || type == XYUI_ARTIFACT || type == XYUI_SHOVEL)
			pData->mDragType = 1;
		else if (type == XYUI_GRID)
			pData->mDragType = 3;
	}
}

XYGameData* GameHelper::AddData(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, XYUIType i_type, Sexy::Graphics* g, std::string i_name)
{
	XYGameData* pScroll = nullptr;
	if (mScrollDatas.size() > 0)
		pScroll = mScrollDatas[mScrollDatas.size() - 1];
	int id = atoi(i_hashId.c_str());
	XYRect hitRect(i_hitRect.mX, i_hitRect.mY, i_hitRect.mWidth, i_hitRect.mHeight);
	XYRect drawRect(i_drawRect.mX, i_drawRect.mY, i_drawRect.mWidth, i_drawRect.mHeight);
	XYGameData* pData = new XYGameData(id, hitRect, drawRect);
	pData->mType = i_type;
	pData->mPID = i_pid;
	if (pScroll != nullptr && pScroll->mType == XYUI_SCROLL)
		pScroll->mChildren->push_back(pData);
	else
		mDatas.push_back(pData);
	return pData;
}

XYGameData* GameHelper::AddData(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, bool i_isClose, Sexy::Graphics* g, std::string i_name)
{
	XYGameData* pScroll = nullptr;
	if (mScrollDatas.size() > 0)
		pScroll = mScrollDatas[mScrollDatas.size() - 1];
	int id = atoi(i_hashId.c_str());
	XYRect hitRect(i_hitRect.mX, i_hitRect.mY, i_hitRect.mWidth, i_hitRect.mHeight);
	XYRect drawRect(i_drawRect.mX, i_drawRect.mY, i_drawRect.mWidth, i_drawRect.mHeight);
	XYGameData* pData = new XYGameData(id, hitRect, drawRect);
	if (i_isClose)
		pData->mType = XYUI_CLOSE;
	pData->mPID = i_pid;
	if (pScroll == nullptr || pScroll->mType != XYUI_SCROLL)
	{
		mDatas.push_back(pData);
	}
	else
	{
		pData->mScrollParent = pScroll;
		pScroll->mChildren->push_back(pData);
	}
	return pData;
}

XYGameData* GameHelper::AddGridData(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, int i_plantType, Sexy::Graphics* g, std::string i_name)
{
	XYGameData* pData = AddData(i_hashId, i_pid, i_drawRect, i_hitRect, XYUI_GRID, g, i_name);
	pData->mPlantType = i_plantType;
	pData->mPID = i_pid;
	pData->mDragType = 3;
	if (i_plantType & 19)
		pData->mDragType = 1;
	return pData;
}

XYGameData* GameHelper::AddDataGuide(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, bool i_hide, Sexy::Graphics* g)
{
	XYGameData* pScroll = nullptr;
	if (mScrollDatas.size() > 0)
		pScroll = mScrollDatas[mScrollDatas.size() - 1];
	int id = atoi(i_hashId.c_str());
	XYRect hitRect(i_hitRect.mX, i_hitRect.mY, i_hitRect.mWidth, i_hitRect.mHeight);
	XYRect drawRect(i_drawRect.mX, i_drawRect.mY, i_drawRect.mWidth, i_drawRect.mHeight);
	XYGameData* pData = new XYGameData(id, hitRect, drawRect);
	pData->mPID = i_pid;
	pData->mType = XYUI_GUIDE;
	pData->mHide = i_hide;
	if (pScroll != nullptr && pScroll->mType == XYUI_SCROLL)
		pScroll->mChildren->push_back(pData);
	else
		mDatas.push_back(pData);
	return pData;
}

XYGameData* GameHelper::AddDataScroll(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_containerRect, XYScrollType i_scrollType, Sexy::Graphics* g)
{
	XYGameData* pScroll = nullptr;
	if (mScrollDatas.size() > 0)
		pScroll = mScrollDatas[mScrollDatas.size() - 1];
	int id = atoi(i_hashId.c_str());
	XYRect drawRect(i_drawRect.mX, i_drawRect.mY, i_drawRect.mWidth, i_drawRect.mHeight);
	XYGameData* pData = new XYGameData(id, drawRect);
	pData->mType = XYUI_SCROLL;
	pData->mScrollType = i_scrollType;
	pData->mContainerRect = XYRect(i_containerRect.mX, i_containerRect.mY, i_containerRect.mWidth, i_containerRect.mHeight);
	pData->mPID = i_pid;
	if (pScroll != nullptr && pScroll->mType == XYUI_SCROLL)
		pScroll->mChildren->push_back(pData);
	else
		mDatas.push_back(pData);
	return pData;
}

XYGameData* GameHelper::AddDataSlider(std::string i_hashId, long i_pid, Sexy::Rect i_drawRect, Sexy::Rect i_hitRect, float i_stepValue, bool i_horizontal, Sexy::Graphics* g)
{
	XYGameData* pScroll = nullptr;
	if (mScrollDatas.size() > 0)
		pScroll = mScrollDatas[mScrollDatas.size() - 1];
	int id = atoi(i_hashId.c_str());
	XYRect hitRect(i_hitRect.mX, i_hitRect.mY, i_hitRect.mWidth, i_hitRect.mHeight);
	XYRect drawRect(i_drawRect.mX, i_drawRect.mY, i_drawRect.mWidth, i_drawRect.mHeight);
	XYGameData* pData = new XYGameData(id, hitRect, drawRect);
	pData->mType = XYUI_SLIDER;
	pData->mStepValue = i_stepValue;
	pData->mHorizontal = i_horizontal;
	pData->mPID = i_pid;
	if (pScroll != nullptr && pScroll->mType == XYUI_SCROLL)
		pScroll->mChildren->push_back(pData);
	else
		mDatas.push_back(pData);
	return pData;
}

void GameHelper::AddData(Sexy::Widget* i_widget, Sexy::Graphics* g)
{
	Sexy::Rect rect = GetHitRect(i_widget);
	std::string hashID = GetHashID(i_widget);
	Sexy::Rect hitRect = rect;
	if (hashID.compare("1912407722") == 0 || hashID.compare("1290002092") == 0)
	{
		hitRect.mX += hitRect.mWidth / 8;
		hitRect.mY += -(hitRect.mHeight / 8);
		rect.mX += hitRect.mWidth / 8;
		rect.mY += -(hitRect.mHeight / 8);
	}
	else if (hashID.compare("21436759") == 0)
	{
		hitRect.mX += -(hitRect.mWidth / 4);
		hitRect.mY += -(hitRect.mHeight / 4);
		rect.mX += -(hitRect.mWidth / 4);
		rect.mY += -(hitRect.mHeight / 4);
	}
	else if (hashID.compare("968932272") == 0 || hashID.compare("1722111885") == 0)
	{
		hitRect.mWidth = hitRect.mWidth / 30;
		rect.mWidth = hitRect.mWidth;
	}
	XYUIType type = CheckUIType(i_widget);
	if (type == XYUI_SLIDER)
	{
		PrintLog("---AddData---Widget---1---SLIDER---hashID:%s", hashID.c_str());
		Sexy::Slider* slider = i_widget->CastChecked<Sexy::Slider>();
		float value = slider->mVal;
		if (slider->mStepMode)
			value = (float)slider->mCurStep / (float)slider->mNumSteps;
		bool horizontal = slider->mHorizontal;
		Sexy::Image* thumb = slider->mThumbImage;
		if (horizontal)
			hitRect = Sexy::Rect(rect.mX + thumb->mWidth / 2, rect.mY, rect.mWidth - thumb->mWidth, rect.mHeight);
		else
			hitRect = Sexy::Rect(rect.mX, rect.mY + thumb->mHeight / 2, rect.mWidth, rect.mHeight - thumb->mHeight);
		if (!mIsTVOpt)
		{
			AddDataSlider(hashID, (long)i_widget, rect, hitRect, value, horizontal, g);
		}
		else if (mLayerName != "Pause")
		{
			AddDataSlider(hashID, (long)i_widget, rect, hitRect, value, horizontal, g);
		}
		else if (i_widget->mParent != nullptr)
		{
			Sexy::WidgetList widgets = i_widget->mParent->mWidgets;
			for (Sexy::WidgetList::iterator it = widgets.begin(); it != widgets.end(); it++)
			{
				Sexy::Widget* widget = *it;
				if (widget != nullptr && widget->mWidgets.size() == 0)
					widget->SetVisible(false);
			}
		}
	}
	else if (type == XYUI_SCROLL)
	{
		PrintLog("---AddData---Widget---1---SCROLL");
	}
	else
	{
		PrintLog("---AddData---Widget---1---else---hashID:%s", hashID.c_str());
		XYGameData* pData = AddData(hashID, (long)i_widget, rect, hitRect, type, g, "");
		std::string className = i_widget->GetClass()->GetName();
		if (className.compare("LevelEditorZombieCursorSlot") == 0)
			pData->mDragType = 3;
		if (hashID.compare("1448363266") == 0 || hashID.compare("1144297498") == 0 || hashID.compare("1446256981") == 0 || hashID.compare("1315014500") == 0
			|| hashID.compare("1579911043") == 0 || hashID.compare("1616155366") == 0 || hashID.compare("1647127314") == 0)
		{
			pData->mDragType = 1;
			PrintLog("---AddData---Widget---1---特殊处理  竞技-创意庭院");
		}
	}
}

/////////////// Checks ///////////////

XYUIType GameHelper::CheckUIType(Sexy::Widget* i_widget)
{
	if (i_widget == nullptr)
		return XYUI_NOMAL;
	std::string name = i_widget->GetClass()->GetName();
	if (name.compare("ScrollWidget") == 0 || name.compare("PVZ2UIScrollingWidget") == 0)
		return XYUI_SCROLL;
	if (name.compare("Slider") == 0)
		return XYUI_SLIDER;
	return CheckCloseUI(i_widget) ? XYUI_CLOSE : XYUI_NOMAL;
}

XYUIType GameHelper::CheckUIType(Sexy::WidgetContainer* i_widget)
{
	if (i_widget == nullptr)
		return XYUI_NOMAL;
	std::string name = i_widget->GetClass()->GetName();
	if (name.compare("ScrollWidget") == 0 || name.compare("PVZ2UIScrollingWidget") == 0)
		return XYUI_SCROLL;
	if (name.compare("Slider") == 0)
		return XYUI_SLIDER;
	return XYUI_NOMAL;
}

XYUIType GameHelper::CheckUIType(UIWidget* i_widget)
{
	if (i_widget == nullptr)
		return XYUI_NOMAL;
	std::string name = i_widget->GetClass()->GetName();
	if (name.compare(0, 10, "SeedPacket") == 0)
	{
		if (mIsBoard)
		{
			if (name.compare("SeedPacket_NewPVP") == 0)
			{
				Sexy::Rect rect = GetHitRect(i_widget);
				if (rect.mY + rect.mHeight > Sexy::gSexyApp->mHeight / 2)
					return XYUI_NOMAL;
			}
			if (gLawnApp->m_board != nullptr && gLawnApp->m_board->GetSeedChooser() == nullptr)
				return XYUI_SEEDPACKET;
		}
	}
	else if (name.compare("ShovelUI") == 0)
	{
		return XYUI_SHOVEL;
	}
	else if (name.compare("PlantfoodUI") == 0)
	{
		return XYUI_PLANTFOOD;
	}
	else if (name.compare("BoardArtifactButton") == 0)
	{
		BoardArtifactButton* button = i_widget->CastChecked<BoardArtifactButton>();
		if (button != nullptr)
		{
			PrintLog("---CheckUIType---UIWidget---BoardArtifactButton---_artifactID:%d", button->_artifactID);
			if (button->_artifactID == id_artifact_magicbeans || button->_artifactID == id_artifact_blackhole || button->_artifactID == id_artifact_meteor || button->_artifactID == id_artifact_evolution || button->_artifactID == id_artifact_acid)
				return XYUI_ARTIFACT;
		}
	}
	return CheckCloseUI(i_widget) ? XYUI_CLOSE : XYUI_NOMAL;
}

XYUIType GameHelper::CheckUIType(DTransformNode* i_node)
{
	if (i_node != nullptr)
		return XYUI_NOMAL;
	std::string name = i_node->getName();
	if (name.compare("scrollView") == 0)
		return XYUI_SCROLL;
	return XYUI_NOMAL;
}

bool GameHelper::CheckScrollUI(Sexy::WidgetContainer* i_widget)
{
	if (i_widget == nullptr)
		return false;
	std::string name = i_widget->GetClass()->GetName();
	if (name.compare("ScrollWidget") == 0 || name.compare("PVZ2UIScrollingWidget") == 0)
		return true;
	return false;
}

bool GameHelper::CheckCloseUI(Sexy::Widget* i_widget)
{
	if (i_widget == nullptr)
		return false;
	std::string className = i_widget->GetClass()->GetName();
	std::string type = i_widget->mWidgetType;
	std::string name = i_widget->mWidgetName;
	Sexy::Rect hitRect = i_widget->GetRect();
	Sexy::Rect rect = INV_S(hitRect);
	if (className.compare("ButtonWidget") == 0)
	{
		if (type.compare("UIButton") == 0)
		{
			if (name.compare("UIButton_0") == 0)
			{
				if (rect.mWidth == 78 && rect.mHeight == 60)
					return true;
			}
			else if (name.compare("UIButton_1") == 0)
			{
				if (rect.mWidth == 53 && rect.mHeight == 53)
					return true;
				if (rect.mWidth == 53 && rect.mHeight == 55)
					return true;
			}
			else
			{
				return name.compare("UIButton_Close") == 0 || name.compare("BtnClose") == 0 || name.compare("Btn_Close") == 0 || name.compare("buttonClose") == 0;
			}
		}
		else if (type.empty() && name.empty())
		{
			if (rect.mWidth == 53 && rect.mHeight == 55)
				return true;
			if (rect.mWidth == 53 && rect.mHeight == 49)
				return true;
			if (rect.mWidth == 48 && rect.mHeight == 48)
				return true;
			if (rect.mWidth == 64 && rect.mHeight == 66)
				return true;
			if (rect.mWidth == 60 && rect.mHeight == 60)
				return true;
			if (rect.mWidth == 60 && rect.mHeight == 53)
				return true;
			if (rect.mWidth == 61 && rect.mHeight == 54)
				return true;
			if (rect.mWidth == 46 && rect.mHeight == 48)
				return true;
			if (rect.mWidth == 45 && rect.mHeight == 45)
				return true;
			if (rect.mWidth == 62 && rect.mHeight == 62)
				return true;
			if (rect.mWidth == 170 && rect.mHeight == 74)
				return true;
		}
	}
	return false;
}

bool GameHelper::CheckMaskPanel(Sexy::Widget* i_widget)
{
	std::string name = i_widget->GetClass()->GetName();
	if (i_widget->mVisible && i_widget->mMouseVisible)
	{
		if (i_widget == i_widget->mWidgetManager->mBaseModalWidget)
		{
			PrintLog("---CheckMaskPanel---wg == wg->mWidgetManager->mBaseModalWidget");
			return true;
		}
		if (CheckFullScreen(i_widget->GetRect()))
		{
			PrintLog("---CheckMaskPanel---CheckFullScreen");
			return true;
		}
		if (i_widget == gLawnApp->GetPVPMapUI())
		{
			PrintLog("---CheckMaskPanel---GetPVPMapUI");
			return true;
		}
	}
	if (name.compare("WorldMap") == 0)
	{
		WorldMap* worldMap = i_widget->CastChecked<WorldMap>();
		if (worldMap->m_popupDialog != nullptr && worldMap->m_popupDialog->IsVisible())
		{
			PrintLog("---CheckMaskPanel---WorldMap");
			return true;
		}
		return true;
	}
	if (name.compare("Board") == 0)
	{
		PrintLog("---CheckMaskPanel---Board");
		return true;
	}
	if (name.compare("UniverseMap") == 0)
	{
		UniverseMap* universeMap = i_widget->CastChecked<UniverseMap>();
		if (universeMap != nullptr && universeMap->IsActived())
		{
			PrintLog("---CheckMaskPanel---UniverseMap");
			return true;
		}
	}
	else if (name.compare("DNodeWidget") == 0)
	{
		if (CheckFullScreen(i_widget->GetRect()))
		{
			PrintLog("---CheckMaskPanel---DNodeWidget");
			return true;
		}
	}
	else if (name.compare("Widget") == 0)
	{
		return i_widget->mWidgetName.compare("Widget_ZombieMain") == 0;
	}
	return false;
}

bool GameHelper::CheckUnnecessary(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return true;
	const std::string& name = i_node->getName();
	i_node->getTag();
	i_node->getPositionX();
	i_node->getPositionY();
	float width = i_node->getContentSize().x;
	float height = i_node->getContentSize().y;
	if (name.compare("emailInput") == 0)
	{
		PrintLog("---CheckUnnecessary---DTransformNode---1---emailInput");
		((DTextField*)i_node)->setText("kefu@xy51.com");
		i_node->getParent()->setVisible(false);
	}
	else if (name.compare("phoneInput") == 0)
	{
		PrintLog("---CheckUnnecessary---DTransformNode---1---phoneInput");
		((DTextField*)i_node)->setText("4000888628");
		i_node->getParent()->setVisible(false);
	}
	else if (name.compare("ageInput") == 0)
	{
		PrintLog("---CheckUnnecessary---DTransformNode---1---ageInput");
		i_node->getParent()->setVisible(false);
	}
	if (name.compare("imgCloseBtn") == 0 || name.compare("imgGreenBtn") == 0 || name.compare("imgGem") == 0 || name.compare("textSave") == 0
		|| name.compare("girlImg") == 0 || name.compare("girlText") == 0 || name.compare("boyImg") == 0 || name.compare("boyText") == 0
		|| name.compare("menu") == 0 || name.compare("descText") == 0 || name.compare("desc2Text") == 0 || name.compare("sexText") == 0
		|| name.compare("emailText") == 0 || name.compare("phoneText") == 0 || name.compare("ageText") == 0 || name.compare("inputFrame") == 0
		|| name.compare("emailInput") == 0 || name.compare("phoneInput") == 0 || name.compare("ageInput") == 0 || name.compare("rewardTitle") == 0
		|| name.compare("showText") == 0 || name.compare("sureText") == 0 || name.compare("sureText2") == 0)
		return true;
	return false;
}

bool GameHelper::CheckCloseUI(UIWidget* i_widget)
{
	if (i_widget == nullptr)
		return false;
	std::string name = i_widget->GetClass()->GetName();
	return name.compare("WorldMap_BackButton") == 0;
}

bool GameHelper::CheckCloseUI(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return false;
	std::string name = i_node->getName();
	if (name.compare("btnClose") == 0 || name.compare("closeButton") == 0)
		return true;
	if (name.empty())
	{
		Sexy::FRect rect = i_node->getContextRect();
		if ((int)(rect.mWidth + 0.5f) == 53 && (int)(rect.mHeight + 0.5f) == 55)
			return true;
		if ((int)(rect.mWidth + 0.5f) == 53 && (int)(rect.mHeight + 0.5f) == 49)
			return true;
	}
	else if (name.compare("button_back") == 0)
	{
		return true;
	}
	return false;
}

bool GameHelper::CheckMaskPanel(UIWidget* i_widget)
{
	std::string name = i_widget->GetClass()->GetName();
	bool isMask = i_widget->IsVisible() & i_widget->IsClickable();
	if (isMask)
	{
		Sexy::Rect rect = GetHitRect(i_widget);
		isMask = CheckFullScreen(rect);
	}
	return isMask;
}

bool GameHelper::CheckMaskPanel(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return false;
	if (i_node->isVisible() && i_node->getTouchDispatcher() != nullptr)
	{
		Sexy::Rect rect = GetHitRect(i_node);
		if (!CheckFullScreen(rect))
			return false;
		std::string hashID = GetHashID(i_node);
		const std::string& name = i_node->getName();
		if (hashID.compare("232630140") == 0 || hashID.compare("1277992122") == 0)
		{
			PrintLog("---CheckMaskPanel---特殊处理  开始游戏  Boss关卡");
			return false;
		}
		if (name.compare("menu2") == 0 && hashID.compare("1693958") == 0)
		{
			PrintLog("---CheckMaskPanel---特殊处理  周年庆-周年开扭蛋1");
			return false;
		}
		if (name.compare("detail_group") == 0 && hashID.compare("309457091") == 0)
		{
			PrintLog("---CheckMaskPanel---特殊处理  周年庆-周年开扭蛋2");
			return false;
		}
		return true;
	}
	return false;
}

bool GameHelper::CheckUnnecessary(Sexy::Widget* i_widget)
{
	if (i_widget == nullptr)
		return true;
	std::string className = i_widget->GetClass()->GetName();
	if (className.compare("Widget") == 0)
	{
		std::string type = i_widget->mWidgetType;
		std::string name = i_widget->mWidgetName;
		if (type.compare("UIImage") == 0)
		{
			bool isUnnecessary = name.compare("UIImage_BG") == 0 || name.compare("UIImage_Title") == 0 || name.compare("Content_Image") == 0 || name.compare("WidgetBack") == 0
				|| name.compare("UIImage_CurrencyBar") == 0 || name.compare("UIImage_InfoBar") == 0 || name.compare("UIImage_0") == 0;
			isUnnecessary = isUnnecessary || name.compare(0, 12, "UIImage_Step") == 0 || name.compare(0, 19, "UIImage_Reward_Back") == 0
				|| name.compare("UIImage_Progress_Back") == 0 || name.compare("UIImage_Progress_Bar") == 0 || name.compare("UIImage_Reward") == 0
				|| name.compare("PennyIcon") == 0 || name.compare("DialogBg") == 0;
			if (isUnnecessary)
				return true;
		}
		else if (type.compare("UIText") == 0)
		{
			if (name.compare("UIText_Title_Text") == 0 || name.compare("UIText_Return_Gem_Tip") == 0 || name.compare("UIText_0") == 0 || name.compare("UIText_Title") == 0
				|| name.compare(0, 11, "UIText_Step") == 0 || name.compare("Dialog") == 0 || name.compare("Question") == 0 || name.compare("QuestionTitle") == 0)
				return true;
		}
		else if (type.compare("Background") == 0)
		{
			if (name.compare("Background_0") == 0)
				return true;
		}
		else if (type.compare("Widget") == 0)
		{
			if (name.compare("Widget_Task_Back1") == 0)
				return true;
		}
		else if (type.empty())
		{
			if (name.compare("__auto_button_pane_") == 0)
				return true;
			if (name.empty() && i_widget->mWidth == 38 && i_widget->mHeight == 38)
				return true;
		}
	}
	else if (className.compare("WorldMap") == 0)
		return true;
	else if (className.compare("Board") == 0)
		return true;
	else if (className.compare("HotUIImage") == 0)
		return true;
	else if (className.compare("HotUIAnim") == 0)
		return true;
	else if (className.compare("HotUIPrefab") == 0)
		return true;
	else if (className.compare("HotUIWidget") == 0)
		return i_widget->mWidgets.size() != 0;
	else if (className.compare("HotUIButton") == 0)
		return true;
	else if (className.compare("JoustLandingScreenTopHUD") == 0)
		return true;
	else if (className.compare("DNodeWidget") == 0)
	{
		PrintLog("---CheckUnnecessary---Widget---DNodeWidget");
		DNodeWidget* nodeWidget = i_widget->CastChecked<DNodeWidget>();
		if (nodeWidget != nullptr)
		{
			if (nodeWidget->isTouchEnable())
			{
				DTouchEventDispatcher dispatcher = nodeWidget->m_touchDispatcher;
				std::vector<DTouchListener*> listeners = dispatcher.m_touchListeners;
				if (listeners.size() == 0)
					return true;
			}
			else
				return true;
		}
	}
	else if (className.compare("ButtonWidget") == 0)
	{
		Sexy::ButtonWidget* button = i_widget->CastChecked<Sexy::ButtonWidget>();
		SexyString label = button->mLabel == L"" ? L"NULL" : button->mLabel;
		std::string text = Sexy::SexyStringToUTF8String(label);
		if (text.compare("投诉点我") == 0)
		{
			button->SetVisible(false);
			return true;
		}
	}
	return false;
}

bool GameHelper::CheckUnnecessary(UIWidget* i_widget)
{
	if (i_widget == nullptr)
		return true;
	std::string className = i_widget->GetClass()->GetName();
	std::string sheetName = "";
	const wchar_t* sheet = i_widget->m_propertySheetName.GetString();
	if (sheet != nullptr)
		sheetName = Sexy::WStringToUTF8String(sheet);
	i_widget->GetPtr().GetId();
	Sexy::Rect rect = i_widget->GetRect();
	if (className.compare("WorldMap_TopBar") == 0)
		return sheetName.compare("UIWorldMapTopBar") == 0;
	if (className.compare("WorldMap_LuaButtonsDelegate") == 0)
		return sheetName.compare("UIWorldMapLuaVirtualBtns") == 0;
	if (className.compare("CustomLevelAds") == 0)
	{
		i_widget->SetVisible(false);
		return true;
	}
	return false;
}

bool GameHelper::CheckContainHashId(std::string i_hashId)
{
	return false;
}

bool GameHelper::CheckButtonWidgetIsPVZ2UIButton(Sexy::ButtonWidget* i_button)
{
	std::vector<int> sizes = calcVirtualSize(i_button, ANDROID_LOG_INFO);
	return sizes.size() == 2 && sizes[0] == 105 && sizes[1] == 3;
}

std::vector<int> GameHelper::calcVirtualSize(void* i_object, int i_priority)
{
	std::vector<int> sizes;
	if (i_object == nullptr)
		return sizes;
	int count = 0;
	int total = 0;
	int zeros = -2;
	for (int i = 0; zeros <= 1; i++)
	{
		int value = *((long*)*(long*)i_object + i);
		if (abs(value) > 65535)
		{
			count++;
			total++;
			zeros = 0;
			continue;
		}
		if (value != 0)
		{
			zeros = 0;
			continue;
		}
		zeros++;
		if (count > 0)
		{
			sizes.push_back(count);
			count = 0;
		}
	}
	std::string text = "---calcVirtualSize---虛函数个数：" + std::to_string(total) + "， 主虛表：";
	for (size_t i = 0; i < sizes.size();)
		text += std::to_string(sizes[i++]) + ", 次虛表：";
	PrintLog(i_priority, text.c_str());
	return sizes;
}

/////////////// Rects ///////////////

bool GameHelper::CheckFullScreen(Sexy::Rect i_rect)
{
	int width = Sexy::gSexyApp->mWidth;
	int height = Sexy::gSexyApp->mHeight;
	return i_rect.Contains(5, 5) && i_rect.Contains(width - 10, height - 10);
}

bool GameHelper::CheckRectContains(Sexy::Rect i_parent, Sexy::Rect i_rect)
{
	return i_parent.Contains(i_rect.mX + 10, i_rect.mY + 10) && i_parent.Contains(i_rect.mX + i_rect.mWidth - 20, i_rect.mY + i_rect.mHeight - 20);
}

bool GameHelper::CheckRectIn(Sexy::Rect i_parent, Sexy::Rect i_rect)
{
	Sexy::Rect rect = i_parent;
	rect.mX += (int)(gLawnApp->m_uIScaleAmount * 5.0f);
	rect.mY += (int)(gLawnApp->m_uIScaleAmount * 5.0f);
	rect.mWidth -= (int)(gLawnApp->m_uIScaleAmount * 5.0f) * 2;
	rect.mHeight -= (int)(gLawnApp->m_uIScaleAmount * 5.0f) * 2;
	return rect.Contains(i_rect.mX + i_rect.mWidth / 2, i_rect.mY + i_rect.mHeight / 2);
}

bool GameHelper::CheckRectIn(std::vector<Sexy::Rect> i_parents, Sexy::Rect i_rect)
{
	for (std::vector<Sexy::Rect>::iterator it = i_parents.begin(); it != i_parents.end(); it++)
	{
		Sexy::Rect rect = *it;
		if (CheckRectIn(rect, i_rect))
			return true;
	}
	return false;
}

bool GameHelper::CheckRectNeeded(Sexy::Rect i_rect)
{
	return i_rect.mWidth > 0 && i_rect.mHeight > 0;
}

Sexy::Rect GameHelper::GetHitRect(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return Sexy::Rect(0, 0, 0, 0);
	DVec2 scale = GetScale(i_node);
	Sexy::FRect rect = i_node->getContextRect();
	int width = (int)(S(rect.mWidth) * scale.x + 0.5f);
	int height = (int)(S(rect.mHeight) * scale.y + 0.5f);
	DMatrix mat = i_node->getNodeToWorldTransform();
	if (i_node->isIgnoreAnchorPointForPosition())
	{
		DVec2 anchor = i_node->getAnchorPoint();
		return Sexy::Rect((int)(S(rect.mX) + mNodeOffsetX + mat.tx - anchor.x * width - 0.5f), (int)(S(rect.mY) + mNodeOffsetY + mat.ty - anchor.y * height - 0.5f), width, height);
	}
	return Sexy::Rect((int)(S(rect.mX) + mNodeOffsetX + mat.tx - 0.5f), (int)(S(rect.mY) + mNodeOffsetY + mat.ty - 0.5f), width, height);
}

Sexy::Rect GameHelper::GetHitRect(Sexy::Widget* i_widget)
{
	if (i_widget == nullptr)
		return Sexy::Rect(0, 0, 0, 0);
	if (i_widget != nullptr)
	{
		PlantTrialViewUI* view = gLawnApp->GetPlantTrialView();
		if (view != nullptr && (view->m_pPlantLevelUpListView == i_widget || view->m_pPlantLevelUpListView->m_plantDisplay == i_widget))
		{
			PrintLog("---GetHitRect---Widget---m_iBaseX:%d, m_iBaseY:%d => %d,%d", view->m_iBaseX, view->m_iBaseY, INV_S(view->m_iBaseX), INV_S(view->m_iBaseY));
			PrintLog("---GetHitRect---Widget---mWidth:%d, mHeight:%d => %d, %d => %d, %d", i_widget->mWidth, i_widget->mHeight, INV_S(i_widget->mWidth), INV_S(i_widget->mHeight), S(i_widget->mWidth), S(i_widget->mHeight));
			return Sexy::Rect(view->m_iBaseX + i_widget->mX, view->m_iBaseY + i_widget->mY, i_widget->mWidth, i_widget->mHeight);
		}
		return Sexy::Rect(i_widget->GetAbsPos().mX, i_widget->GetAbsPos().mY, i_widget->mWidth, i_widget->mHeight);
	}
	return Sexy::Rect(0, 0, 0, 0);
}

Sexy::Rect GameHelper::GetHitRect(UIWidget* i_widget)
{
	if (i_widget == nullptr)
		return Sexy::Rect(0, 0, 0, 0);
	return i_widget->GetHitRect();
}

Sexy::Rect GameHelper::GetHitRect(BoardEntity* i_entity, Board* i_board)
{
	if (i_entity == nullptr || i_board == nullptr)
		return Sexy::Rect(0, 0, 0, 0);
	Sexy::Rect rect = i_entity->GetCollisionRect();
	i_board->TranslateBoardRectToScreenRect(rect);
	return rect;
}

Sexy::Rect GameHelper::GetFullScreenRect()
{
	return Sexy::Rect(0, 0, Sexy::gSexyApp->mWidth, Sexy::gSexyApp->mHeight);
}

Sexy::Rect GameHelper::GetCustomRect()
{
	return Sexy::Rect(-20, -20, Sexy::gSexyApp->mWidth / 2, Sexy::gSexyApp->mHeight / 2);
}

Sexy::Rect GameHelper::GetLastRectParent()
{
	Sexy::Rect rect = GetFullScreenRect();
	if (mRectParents.size() > 0)
		rect = mRectParents[mRectParents.size() - 1];
	return rect;
}

std::vector<Sexy::Rect> GameHelper::GetLastRectUncle()
{
	std::vector<Sexy::Rect> rects;
	if (mRectUncles.size() > 0)
		rects = mRectUncles[mRectUncles.size() - 1];
	return rects;
}

Sexy::Rect GameHelper::GetScrollRectByChildren(XYGameData* i_data)
{
	Sexy::Rect rect(gLawnApp->mScreenBounds.mX + gLawnApp->mScreenBounds.mWidth, gLawnApp->mScreenBounds.mY + gLawnApp->mScreenBounds.mHeight, 0, 0);
	if (i_data->mType == XYUI_SCROLL)
	{
		for (std::vector<XYGameData*>::iterator it = i_data->mChildren->begin(); it != i_data->mChildren->end(); it++)
		{
			XYGameData* pData = *it;
		}
	}
	return rect;
}

DVec2 GameHelper::GetScale(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return DVec2(0.0f, 0.0f);
	DVec2 scale = i_node->getScaleXY();
	i_node = i_node->getParent();
	while (i_node != nullptr)
	{
		const DVec2& parentScale = i_node->getScaleXY();
		i_node = i_node->getParent();
		scale.x *= parentScale.x;
		scale.y *= parentScale.y;
	}
	return scale;
}

Sexy::FPoint GameHelper::TransformWorldMapPointToScreen(WorldMapCamera* i_camera, Sexy::SexyVector2 i_origin, float i_x, float i_y)
{
	if (i_camera == nullptr)
		return Sexy::FPoint(0.0f, 0.0f);
	Sexy::FPoint pos = i_camera->TransformPointToCamera(i_x, i_y);
	pos.mX -= i_origin.x;
	pos.mY -= i_origin.y;
	return pos;
}

int GameHelper::CalcDepth(Sexy::WidgetContainer* i_widget)
{
	if (i_widget == nullptr)
		return -1;
	int depth = 0;
	Sexy::WidgetContainer* parent = i_widget->mParent;
	while (parent != nullptr)
	{
		depth++;
		parent = parent->mParent;
	}
	return depth;
}

int GameHelper::CalcDepth(UIWidget* i_widget)
{
	if (i_widget == nullptr)
		return -1;
	int depth = 0;
	UIWidget* parent = i_widget->getParentPtr().Get();
	while (parent != nullptr)
	{
		depth++;
		parent = parent->getParentPtr().Get();
	}
	return depth;
}

int GameHelper::CalcDepth(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return -1;
	int depth = 0;
	DTransformNode* parent = i_node->getParent();
	while (parent != nullptr)
	{
		depth++;
		parent = parent->getParent();
	}
	return depth;
}

int GameHelper::FixInt(int i_value)
{
	return (int)((i_value + 0.9999f) / gLawnApp->m_scaleAmount) / 10;
}

int GameHelper::FixInt2(float i_value)
{
	return (int)(i_value + 0.5f) / 10;
}

/////////////// Hash ///////////////

std::string GameHelper::GetHashID(Board* i_board, int i_col, int i_row)
{
	if (i_board == nullptr)
		return "0";
	std::string className = i_board->GetClass()->GetName();
	std::string type = i_board->mWidgetType;
	std::string name = i_board->mWidgetName;
	std::stringstream ss;
	ss << className << type << name << i_col << i_row;
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(BoardEntity* i_entity, int i_index)
{
	if (i_entity == nullptr)
		return "0";
	std::string className = i_entity->GetClass()->GetName();
	std::string name = "";
	Sexy::SexyVector3 pos = i_entity->GetPosition();
	std::stringstream ss;
	if (name.compare("AirMissileLauncher") == 0)
		ss << className << i_index << name;
	else
		ss << className << i_index << name << (int)(pos.x + 0.5) << (int)(pos.y + 0.5) << (int)(pos.z + 0.5);
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(Effect_BouncingArrow* i_arrow)
{
	if (i_arrow == nullptr)
		return "0";
	std::string className = i_arrow->GetClass()->GetName();
	int layer = i_arrow->GetRenderLayer();
	bool visibility = i_arrow->GetVisibility();
	float rotation = i_arrow->m_rotationRads;
	Sexy::Rect rect = i_arrow->m_clipRect;
	rect = INV_S(rect);
	std::stringstream ss;
	ss << className << layer << visibility << rotation << rect.mX << rect.mY << rect.mWidth << rect.mHeight;
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(CamelMinigameModule* i_module)
{
	if (i_module == nullptr)
		return "0";
	std::string className = i_module->GetClass()->GetName();
	Sexy::Point pos = i_module->m_bouncingArrowPos;
	int state = i_module->m_state;
	int cardState = i_module->m_cardState;
	int waveCounter = i_module->m_lastWaveCounter;
	int camelsTouched = i_module->m_totalCamelsTouched;
	std::stringstream ss;
	ss << className << state << cardState << waveCounter << camelsTouched << pos.mX << pos.mY;
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(MapEventItem* i_item)
{
	if (i_item == nullptr)
		return "0";
	std::string name = i_item->GetName();
	std::string text = i_item->GetDisplayText();
	int x = (int)(i_item->GetPosition().x + 0.5);
	int y = (int)(i_item->GetPosition().y + 0.5);
	Sexy::ImagePtr image = nullptr;
	Sexy::Point offset;
	i_item->GetImageData(image, offset);
	int width = 100;
	int height = 100;
	if (image.IsValid())
	{
		width = image.GetPtr()->GetWidth();
		height = image.GetPtr()->GetHeight();
	}
	std::stringstream ss;
	ss << name << text << x << y << width << height;
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(PVPHouseData* i_house, PVPMapUI* i_mapUI)
{
	if (i_house == nullptr || i_mapUI == nullptr)
		return "0";
	std::string className = i_mapUI->GetClass()->GetName();
	std::string type = i_mapUI->mWidgetType;
	std::string name = i_mapUI->mWidgetName;
	int houseId = i_house->houseId;
	int x = (int)(i_house->pos.x + 0.5);
	int y = (int)(i_house->pos.y + 0.5);
	int width = i_house->btn_rect.mWidth;
	int height = i_house->btn_rect.mHeight;
	if (i_house->btn_imageA)
	{
		width = i_house->btn_imageA.Get()->mWidth;
		height = i_house->btn_imageA.Get()->mHeight;
	}
	std::stringstream ss;
	ss << className << type << name << houseId << x << y << width << height;
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(BouncingArrow* i_arrow)
{
	if (i_arrow == nullptr)
		return "0";
	std::string className = i_arrow->GetClass()->GetName();
	int rot = i_arrow->m_Rot;
	int order = i_arrow->m_RenderOrder;
	const Sexy::Point& pos = i_arrow->m_Pos;
	std::stringstream ss;
	ss << className << order << rot << pos.mX << pos.mY;
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(std::string i_str)
{
	int hash = getHashCodeByString(i_str.c_str());
	std::stringstream ss;
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

int GameHelper::getHashCodeByString(const char* i_str)
{
	int hash = 0;
	unsigned int length = strlen(i_str);
	const char* end = i_str + length;
	while (i_str < end)
	{
		hash *= 16777619;
		hash ^= (unsigned char)toupper(*i_str++);
	}
	return (hash ^ (hash >> 31)) - (hash >> 31);
}

std::string GameHelper::GetHashID(Sexy::WidgetContainer* i_widget)
{
	if (i_widget == nullptr)
		return "0";
	std::string className = i_widget->GetClass()->GetName();
	std::string type = "";
	std::string name = "";
	if (className.compare("Widget") == 0)
	{
		type = ((Sexy::Widget*)i_widget)->mWidgetType;
		name = ((Sexy::Widget*)i_widget)->mWidgetName;
	}
	i_widget->GetClass()->GetRtId();
	int x = FixInt(i_widget->mX);
	int y = FixInt(i_widget->mY);
	int width = FixInt(i_widget->mWidth);
	int height = FixInt(i_widget->mHeight);
	std::vector<int> positions;
	positions.push_back(x);
	positions.push_back(y);
	std::stringstream ss;
	ss << className << type << name << width << height;
	bool isScroll = false;
	Sexy::WidgetContainer* parent = i_widget->mParent;
	for (int i = 0; parent != nullptr; i++)
	{
		if (i >= 4)
			break;
		std::string parentName = parent->GetClass()->GetName();
		if (parentName.compare("Widget") == 0)
		{
			type = ((Sexy::Widget*)parent)->mWidgetType;
			name = ((Sexy::Widget*)parent)->mWidgetName;
		}
		else
		{
			type = "";
			name = "";
		}
		parent->GetClass()->GetRtId();
		x = FixInt(parent->mX);
		y = FixInt(parent->mY);
		int parentWidth = FixInt(parent->mWidth);
		int parentHeight = FixInt(parent->mHeight);
		ss << parentName << type << name << parentWidth << parentHeight;
		if (CheckScrollUI(parent))
			isScroll = true;
		positions.push_back(x);
		positions.push_back(y);
		parent = parent->mParent;
	}
	if (CheckScrollUI(parent))
		isScroll = true;
	if (!isScroll)
	{
		for (std::vector<int>::iterator it = positions.begin(); it != positions.end(); it++)
			ss << *it;
	}
	positions.clear();
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(UIWidget* i_widget)
{
	if (i_widget == nullptr)
		return "0";
	std::string className = i_widget->GetClass()->GetName();
	std::string sheetName = "";
	const wchar_t* sheet = i_widget->m_propertySheetName.GetString();
	if (sheet != nullptr)
		sheetName = Sexy::WStringToUTF8String(sheet);
	i_widget->GetPtr().GetId();
	Sexy::Rect rect = i_widget->GetRect();
	int x = FixInt(rect.mX);
	int y = FixInt(rect.mY);
	int width = FixInt(rect.mWidth);
	int height = FixInt(rect.mHeight);
	bool usePos = true;
	if (mIsConveyor)
		usePos = className.compare("SeedPacket") != 0;
	std::vector<int> positions;
	positions.push_back(x);
	positions.push_back(y);
	std::stringstream ss;
	ss << className << sheetName << width << height;
	UIWidget* parent = i_widget->getParentPtr().Get();
	for (int i = 0; parent != nullptr; i++)
	{
		if (i >= 4)
			break;
		std::string parentName = parent->GetClass()->GetName();
		std::string parentSheet = "";
		const wchar_t* sheet = i_widget->m_propertySheetName.GetString();
		if (sheet != nullptr)
			parentSheet = Sexy::WStringToUTF8String(sheet);
		parent->GetClass()->GetRtId();
		rect = i_widget->GetRect();
		x = FixInt(rect.mX);
		y = FixInt(rect.mY);
		int parentWidth = FixInt(rect.mWidth);
		int parentHeight = FixInt(rect.mHeight);
		ss << parentName << parentSheet << parentWidth << parentHeight;
		positions.push_back(x);
		positions.push_back(y);
		parent = parent->getParentPtr().Get();
	}
	if (usePos)
	{
		for (std::vector<int>::iterator it = positions.begin(); it != positions.end(); it++)
			ss << *it;
	}
	positions.clear();
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

std::string GameHelper::GetHashID(DTransformNode* i_node)
{
	if (i_node == nullptr)
		return "0";
	std::string name = i_node->getName();
	int tag = i_node->getTag();
	float x = i_node->getPositionX();
	float y = i_node->getPositionY();
	int width = (int)(i_node->getContentSize().x + 0.5f);
	int height = (int)(i_node->getContentSize().y + 0.5f);
	int fixX = FixInt2((int)(x + 0.5f));
	int fixY = FixInt2((int)(y + 0.5f));
	width = FixInt2(width);
	height = FixInt2(height);
	std::stringstream ss;
	ss << name << tag << fixX << fixY << width << height;
	DTransformNode* parent = i_node->getParent();
	for (int i = 0; parent != nullptr; i++)
	{
		if (i >= 4)
			break;
		std::string parentName = parent->getName();
		tag = parent->getTag();
		x = parent->getPositionX();
		y = parent->getPositionY();
		width = (int)(parent->getContentSize().x + 0.5f);
		height = (int)(parent->getContentSize().y + 0.5f);
		fixX = FixInt2((int)(x + 0.5f));
		fixY = FixInt2((int)(y + 0.5f));
		width = FixInt2(width);
		height = FixInt2(height);
		ss << parentName << tag << fixX << fixY << width << height;
		parent = parent->getParent();
	}
	int hash = getHashCodeByString(ss.str().c_str());
	ss.clear();
	ss.str("");
	ss << abs(hash);
	std::string result = ss.str();
	ss.str("");
	return result;
}

/////////////// Draw ///////////////

void GameHelper::DrawWidget(Sexy::Graphics* g, Sexy::Rect i_rect, std::string i_text, Sexy::Color i_color)
{
	if (g == nullptr)
		return;
	g->SetColor(i_color);
	g->DrawRect(i_rect);
	std::stringstream ss;
	if (i_text == "" || i_text.empty())
	{
		ss << "(" << i_rect.mX << "," << i_rect.mY << "," << i_rect.mWidth << "," << i_rect.mHeight << ")";
		WriteWordInRect(g, Sexy::StringToSexyString(ss.str()), i_rect, DEBUG_TEXT_FONT_SMALL, Sexy::Color(Sexy::Color::Red), DS_ALIGN_LEFT, false);
	}
	else
	{
		ss << i_text << "\n";
		if (i_rect.mY + i_rect.mHeight < Sexy::gSexyApp->mHeight / 4)
			WriteWordInRect(g, Sexy::StringToSexyString(ss.str()), i_rect, DEBUG_TEXT_FONT_SMALL, Sexy::Color(Sexy::Color::Red), DS_ALIGN_LEFT_VERTICAL_MIDDLE, false);
		else
			WriteWordInRect(g, Sexy::StringToSexyString(ss.str()), i_rect, DEBUG_TEXT_FONT_SMALL, Sexy::Color(Sexy::Color::Red), DS_ALIGN_LEFT, false);
	}
	ss.str("");
}

void GameHelper::DoDrawAll(Sexy::Graphics* g)
{
	if (g == nullptr)
		return;
	for (std::vector<XYGameData*>::iterator it = mDatas.begin(); it != mDatas.end(); it++)
		DoDrawByXYGameData(g, *it);
}

void GameHelper::DoDrawByXYGameData(Sexy::Graphics* g, XYGameData* i_data)
{
	if (g == nullptr)
		return;
	Sexy::Color color(Sexy::Color::Red);
	if (i_data->mType == XYUI_CLOSE)
	{
		color = Sexy::Color(Sexy::Color::Blue);
	}
	else if (i_data->mType == XYUI_SCROLL)
	{
		color = Sexy::Color(Sexy::Color::Blue);
		for (std::vector<XYGameData*>::iterator it = i_data->mChildren->begin(); it != i_data->mChildren->end(); it++)
			DoDrawByXYGameData(g, *it);
	}
	Sexy::Rect rect(i_data->mHitRect.x, i_data->mHitRect.y, i_data->mHitRect.width, i_data->mHitRect.height);
	std::stringstream ss;
	ss << i_data->mID;
	std::string text = ss.str();
	ss.str("");
	DrawWidget(g, rect, text, color);
}

void GameHelper::DoDrawMouseTouchWidget(Sexy::Graphics* g)
{
	if (g == nullptr)
		return;
	Sexy::Widget* widget = Sexy::gSexyApp->mWidgetManager->GetWidgetAt(Sexy::gSexyApp->mWidgetManager->mLastMouseX, Sexy::gSexyApp->mWidgetManager->mLastMouseY, nullptr, nullptr);
	Sexy::Color color(Sexy::Color::Black);
	Sexy::Rect rect = GetHitRect(widget);
	std::string hashID = GetHashID(widget);
	DrawWidget(g, rect, hashID, color);
}

/////////////// Text ///////////////

std::string GameHelper::ToString()
{
	cJSON* json = ToJson();
	char* text = cJSON_Print(json);
	std::string result(text);
	delete text;
	cJSON_Delete(json);
	std::string tab("\t");
	std::string empty("");
	result = ReplaceAll(result, tab, empty);
	result = ReplaceAll(result, "\n", empty);
	return result;
}

cJSON* GameHelper::ToJson()
{
	cJSON* array = cJSON_CreateArray();
	for (std::vector<XYGameData*>::iterator it = mDatas.begin(); it != mDatas.end(); it++)
		cJSON_AddItemToArray(array, (*it)->ToJson());
	cJSON* json = cJSON_CreateObject();
	cJSON_AddStringToObject(json, "LayerName", mLayerName.c_str());
	cJSON_AddItemToObject(json, "Data", array);
	return json;
}

std::string& GameHelper::ReplaceAll(std::string& i_str, const std::string& i_old, const std::string& i_new)
{
	while (true)
	{
		std::string::size_type pos = i_str.find(i_old);
		if (pos != std::string::npos)
			i_str.replace(pos, i_old.length(), i_new);
		else
			break;
	}
	return i_str;
}

std::string& GameHelper::ReplaceAll2(std::string& i_str, const std::string& i_old, const std::string& i_new)
{
	for (std::string::size_type pos = 0; pos != std::string::npos; pos += i_new.length())
	{
		pos = i_str.find(i_old, pos);
		if (pos != std::string::npos)
			i_str.replace(pos, i_old.length(), i_new);
		else
			break;
	}
	return i_str;
}

/////////////// Log ///////////////

void GameHelper::PrintLog(const char* i_format, ...)
{
	if (!mShowLog)
		return;

	va_list args;
	va_start(args, i_format);
	PrintLog(ANDROID_LOG_DEBUG, "xyGameTvControl", i_format, args);
	va_end(args);
}

void GameHelper::PrintLog(int i_priority, const char* i_format, ...)
{
	if (!mShowLog)
		return;

	va_list args;
	va_start(args, i_format);
	PrintLog(i_priority, "xyGameTvControl", i_format, args);
	va_end(args);
}

void GameHelper::PrintLogForever(const char* i_format, ...)
{
	va_list args;
	va_start(args, i_format);
	PrintLog(ANDROID_LOG_DEBUG, "HHTest", i_format, args);
	va_end(args);
}

void GameHelper::PrintLogForever(int i_priority, const char* i_format, ...)
{
	va_list args;
	va_start(args, i_format);
	PrintLog(i_priority, "HHTest", i_format, args);
	va_end(args);
}

void GameHelper::PrintLog(int i_priority, const char* i_tag, const char* i_format, va_list i_args)
{
	char buffer[0x4000];
	memset(buffer, 0, sizeof(buffer));
	vsnprintf(buffer, sizeof(buffer), i_format, i_args);
	std::string text(buffer);
	if (text.size() - 1 >= 1024)
	{
		int start = 0;
		int end = 1024;
		do
		{
			size_t pos = text.rfind("]}, ", end);
			if (pos != std::string::npos && pos > start && end - start == 1024)
				end = pos + 1;
			std::string part = text.substr(start, end - start);
			__android_log_print(i_priority, i_tag, "%s", part.c_str());
			if (text.size() <= end)
				break;
			start = end;
			end = start + 1024;
			if (text.size() <= end)
				end = text.size();
		} while (end <= text.size());
	}
	else
	{
		__android_log_print(i_priority, i_tag, "%s", text.c_str());
	}
}

void GameHelper::PrintLog(Sexy::WidgetContainer* i_widget, int i_priority)
{
	if (!mShowLog || i_widget == nullptr)
		return;

	int depth = CalcDepth(i_widget);
	std::string prefix = "";
	while (depth-- > 0)
		prefix += ">>";
	if (i_widget == nullptr)
		return;
	std::string hashID = GetInstance()->GetHashID(i_widget);
	int flags = Sexy::WIDGETFLAGS_UPDATE | Sexy::WIDGETFLAGS_DRAW | Sexy::WIDGETFLAGS_CLIP | Sexy::WIDGETFLAGS_ALLOW_MOUSE | Sexy::WIDGETFLAGS_ALLOW_FOCUS;
	if (i_widget->mParent != nullptr)
	{
		if (i_widget->mParent == i_widget->mWidgetManager)
			flags = i_widget->mWidgetManager->GetWidgetFlags();
		Sexy::ModFlags(flags, i_widget->mParent->mWidgetFlagsMod);
		Sexy::ModFlags(flags, i_widget->mWidgetFlagsMod);
	}
	std::string className = i_widget->GetClass()->GetName();
	Sexy::Rect rect = i_widget->GetRect();
	Sexy::Rect clipRect = i_widget->GetClipRect();
	Sexy::Rect invRect = INV_S(rect);
	PrintLog(i_priority, "%sclsname:%s, addr:%p, hashID:%s mWidgets.size:%d mParent:%p mWidgetManager:%p, pos:(%d,%d), GetAbsPos(%d,%d) size:%d,%d, rect(%d,%d,%d,%d)=>(%d,%d,%d,%d) clipRect(%d,%d,%d,%d), WIDGETFLAGS_DRAW(mAddFlags:%d,mRemoveFlags:%d) mClip:%d WIDGETFLAGS_CLIP(mAddFlags:%d,mRemoveFlags:%d), ---WidgetFlags:%d, WIDGETFLAGS_ALLOW_MOUSE(mAddFlags:%d,mRemoveFlags:%d), mZOrder:%d mPriority:%d, WIDGETFLAGS_ALLOW_FOCUS(mAddFlags:%d,mRemoveFlags:%d)",
		prefix.c_str(), className.c_str(), i_widget, hashID.c_str(), i_widget->mWidgets.size(), i_widget->mParent, i_widget->mWidgetManager,
		i_widget->mX, i_widget->mY, i_widget->GetAbsPos().mX, i_widget->GetAbsPos().mY, i_widget->mWidth, i_widget->mHeight,
		rect.mX, rect.mY, rect.mWidth, rect.mHeight, invRect.mX, invRect.mY, invRect.mWidth, invRect.mHeight,
		clipRect.mX, clipRect.mY, clipRect.mWidth, clipRect.mHeight,
		i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_DRAW, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_DRAW, i_widget->mClip,
		i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_CLIP, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_CLIP, flags & Sexy::WIDGETFLAGS_ALLOW_MOUSE,
		i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_ALLOW_MOUSE, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_ALLOW_MOUSE, i_widget->mZOrder, i_widget->mPriority,
		i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_ALLOW_FOCUS, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_ALLOW_FOCUS);
}

void GameHelper::PrintLog(Sexy::Widget* i_widget, int i_priority)
{
	if (!mShowLog || i_widget == nullptr)
		return;
	int depth = CalcDepth(i_widget);
	std::string prefix = "";
	while (depth-- > 0)
		prefix += ">>";
	if (i_widget == nullptr)
		return;
	std::string hashID = GetInstance()->GetHashID(i_widget);
	int flags = Sexy::WIDGETFLAGS_UPDATE | Sexy::WIDGETFLAGS_DRAW | Sexy::WIDGETFLAGS_CLIP | Sexy::WIDGETFLAGS_ALLOW_MOUSE | Sexy::WIDGETFLAGS_ALLOW_FOCUS;
	if (i_widget->mParent != nullptr)
	{
		if (i_widget->mParent == i_widget->mWidgetManager)
			flags = i_widget->mWidgetManager->GetWidgetFlags();
		Sexy::ModFlags(flags, i_widget->mParent->mWidgetFlagsMod);
		Sexy::ModFlags(flags, i_widget->mWidgetFlagsMod);
	}
	std::string className = i_widget->GetClass()->GetName();
	Sexy::Rect rect = i_widget->GetRect();
	Sexy::Rect invRect = INV_S(rect);
	Sexy::Rect clipRect = i_widget->GetClipRect();
	Sexy::Rect insetRect = i_widget->GetInsetRect();
	bool allTouch = i_widget->ShouldReceiveAllOverTouchEvents();
	PrintLog(i_priority, "%sname:%s, type:%s, clsname:%s, addr:%p, hashID:%s mWidgets.size:%d mParent:%p mWidgetManager:%p, pos:(%d,%d), GetAbsPos(%d,%d) size:%d,%d, rect(%d,%d,%d,%d)=>(%d,%d,%d,%d) clipRect(%d,%d,%d,%d) insetRect(%d,%d,%d,%d), mVisible:%d, baseFlag:%X, WIDGETFLAGS_DRAW(mAddFlags:%d,mRemoveFlags:%d) mClip:%d WIDGETFLAGS_CLIP(mAddFlags:%d,mRemoveFlags:%d), mMouseVisiable:%d---WidgetFlags:%d, WIDGETFLAGS_ALLOW_MOUSE(mAddFlags:%d,mRemoveFlags:%d), mDisabled:%d mZOrder:%d mPriority:%d, mHasFocus:%d WIDGETFLAGS_ALLOW_FOCUS(mAddFlags:%d,mRemoveFlags:%d), allTouch:%d, mDoFinger:%d",
		prefix.c_str(), i_widget->mWidgetName.c_str(), i_widget->mWidgetType.c_str(), className.c_str(), i_widget, hashID.c_str(), i_widget->mWidgets.size(), i_widget->mParent, i_widget->mWidgetManager,
		i_widget->mX, i_widget->mY, i_widget->GetAbsPos().mX, i_widget->GetAbsPos().mY, i_widget->mWidth, i_widget->mHeight,
		rect.mX, rect.mY, rect.mWidth, rect.mHeight, invRect.mX, invRect.mY, invRect.mWidth, invRect.mHeight,
		clipRect.mX, clipRect.mY, clipRect.mWidth, clipRect.mHeight, insetRect.mX, insetRect.mY, insetRect.mWidth, insetRect.mHeight,
		i_widget->mVisible, flags, i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_DRAW, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_DRAW,
		i_widget->mClip, i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_CLIP, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_CLIP,
		i_widget->mMouseVisible, flags & Sexy::WIDGETFLAGS_ALLOW_MOUSE, i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_ALLOW_MOUSE, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_ALLOW_MOUSE,
		i_widget->mDisabled, i_widget->mZOrder, i_widget->mPriority, i_widget->mHasFocus,
		i_widget->mWidgetFlagsMod.mAddFlags & Sexy::WIDGETFLAGS_ALLOW_FOCUS, i_widget->mWidgetFlagsMod.mRemoveFlags & Sexy::WIDGETFLAGS_ALLOW_FOCUS, allTouch, i_widget->mDoFinger);
	if (className.compare("Board") == 0)
	{
		Board* board = i_widget->CastChecked<Board>();
		PrintLog(i_priority, "---Board---state:%d, levelName:%s, m_boardScale:%.2f, m_boardScaleOffsetX:%.2f, m_boardScaleOffsetY:%.2f---", board->GetState(), board->m_level.c_str(), board->m_boardScale, board->m_boardScaleOffsetX, board->m_boardScaleOffsetY);
		if (board->m_levelModuleManager != nullptr)
		{
			BoardArtifactManager* artifactManager = board->GetArtifactManager();
			SeedBankNew* seedBank = board->GetSeedBank();
			SeedChooser* seedChooser = board->GetSeedChooser();
			SeedBankModule* seedBankModule = board->GetSeedBankModule();
			StageModule* stage = board->GetStage();
			PrintLog(i_priority, "---Board---BoardArtifactManager:%p, SeedBankNew:%p, SeedChooser:%p, SeedBankModule:%p---", artifactManager, seedBank, seedChooser, seedBankModule);
		}
		const LevelDefinition* levelDefinition = board->GetLevelDefinition();
		if (levelDefinition != nullptr)
		{
			std::string name = levelDefinition->Name;
			std::string description = levelDefinition->Description;
			std::string mainObjective = levelDefinition->MainObjective;
			PrintLog(i_priority, "%s---Board---LevelDefinition---name:%s, desc:%s, main:%s, sun:%d, levelIndex:%d, levelNum:%d, offset:%d", prefix.c_str(), name.c_str(), description.c_str(), mainObjective.c_str(), levelDefinition->StartingSun, levelDefinition->LevelIndex, levelDefinition->LevelNumber, levelDefinition->FlickPowerupRightEdgeOffset);
			PrintLog(i_priority, "%s---Board---LevelDefinition---isMiniGameMode:%d, isVasebreaker:%d, isDangerRoom:%d, isBossFight:%d, isArenaBattle:%d, isArenaEdit:%d, isWorldCup:%d, isJoust:%d, isEpicTask:%d, isLevelOfTheDay:%d", prefix.c_str(), levelDefinition->IsMiniGameMode, levelDefinition->IsVasebreaker, levelDefinition->IsDangerRoom, levelDefinition->IsBossFight, levelDefinition->IsArenaBattle, levelDefinition->IsArenaEdit, levelDefinition->IsWorldCup, levelDefinition->IsJoust, levelDefinition->IsEpicTask, levelDefinition->IsLevelOfTheDay);
		}
	}
	else if (className.compare("UniverseMap") == 0)
	{
		UniverseMap* universeMap = i_widget->CastChecked<UniverseMap>();
		PrintLog(i_priority, "%s---m_baseOffset:%d,%d", prefix.c_str(), universeMap->GetBaseOffset().mX, universeMap->GetBaseOffset().mY);
	}
	else if (className.compare("WorldMap") == 0)
	{
		WorldMap* worldMap = i_widget->CastChecked<WorldMap>();
		Sexy::SexyVector2 cameraPos = worldMap->GetCameraPosition();
		PrintLog(i_priority, "%s---WorldMap---m_cameraPosition:%f,%f, m_cameraBounds:%d,%d,%d,%d, cameraPos:%f,%f", prefix.c_str(), worldMap->m_cameraPosition.x, worldMap->m_cameraPosition.y, worldMap->m_cameraBounds.mX, worldMap->m_cameraBounds.mY, worldMap->m_cameraBounds.mWidth, worldMap->m_cameraBounds.mHeight, cameraPos.x, cameraPos.y);
		PrintLog(i_priority, "%s---WorldMap---size:%d", prefix.c_str(), (int)sizeof(WorldMap));
	}
	else if (className.compare("ScrollWidget") == 0 || className.compare("PVZ2UIScrollingWidget") == 0)
	{
		Sexy::ScrollWidget* scrollWidget = i_widget->CastChecked<Sexy::ScrollWidget>();
		int scrollMode = scrollWidget->mScrollMode;
		int scrollPractical = scrollWidget->mScrollPractical;
		Sexy::FPoint scrollMin = scrollWidget->mScrollMin;
		Sexy::FPoint scrollMax = scrollWidget->mScrollMax;
		PrintLog(i_priority, "%s---mScrollMode:%d, mScrollPractical:%d, ScrollMin:%.2f,%.2f, mScrollMax:%.2f,%.2f, mCircleScroll:%d, mThresholdScale:%.2f", prefix.c_str(), scrollMode, scrollPractical, scrollMin.mX, scrollMin.mY, scrollMax.mX, scrollMax.mY, scrollWidget->mCircleScroll, scrollWidget->mThresholdScale);
		PrintLog(scrollWidget->GetClientWidget(), i_priority);
	}
	else if (className.compare("DNodeWidget") == 0)
	{
		DNodeWidget* nodeWidget = i_widget->CastChecked<DNodeWidget>();
		DTouchEventDispatcher* touchDispatcher = &nodeWidget->m_touchDispatcher;
		DVec2 winSize = nodeWidget->getWinSize();
		bool touchEnable = nodeWidget->isTouchEnable();
		PrintLog(i_priority, "%s---DNodeWidget---getWinSize:%f,%f, scale:%f,%f, isTouchEnable:%d", prefix.c_str(), winSize.x, winSize.y, i_widget->mWidth / winSize.x, i_widget->mHeight / winSize.y, touchEnable);
		DTouchEventDispatcher dispatcher = *touchDispatcher;
		std::vector<DTouchListener*> listeners = dispatcher.m_touchListeners;
		PrintLog(i_priority, "%s---DNodeWidget---dispatcher:%d, m_touchListeners:%d, m_addListeners:%d, m_removeListeners:%d", prefix.c_str(), touchDispatcher, listeners.size(), dispatcher.m_addListeners.size(), dispatcher.m_removeListeners.size());
	}
	else if (className.compare("Slider") == 0)
	{
		Sexy::Slider* slider = i_widget->CastChecked<Sexy::Slider>();
		PrintLog(i_priority, "%s---Slider---mId:%d, mStepMode:%d, mNumSteps:%d, mCurStep:%d, mHorizontal:%d, mVal:%f, mRelX:%d, mRelY:%d, img1:%d,%d, img2:%d,%d, img3:%d,%d", prefix.c_str(), slider->mId, slider->mStepMode, slider->mNumSteps, slider->mCurStep, slider->mHorizontal, (float)slider->mVal, slider->mRelX, slider->mRelY, slider->mTrackImage->mWidth, slider->mTrackImage->mHeight, slider->mThumbImage->mWidth, slider->mThumbImage->mHeight, slider->mUsedFillImage->mWidth, slider->mUsedFillImage->mHeight);
	}
	else if (className.compare("ButtonWidget") != 0)
	{
		if (i_widget == gLawnApp->GetGameMaskUI())
		{
			GameMaskUI* maskUI = i_widget->CastChecked<GameMaskUI>();
			PrintLog(i_priority, "%s---GameMaskUI---pos:%.2f,%.2f, posWorld:%.2f,%.2f, radius:%d", prefix.c_str(), maskUI->m_vMaskTargetPos.x, maskUI->m_vMaskTargetPos.y, maskUI->m_vMaskWorldPos.x, maskUI->m_vMaskWorldPos.y, maskUI->m_iTargetRadius);
		}
		else if (i_widget->mWidgetType.compare("UIText") == 0)
		{
			const SexyString& str = ((UIWidgetText*)i_widget)->GetString();
			const SexyString& label = str == L"" ? L"NULL" : str;
			std::string text = Sexy::SexyStringToUTF8String(label);
			PrintLog(i_priority, "%s---UIText---str:%s", prefix.c_str(), text.c_str());
		}
	}
	else
	{
		Sexy::ButtonWidget* button = i_widget->CastChecked<Sexy::ButtonWidget>();
		Sexy::Rect buttonRect = button->mNormalRect;
		Sexy::Image* buttonImage = button->mButtonImage;
		Sexy::Image* iconImage = button->mIconImage;
		Sexy::Image* overImage = button->mOverImage;
		Sexy::Image* downImage = button->mDownImage;
		Sexy::Image* disabledImage = button->mDisabledImage;
		bool btnNoDraw = button->mBtnNoDraw;
		bool frameNoDraw = button->mFrameNoDraw;
		int imageWidth = 0;
		int imageHeight = 0;
		std::string fileName = "";
		if (buttonImage != nullptr)
		{
			imageWidth = buttonImage->mWidth;
			imageHeight = buttonImage->mHeight;
			fileName = buttonImage->ToString();
			PrintLog(i_priority, "%s---ButtonWidget---mButtonImage:%d,%d, mFilePath:%s", prefix.c_str(), buttonImage->mWidth, buttonImage->mHeight, buttonImage->ToString().c_str());
		}
		if (iconImage != nullptr)
			PrintLog(i_priority, "%s---ButtonWidget---mIconImage:%d,%d, mFilePath:%s", prefix.c_str(), iconImage->mWidth, iconImage->mHeight, iconImage->ToString().c_str());
		if (overImage != nullptr)
			PrintLog(i_priority, "%s---ButtonWidget---mOverImage:%d,%d, mFilePath:%s", prefix.c_str(), overImage->mWidth, overImage->mHeight, overImage->ToString().c_str());
		if (downImage != nullptr)
			PrintLog(i_priority, "%s---ButtonWidget---mDownImage:%d,%d, mFilePath:%s", prefix.c_str(), downImage->mWidth, downImage->mHeight, downImage->ToString().c_str());
		if (disabledImage != nullptr)
			PrintLog(i_priority, "%s---ButtonWidget---mDisabledImage:%d,%d, mFilePath:%s", prefix.c_str(), disabledImage->mWidth, disabledImage->mHeight, disabledImage->ToString().c_str());
		Sexy::Rect normalRect = button->mNormalRect;
		Sexy::Rect overRect = button->mOverRect;
		Sexy::Rect downRect = button->mDownRect;
		Sexy::Rect disabledRect = button->mDisabledRect;
		PrintLog(i_priority, "%s---ButtonWidget---normalRect(%d,%d,%d,%d)", prefix.c_str(), normalRect.mX, normalRect.mY, normalRect.mWidth, normalRect.mHeight);
		PrintLog(i_priority, "%s---ButtonWidget---overRect(%d,%d,%d,%d)", prefix.c_str(), overRect.mX, overRect.mY, overRect.mWidth, overRect.mHeight);
		PrintLog(i_priority, "%s---ButtonWidget---downRect(%d,%d,%d,%d)", prefix.c_str(), downRect.mX, downRect.mY, downRect.mWidth, downRect.mHeight);
		PrintLog(i_priority, "%s---ButtonWidget---disabledRect(%d,%d,%d,%d)", prefix.c_str(), disabledRect.mX, disabledRect.mY, disabledRect.mWidth, disabledRect.mHeight);
		PrintLog(i_priority, "%s---ButtonWidget---rect(%d,%d,%d,%d), mButtonListener:0x%x, img:(%d, %d), fileName:%s, btnNoDraw:%d, frameNoDraw:%d", prefix.c_str(), buttonRect.mX, buttonRect.mY, buttonRect.mWidth, buttonRect.mHeight, button->mButtonListener, imageWidth, imageHeight, fileName.c_str(), btnNoDraw, frameNoDraw);
		const SexyString& label = button->mLabel == L"" ? L"NULL" : button->mLabel;
		std::string text = Sexy::SexyStringToUTF8String(label);
		PrintLog(i_priority, "%s---ButtonWidget---mLabel:%s", prefix.c_str(), text.c_str());
	}
}

void GameHelper::PrintLog(UIWidget* i_widget, int i_priority)
{
	if (!mShowLog || i_widget == nullptr)
		return;
	int depth = CalcDepth(i_widget);
	std::string prefix = "";
	while (depth-- > 0)
		prefix += ">>";
	std::string hashID = GetInstance()->GetHashID(i_widget);
	std::string className = "";
	const char* clsName = i_widget->GetClass()->GetName();
	if (clsName != nullptr)
		className = clsName;
	std::string sheetName = "";
	const wchar_t* sheet = i_widget->m_propertySheetName.GetString();
	if (sheet != nullptr)
		sheetName = Sexy::WStringToUTF8String(sheet);
	uint64 id = i_widget->GetPtr().GetId().GetValue();
	Sexy::Rect rect = i_widget->GetRect();
	Sexy::Rect invRect = INV_S(rect);
	Sexy::Rect drawRect = i_widget->GetDrawRect();
	Sexy::Rect hitRect = i_widget->GetHitRect();
	bool visible = i_widget->IsVisible();
	bool ignoreVisible = i_widget->GetIgnoreParentVisibility();
	bool clickable = i_widget->IsClickable();
	bool destroyed = i_widget->IsDestroyed();
	const Sexy::SexyVector2& offset = i_widget->GetPositionOffset();
	int anchor = i_widget->GetAnchorType();
	UIWidget* parent = i_widget->getParentPtr().Get();
	PrintLog(i_priority, "%s---UIWidget---clsname:%s, sheetName:%s, addr:%p, hashID:%s, ChildCount:%d, mParent:%p, ID:%llu, rect(%d,%d,%d,%d)=>(%d,%d,%d,%d), drawRt(%d,%d,%d,%d), hitRt(%d,%d,%d,%d), visible:%d, clickable:%d, ignoreVisible:%d, destroyed:%d, offset(%.2f, %.2f), anchor:%d, ParentAnchor:%d",
		prefix.c_str(), className.c_str(), sheetName.c_str(), i_widget, hashID.c_str(), i_widget->GetChildCount(), parent, id,
		rect.mX, rect.mY, rect.mWidth, rect.mHeight, invRect.mX, invRect.mY, invRect.mWidth, invRect.mHeight,
		drawRect.mX, drawRect.mY, drawRect.mWidth, drawRect.mHeight, hitRect.mX, hitRect.mY, hitRect.mWidth, hitRect.mHeight,
		visible, clickable, ignoreVisible, destroyed, offset.x, offset.y, anchor, i_widget->GetParentAnchorType());
	if (className.compare("PlantfoodUI") == 0)
	{
		PlantfoodUI* plantfoodUI = i_widget->CastChecked<PlantfoodUI>();
		Effect_BouncingArrow* arrow = plantfoodUI->m_tutorialArrow;
		Sexy::SexyVector2 base = plantfoodUI->m_tutorialArrowBase;
		if (arrow != nullptr)
		{
			Sexy::SexyVector2 origin = arrow->GetBoardSpaceOrigin();
			PrintLog(i_priority, "%s---PlantfoodUI---origin:%.2f, %.2f", prefix.c_str(), origin.x, origin.y);
		}
		PrintLog(i_priority, "%s---PlantfoodUI---m_tutorialArrowBase:%.2f, %.2f", prefix.c_str(), base.x, base.y);
	}
}

void GameHelper::PrintLog(DTransformNode* i_node, int i_priority)
{
	if (!mShowLog || i_node == nullptr)
		return;
	int depth = CalcDepth(i_node);
	std::string prefix = "";
	while (depth-- > 0)
		prefix += ">>";
	std::string hashID = GetInstance()->GetHashID(i_node);
	int tag = i_node->getTag();
	int zOrder = i_node->getZOrder();
	bool visible = i_node->isVisible();
	Sexy::FRect rect = i_node->getContextRect();
	DVec2 pos = i_node->getPosition();
	DVec2 worldPos = i_node->convertToWorldSpace(pos);
	DVec2 scale = i_node->getScaleXY();
	DVec2 size = i_node->getContentSize();
	float rotation = i_node->getRotation();
	DVec2 anchor = i_node->getAnchorPoint();
	const DVec2& anchorSize = i_node->getAnchorPointSize();
	DTransformNode* parent = i_node->getParent();
	const std::string& name = i_node->getName();
	bool ignore = i_node->isIgnoreAnchorPointForPosition();
	int childrenCount = i_node->getChildrenCount();
	DMatrix nodeTransform = i_node->getNodeTransform();
	DMatrix worldTransform = i_node->getNodeToWorldTransform();
	bool noCast = i_node->isNoCast();
	const Sexy::Color& color = i_node->getColor();
	Sexy::Rect hitRect = GetHitRect(i_node);
	DTouchEventDispatcher* dispatcher = i_node->getTouchDispatcher();
	PrintLog(i_priority, "%s---DTransformNode---name:%s, hashid:%s, tag:%d, isNoCast:%d, visible:%d, zOrder:%d, pos:%.2f,%.2f=>%.2f,%.2f, ignore:%d, rect:(%.2f,%.2f,%.2f,%.2f), hitRect:(%d,%d,%d,%d), size:%.2f,%.2f, scale:%.2f,%.2f, anchor:%.2f,%.2f, anchorSize:%.2f,%.2f, rotate:%.2f, childrenCount:%d, addr:%p, parent:%p, color(RGBA):%d,%d,%d,%d, sizeof:%d, DTouchEventDispatcher:%p",
		prefix.c_str(), name.c_str(), hashID.c_str(), tag, noCast, visible, zOrder, pos.x, pos.y, worldPos.x, worldPos.y, ignore,
		rect.mX, rect.mY, rect.mWidth, rect.mHeight, hitRect.mX, hitRect.mY, hitRect.mWidth, hitRect.mHeight, size.x, size.y, scale.x, scale.y,
		anchor.x, anchor.y, anchorSize.x, anchorSize.y, rotation, childrenCount, i_node, parent, color.mRed, color.mGreen, color.mBlue, color.mAlpha,
		(int)sizeof(i_node), dispatcher);
	if (name.compare("scrollView") == 0)
	{
		DScrollView* scrollView = (DScrollView*)i_node;
		DTransformNode* container = scrollView->getContainer();
		if (container != nullptr)
			PrintLog(container, i_priority);
		PrintLog("---scroll->m_pNode---start");
		PrintLog(i_priority, "%s---Node---addr:%p, m_bTouchEnable:%d, m_touchPriority:%d, m_pTouchListener:%p", prefix.c_str(), scrollView->m_pNode, scrollView->m_bTouchEnable, scrollView->m_touchPriority, scrollView->m_pTouchListener);
		PrintLog("---scroll->m_pNode---end");
	}
}

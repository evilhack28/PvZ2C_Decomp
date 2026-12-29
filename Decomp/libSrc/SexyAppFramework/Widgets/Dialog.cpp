//
//  Dialog.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-09.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Dialog.h"
#include "SexyAppFramework/DialogButton.h"
#include "SexyAppFramework/Font.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/WidgetManager.h"

#include "UIEditor/UIDialog.h"
#include "LawnApp.h"
#include "ScaledApp.h"
#include "PVZ2UIButton.h"
#include "AudioMgr.h"
#include "UIEditor/UIWidgetType.h"
#include "UIEditor/UILayoutDefinition.h"
#include "Precompile.h"

extern bool gUIDebug;

/////////////// UI::Dialog ///////////////

UI::Dialog::Dialog() :
	m_bDeleted(false),
	m_bNeedDarkenBG(false),
	m_bNeedAttachLawnApp(true)
{
}

UI::Dialog::~Dialog()
{
	std::vector<Sexy::Widget*>::iterator it = m_CustomWidgets.begin();
	std::vector<Sexy::Widget*>::iterator end = m_CustomWidgets.end();
	for (; it != end; ++it)
	{
		Sexy::Widget*& widget = *it;
		RemoveWidget(widget);
		delete widget;
	}
	m_CustomWidgets.clear();
	RemoveAllWidgets(true, true);
	gMessageRouter->Unsubscribe(this);
	UnloadGroups();
}

void UI::Dialog::SetDarkBgAlpha(float alpha)
{
	m_darkenBgAlpha = alpha;
}

bool UI::Dialog::OnCreate()
{
	bool result = CreateFromLayout();
	if (result)
	{
		bool needAttach = m_bNeedAttachLawnApp;
		if (needAttach)
		{
			AttachLawnApp();
			result = needAttach;
		}
	}
	return result;
}

void UI::Dialog::OnClose()
{
	DetachLawnApp();
	m_bDeleted = true;
}

void UI::Dialog::Draw(Sexy::Graphics* i_g)
{
	if (m_bNeedDarkenBG)
		gLawnApp->DrawDarkeningLayer(i_g, m_darkenBgAlpha);
	Sexy::Widget::Draw(i_g);
}

void UI::Dialog::AttachLawnApp()
{
	gAudioMgr->SendEvent("Play_UI_Dialog_Open", NULL);
	gLawnApp->mWidgetManager->AddWidget(this);
	gLawnApp->mWidgetManager->SetFocus(this);
	gLawnApp->mWidgetManager->BringToFront(this);
	gLawnApp->PushOverlaysToTop();
}

void UI::Dialog::DetachLawnApp()
{
	if (gLawnApp->mWidgetManager->HasWidget(this))
	{
		gAudioMgr->SendEvent("Play_UI_Dialog_Close", NULL);
		gLawnApp->mWidgetManager->RemoveWidget(this);
		gLawnApp->SafeDeleteWidget(this);
	}
}

/////////////// Resource groups ///////////////

void UI::Dialog::UnloadGroups()
{
	for (std::set<std::string>::const_iterator it = m_resGroups.begin(); it != m_resGroups.end(); ++it)
		gLawnApp->DeleteGroup(*it);
	m_resGroups.clear();
}

void UI::Dialog::AddResGroup(const std::string& group_name)
{
	std::set<std::string>::iterator it = m_resGroups.find(group_name);
	if (it != m_resGroups.end())
		return;
	m_resGroups.insert(group_name);
	gLawnApp->LoadGroup(group_name);
}

/////////////// Widget helpers ///////////////

void UI::Dialog::SetWidgetVisible(const std::string& name, bool bVisible)
{
	Sexy::Widget* widget = GetWidget(name);
	if (widget)
		widget->SetVisible(bVisible);
}

void UI::Dialog::SetCenter(Sexy::Widget* pWidget, bool ignoreY)
{
	if (pWidget)
	{
		int width = pWidget->mWidth;
		int height = pWidget->mHeight;
		LawnApp* app = gLawnApp;
		int screenWidth = app->mWidth;
		int screenHeight = app->mHeight;
		int x = (screenWidth - width) / 2;
		int y = UI_S(50) + (screenHeight - height) / 2;
		if (ignoreY)
			y = pWidget->mY;
		pWidget->Move(x, y);
	}
}

void UI::Dialog::setWindowCenter(Sexy::Widget* pWidget)
{
	if (pWidget)
		pWidget->Move((gLawnApp->mWidth - pWidget->mWidth) / 2, (gLawnApp->mHeight - pWidget->mHeight) / 2);
}

void UI::Dialog::SetButtonListener(PVZ2UIButton* pButton, int buttonID, Sexy::ButtonListener* pListener)
{
	if (pButton)
	{
		pButton->mId = buttonID;
		pButton->mButtonListener = pListener;
	}
}

Sexy::Widget* UI::Dialog::GetWidget(const std::string& name)
{
	return GetChildWidget(this, name);
}

Sexy::Widget* UI::Dialog::GetChildWidget(Sexy::Widget* pWidget, const std::string& name)
{
	if (pWidget && !name.empty() && !pWidget->mWidgets.empty())
	{
		Sexy::WidgetList::iterator it = pWidget->mWidgets.begin();
		Sexy::WidgetList::iterator end = pWidget->mWidgets.end();
		for (; it != end; ++it)
		{
			Sexy::Widget* child = *it;
			if (child->mWidgetName == name)
				return child;
			Sexy::Widget* found = GetChildWidget(child, name);
			if (found)
				return found;
		}
	}
	return NULL;
}

Sexy::Widget* UI::Dialog::CloneWidget(Sexy::Widget* pSrcWidget, bool bRecursive)
{
	if (!pSrcWidget)
		return NULL;

	UIWidgetType widgetType;
	widgetType.FromWidget(pSrcWidget, bRecursive);
	Sexy::Widget* clone = widgetType.ToWidget(NULL);
	if (clone && bRecursive && !widgetType.m_Childs.empty())
		InstantiateWidget_Recursively(clone, widgetType.m_Childs);
	return clone;
}

/////////////// Layout ///////////////

bool UI::Dialog::CreateFromLayout()
{
	UILayoutDefinition* layout;
	if (gUIDebug)
	{
		std::string path = GetFolder(Sexy::IFileDriver::PathType_NoBackup) + "layout/" + GetLayoutName() + ".json";
		layout = UILayoutDefinition::GetLayoutByPath(path);
		if (layout == NULL)
			layout = UILayoutDefinition::GetLayout(GetLayoutName());
	}
	else
	{
		layout = UILayoutDefinition::GetLayout(GetLayoutName());
	}

	if (layout == NULL)
		return false;

	UnloadGroups();
	std::vector<std::string>& resGroups = layout->GetResGroups();
	for (size_t i = 0; i < resGroups.size(); i++)
		AddResGroup(resGroups[i]);
	InstantiateWidget_Recursively(this, layout->GetWidgets());
	Sexy::Widget::Resize(0, 0, gLawnApp->mWidth, gLawnApp->mHeight);
	m_bNeedDarkenBG = layout->IsNeedDarkenBG();
	m_bNeedAttachLawnApp = layout->NeedAttachLawnApp();
	return true;
}

void UI::Dialog::InstantiateWidget_Recursively(Sexy::Widget* pRoot, VecUIWidgetType& vecWidgetType)
{
	if (pRoot && !vecWidgetType.empty())
	{
		VecUIWidgetType::iterator it = vecWidgetType.begin();
		for (; it != vecWidgetType.end(); ++it)
		{
			Sexy::Widget* widget = it->ToWidget(NULL);
			if (widget)
			{
				pRoot->AddWidget(widget);
				if (WidgetFactory<PVZ2UIButton*>::GetWidget(widget))
					SetButtonListener((PVZ2UIButton*)widget, it->m_ID, this);
			}
			InstantiateWidget_Recursively(widget, it->m_Childs);
		}
	}
}

/////////////// Empty overrides ///////////////

void UI::Dialog::DrawAll(Sexy::ModalFlags* i_flags, Sexy::Graphics* i_g)
{
	Sexy::Widget::DrawAll(i_flags, i_g);
}

void UI::Dialog::ButtonPress(int i_id)
{
}

void UI::Dialog::ButtonDepress(int i_id)
{
}

/////////////// Sexy::Dialog ///////////////

SexyString Sexy::DIALOG_YES_STRING = _S("YES");
SexyString Sexy::DIALOG_NO_STRING = _S("NO");
SexyString Sexy::DIALOG_OK_STRING = _S("OK");
SexyString Sexy::DIALOG_CANCEL_STRING = _S("CANCEL");

static int gDialogColors[][3] =
{
	{255, 255, 255},
	{255, 255, 0},
	{255, 255, 255},
	{255, 255, 255},
	{255, 255, 255},
	{80, 80, 80},
	{255, 255, 255}
};

Sexy::Dialog::Dialog(int theId, bool isModal, const SexyString& theDialogHeader, const SexyString& theDialogLines, const SexyString& theDialogFooter, int theButtonMode)
{
	mId = theId;
	mResult = 0x7FFFFFFF;
	mComponentImage = NULL;
	mYesButton = NULL;
	mNoButton = NULL;
	mStretchBG = false;
	mIsModal = isModal;
	mContentInsets = Insets(24, 24, 24, 24);
	mTextAlign = 0;
	mLineSpacingOffset = 0;
	mSpaceAfterHeader = 10;
	mButtonSidePadding = 0;
	mButtonHorzSpacing = 8;
	mDialogListener = gSexyAppBase;

	mDialogHeader = theDialogHeader;
	mDialogFooter = theDialogFooter;
	mButtonMode = theButtonMode;
	mDialogLines = theDialogLines;

	mHasTransparencies = true;
	mHasAlpha = true;

	mHeaderFont = NULL;
	mLinesFont = NULL;
	mHeaderPrimeFont = NULL;
	mLinesPrimeFont = NULL;

	mDragging = false;
	mPriority = 1;

	mNumButtons = 0;
	mButtonHeight = 24;
	mDragMouseX = 0;
	mDragMouseY = 0;
}

Sexy::Dialog::~Dialog()
{
	RemoveAllWidgets(true);
}

void Sexy::Dialog::SetButtonComponentImage(ImagePtr i_image)
{
	if (mYesButton != NULL)
	{
		RemoveWidget(mYesButton);
		delete mYesButton;
		mYesButton = NULL;
	}

	if (mNoButton != NULL)
	{
		RemoveWidget(mNoButton);
		delete mNoButton;
		mNoButton = NULL;
	}

	if ((mButtonMode == BUTTONS_YES_NO) || (mButtonMode == BUTTONS_OK_CANCEL))
	{
		mYesButton = new DialogButton(i_image, ID_YES, this);
		AddWidget(mYesButton);
		mNoButton = new DialogButton(i_image, ID_NO, this);
		AddWidget(mNoButton);

		if (mButtonMode == BUTTONS_YES_NO)
		{
			mYesButton->mLabel = gSexyAppBase->GetString("DIALOG_BUTTON_YES", DIALOG_YES_STRING);
			mNoButton->mLabel = gSexyAppBase->GetString("DIALOG_BUTTON_NO", DIALOG_NO_STRING);
		}
		else
		{
			mYesButton->mLabel = gSexyAppBase->GetString("DIALOG_BUTTON_OK", DIALOG_OK_STRING);
			mNoButton->mLabel = gSexyAppBase->GetString("DIALOG_BUTTON_CANCEL", DIALOG_CANCEL_STRING);
		}
	}
	else if (mButtonMode == BUTTONS_FOOTER)
	{
		mYesButton = new DialogButton(i_image, ID_FOOTER, this);
		mYesButton->mLabel = mDialogFooter;
		AddWidget(mYesButton);
		mNoButton = NULL;
	}
	else
	{
		mYesButton = NULL;
		mNoButton = NULL;
		mNumButtons = 0;
	}

	mButtonHeight = !i_image.IsValid() ? 24 : i_image->GetCelHeight();

	if (!i_image.IsValid())
	{
		gDialogColors[COLOR_BUTTON_TEXT][0] = 0;
		gDialogColors[COLOR_BUTTON_TEXT][1] = 0;
		gDialogColors[COLOR_BUTTON_TEXT][2] = 0;
		gDialogColors[COLOR_BUTTON_TEXT_HILITE][0] = 0;
		gDialogColors[COLOR_BUTTON_TEXT_HILITE][1] = 0;
		gDialogColors[COLOR_BUTTON_TEXT_HILITE][2] = 0;
	}
	else
	{
		gDialogColors[COLOR_BUTTON_TEXT][0] = 255;
		gDialogColors[COLOR_BUTTON_TEXT][1] = 255;
		gDialogColors[COLOR_BUTTON_TEXT][2] = 255;
		gDialogColors[COLOR_BUTTON_TEXT_HILITE][0] = 255;
		gDialogColors[COLOR_BUTTON_TEXT_HILITE][1] = 255;
		gDialogColors[COLOR_BUTTON_TEXT_HILITE][2] = 255;
	}

	SetColors(gDialogColors, NUM_COLORS);
}

/////////////// Sexy::Dialog fonts ///////////////

void Sexy::Dialog::SetButtonFont(Font* theFont)
{
	if (mYesButton != NULL)
		mYesButton->SetFont(theFont);

	if (mNoButton != NULL)
		mNoButton->SetFont(theFont);
}

void Sexy::Dialog::SetHeaderFont(Font* theFont)
{
	delete mHeaderFont;
	mHeaderFont = theFont->Duplicate();
}

void Sexy::Dialog::SetLinesFont(Font* theFont)
{
	delete mLinesFont;
	mLinesFont = theFont->Duplicate();
}

void Sexy::Dialog::SetButtonFont(PrimeTypeface* theFont)
{
	if (mYesButton != NULL)
		mYesButton->SetFont(theFont);

	if (mNoButton != NULL)
		mNoButton->SetFont(theFont);
}

void Sexy::Dialog::SetHeaderFont(PrimeTypeface* theFont)
{
	mHeaderPrimeFont = theFont;
}

void Sexy::Dialog::SetLinesFont(PrimeTypeface* theFont)
{
	mLinesPrimeFont = theFont;
}

void Sexy::Dialog::EnsureFonts()
{
	if (mHeaderPrimeFont == NULL)
		mHeaderPrimeFont = PrimeText::Instance()->TypefaceDefault();
	if (mLinesPrimeFont == NULL)
		mLinesPrimeFont = PrimeText::Instance()->TypefaceDefault();
}

/////////////// Sexy::Dialog layout ///////////////

void Sexy::Dialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
	Widget::Resize(theX, theY, theWidth, theHeight);

	if ((mYesButton != NULL) && (mNoButton != NULL))
	{
		int aBtnWidth = (mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft - mBackgroundInsets.mRight - mButtonSidePadding*2 - mButtonHorzSpacing) / 2;
		int aBtnHeight = mButtonHeight;

		mYesButton->Resize(mBackgroundInsets.mLeft + mContentInsets.mLeft + mButtonSidePadding, mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - aBtnHeight, aBtnWidth, aBtnHeight);
		mNoButton->Resize(mYesButton->mX + aBtnWidth + mButtonHorzSpacing, mYesButton->mY, aBtnWidth, aBtnHeight);
	}
	else if (mYesButton != NULL)
	{
		int aBtnHeight = mButtonHeight;

		mYesButton->Resize(mContentInsets.mLeft + mBackgroundInsets.mLeft, mHeight - mContentInsets.mBottom - mBackgroundInsets.mBottom - aBtnHeight,
			mWidth - mContentInsets.mLeft - mContentInsets.mRight - mBackgroundInsets.mLeft - mBackgroundInsets.mRight, aBtnHeight);
	}
}

/////////////// Sexy::Dialog drawing ///////////////

void Sexy::Dialog::SetColor(int theIdx, const Color& theColor)
{
	Widget::SetColor(theIdx, theColor);

	if (theIdx == COLOR_BUTTON_TEXT)
	{
		if (mYesButton != NULL)
			mYesButton->SetColor(DialogButton::COLOR_LABEL, theColor);
		if (mNoButton != NULL)
			mNoButton->SetColor(DialogButton::COLOR_LABEL, theColor);
	}
	else if (theIdx == COLOR_BUTTON_TEXT_HILITE)
	{
		if (mYesButton != NULL)
			mYesButton->SetColor(DialogButton::COLOR_LABEL_HILITE, theColor);
		if (mNoButton != NULL)
			mNoButton->SetColor(DialogButton::COLOR_LABEL_HILITE, theColor);
	}
}

void Sexy::Dialog::Draw(Graphics* g)
{
	EnsureFonts();

	Rect aBoxRect(mBackgroundInsets.mLeft,mBackgroundInsets.mTop,mWidth-mBackgroundInsets.mLeft-mBackgroundInsets.mRight,mHeight-mBackgroundInsets.mTop-mBackgroundInsets.mBottom);
	if (mComponentImage != NULL)
	{
		if (!mStretchBG)
			g->DrawImageBox(aBoxRect, mComponentImage);
		else
			g->DrawImage(mComponentImage, aBoxRect, Rect(0, 0, mComponentImage->mWidth, mComponentImage->mHeight));
	}
	else
	{
		g->SetColor(GetColor(COLOR_OUTLINE, Color(gDialogColors[COLOR_OUTLINE])));
		g->DrawRect(12, 12, mWidth - 12*2 - 1, mHeight - 12*2 - 1);
		g->SetColor(GetColor(COLOR_BKG, Color(gDialogColors[COLOR_BKG])));
		g->FillRect(12+1, 12+1, mWidth - 12*2 - 2, mHeight - 12*2 - 2);

		g->SetColor(Color(0, 0, 0, 128));
		g->FillRect(mWidth - 12, 12*2, 12, mHeight - 12*3);
		g->FillRect(12*2, mHeight-12, mWidth - 12*2, 12);
	}

	int aCurY = mContentInsets.mTop + mBackgroundInsets.mTop;

	if (mDialogHeader.length() > 0)
	{
		aCurY += mHeaderFont->GetAscent() - mHeaderFont->GetAscentPadding();

		if (mHeaderFont != NULL)
		{
			g->SetFont(mHeaderFont);
			g->SetColor(mColors[COLOR_HEADER]);
			WriteCenteredLine(g, aCurY, mDialogHeader);
		}
		else if (mHeaderPrimeFont != NULL)
			WriteCenteredLine(g, mHeaderPrimeFont, mColors[COLOR_HEADER], aCurY, mDialogHeader);

		aCurY += mHeaderFont->GetHeight() - mHeaderFont->GetAscent();

		aCurY += mSpaceAfterHeader;
	}

	Rect aRect(mBackgroundInsets.mLeft+mContentInsets.mLeft+2, aCurY, mWidth-mContentInsets.mLeft-mContentInsets.mRight-mBackgroundInsets.mLeft-mBackgroundInsets.mRight-4, 0);
	if (mLinesFont != NULL)
	{
		g->SetFont(mLinesFont);
		g->SetColor(mColors[COLOR_LINES]);
		aCurY += WriteWordWrapped(g, aRect, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset, mTextAlign);
	}
	else if (mLinesPrimeFont != NULL)
		aCurY += WriteWordWrapped(g, mLinesPrimeFont, mColors[COLOR_HEADER], aRect, mDialogLines, mLinesFont->GetLineSpacing() + mLineSpacingOffset, mTextAlign);

	if ((mDialogFooter.length() != 0) && (mButtonMode != BUTTONS_FOOTER))
	{
		aCurY += 8;
		aCurY += mHeaderFont->GetLineSpacing();

		if (mHeaderFont != NULL)
		{
			g->SetFont(mHeaderFont);
			g->SetColor(mColors[COLOR_FOOTER]);
			WriteCenteredLine(g, aCurY, mDialogFooter);
		}
		else if (mHeaderPrimeFont != NULL)
			WriteCenteredLine(g, mHeaderPrimeFont, mColors[COLOR_FOOTER], aCurY, mDialogFooter);
	}
}

/////////////// Sexy::Dialog input ///////////////

void Sexy::Dialog::MouseDown(int x, int y, int theBtnNum, int theClickCount)
{
	if (theClickCount == 1)
	{
		mWidgetManager->mApp->SetCursor(CURSOR_DRAGGING);
		mDragging = true;
		mDragMouseX = x;
		mDragMouseY = y;
	}
	Widget::MouseDown(x,y,theBtnNum, theClickCount);
}

void Sexy::Dialog::MouseDrag(int x, int y)
{
	if (mDragging)
	{
		int aNewX = mX + x - mDragMouseX;
		int aNewY = mY + y - mDragMouseY;

		if (aNewX < -8)
			aNewX = -8;
		else if (aNewX + mWidth > mWidgetManager->mWidth + 8)
			aNewX = mWidgetManager->mWidth - mWidth + 8;

		if (aNewY < -8)
			aNewY = -8;
		else if (aNewY + mHeight > mWidgetManager->mHeight + 8)
			aNewY = mWidgetManager->mHeight- mHeight + 8;

		mDragMouseX = mX + x - aNewX;
		mDragMouseY = mY + y - aNewY;

		if (mDragMouseX < 8)
			mDragMouseX = 8;
		else if (mDragMouseX > mWidth-9)
			mDragMouseX = mWidth-9;

		if (mDragMouseY < 8)
			mDragMouseY = 8;
		else if (mDragMouseY > mHeight-9)
			mDragMouseY = mHeight-9;

		Move(aNewX, aNewY);
	}
}

void Sexy::Dialog::MouseUp(int x, int y, int theBtnNum, int theClickCount)
{
	if (mDragging)
	{
		mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
		mDragging = false;
	}
	Widget::MouseUp(x,y, theBtnNum, theClickCount);
}

void Sexy::Dialog::ButtonPress(int theId)
{
	if ((theId == ID_YES) || (theId == ID_NO))
		mDialogListener->DialogButtonPress(mId, theId);
}

void Sexy::Dialog::ButtonDepress(int theId)
{
	if ((theId == ID_YES) || (theId == ID_NO))
	{
		mResult = theId;
		mDialogListener->DialogButtonDepress(mId, theId);
	}
}

void Sexy::Dialog::ButtonDownTick(int theId)
{
}

void Sexy::Dialog::GotFocus()
{
	Widget::GotFocus();
}

/////////////// Sexy::Dialog logic ///////////////

void Sexy::Dialog::Update()
{
	Widget::Update();
}

bool Sexy::Dialog::IsModal()
{
	return mIsModal;
}

int Sexy::Dialog::WaitForResult(bool autoKill)
{
	while ((gSexyAppBase->UpdateAppStep(NULL)) && (mWidgetManager != NULL) && (mResult == 0x7FFFFFFF));

	if (autoKill)
		gSexyAppBase->KillDialog(mId);

	return mResult;
}

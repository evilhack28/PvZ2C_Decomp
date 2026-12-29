//
//  EditWidget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-17.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/EditWidget.h"
#include "SexyAppFramework/EditListener.h"
#include "SexyAppFramework/WidgetManager.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/Font.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

static int gEditWidgetColors[][3] =
{{255, 255, 255},
{0, 0, 0},
{0, 0, 0},
{0, 0, 0},
{255, 255, 255}};

EditWidget::EditWidget(int theId, EditListener* theEditListener)
{
    mId = theId;
    mEditListener = theEditListener;
    mFont = NULL;
    mPrimeFont = NULL;

    mClearStringOnFocus = false;
    mIsEditWidgetActive = false;
    mHadDoubleClick = false;
    mHilitePos = -1;
    mLastModifyIdx = -1;
    mLeftPos = 0;
    mUndoCursor = 0;
    mUndoHilitePos = 0;
    mLastModifyIdx = 0;
    mBlinkAcc = 0;
    mCursorPos = 0;
    mShowingCursor = false;
    mDrawSelOverride = false;
    mMaxChars = -1;
    mMaxPixels = -1;
    mPasswordChar = 0;
    mBlinkDelay = 40;
    mClipInset = 4;
    mTextInset = 4;
    mCursorOffset = 0;
    mHiliteWidthAdd = 0;

    SetColors(gEditWidgetColors, NUM_COLORS);
}

EditWidget::~EditWidget()
{
    delete mFont;
    ClearWidthCheckFonts();
}

/////////////// Accessors ///////////////

bool EditWidget::WantsFocus()
{
    return true;
}

bool EditWidget::IsPartOfWord(SexyChar theChar)
{
    return (((theChar >= _S('A')) && (theChar <= _S('Z'))) ||
            ((theChar >= _S('a')) && (theChar <= _S('z'))) ||
            ((theChar >= _S('0')) && (theChar <= _S('9'))) ||
            (((unsigned int)theChar >= 0xbf) && ((unsigned int)theChar <= 0x2c7)) ||
            (theChar == _S('_')));
}

void EditWidget::UpdateCaretPos()
{
}

/////////////// Layout ///////////////

void EditWidget::Resize(int theX, int theY, int theWidth, int theHeight)
{
    Widget::Resize(theX, theY, theWidth, theHeight);

    FocusCursor(false);
}

/////////////// Input ///////////////

void EditWidget::GotFocus()
{
    Widget::GotFocus();
    AttachIME();

    mShowingCursor = false;
    mBlinkAcc = 0;
    MarkDirty();
}

void EditWidget::LostFocus()
{
    Widget::LostFocus();
    DetachIME();

    mIsEditWidgetActive = false;
    mShowingCursor = false;
    MarkDirty();
}

void EditWidget::TouchBegan(const Touch& i_touch)
{
    GotFocus();
}

void EditWidget::KeyChar(SexyChar theChar)
{
    ProcessKey(KEYCODE_UNKNOWN, theChar);

    Widget::KeyChar(theChar);
}

void EditWidget::MouseEnter()
{
    Widget::MouseEnter();

    mWidgetManager->mApp->SetCursor(CURSOR_TEXT);
}

void EditWidget::MouseLeave()
{
    Widget::MouseLeave();

    mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
}

/////////////// Fonts ///////////////

void EditWidget::SetFont(Font* theFont, Font* theWidthCheckFont)
{
    delete mFont;
    mFont = theFont->Duplicate();

    ClearWidthCheckFonts();
    if (theWidthCheckFont != NULL)
        AddWidthCheckFont(theWidthCheckFont);
}

void EditWidget::SetFont(PrimeTypeface* theFont, PrimeTypeface* theWidthCheckFont)
{
	mPrimeFont = theFont;
	ClearWidthCheckFonts();
	if (theWidthCheckFont)
		AddWidthCheckFont(theWidthCheckFont);
}

void EditWidget::ClearWidthCheckFonts()
{
	for (WidthCheckList::iterator anItr = mWidthCheckList.begin(); anItr != mWidthCheckList.end(); ++anItr)
		delete anItr->mFont;

	mWidthCheckList.clear();
}

/////////////// Keyboard ///////////////

void EditWidget::ShowKeyboard()
{
    if (mWidgetManager != NULL && mWidgetManager->mApp != NULL)
    {
        switch (m_editType)
        {
        case EWT_Email:
            mWidgetManager->mApp->ShowEmailKeyboard();
            break;
        case EWT_PhoneNum:
            mWidgetManager->mApp->ShowPhoneNumKeyboard();
            break;
        default:
            mWidgetManager->mApp->ShowKeyboard();
            break;
        }
    }
}

void EditWidget::HideKeyboard()
{
    if (mWidgetManager != NULL && mWidgetManager->mApp != NULL)
        mWidgetManager->mApp->HideKeyboard();
}

void EditWidget::DetachIME()
{
    IMEDispatcher::GetInstancePtr()->DetachIME(this);
    HideKeyboard();
}

void EditWidget::SetEditWidgetActive()
{
    mCursorPos = mString.length();
    mWidgetManager->SetFocus(this);
}

void EditWidget::AttachIME()
{
    mIsEditWidgetActive = true;
    mClearStringUndo = mString;
    if (mClearStringOnFocus)
        SetText(_S(""));

    mCursorPos = mString.length();
    mHilitePos = mCursorPos;
    IMEDispatcher::GetInstancePtr()->AttachIME(this);
    ShowKeyboard();
}

SexyString& EditWidget::GetDisplayString()
{
    if (mPasswordChar == 0)
        return mString;

    if (mPasswordDisplayString.size() != mString.size())
        mPasswordDisplayString = SexyString(mString.size(), mPasswordChar);

    return mPasswordDisplayString;
}

void EditWidget::AddWidthCheckFont(PrimeTypeface* theFont, int theMaxPixels)
{
    mWidthCheckList.push_back(WidthCheck());
    WidthCheck& aCheck = mWidthCheckList.back();
    aCheck.mWidth = theMaxPixels;
    aCheck.mPrimeFont = theFont;
}

void EditWidget::AddWidthCheckFont(Font* theFont, int theMaxPixels)
{
    mWidthCheckList.push_back(WidthCheck());
    WidthCheck& aCheck = mWidthCheckList.back();
    aCheck.mWidth = theMaxPixels;
    aCheck.mFont = theFont->Duplicate();
}

/////////////// Text ///////////////

void EditWidget::SetText(const SexyString& theText, bool leftPosToZero)
{
    mString = theText;
    EnforceMaxPixels();
    mCursorPos = mString.length();
    mHilitePos = mCursorPos;
    if (leftPosToZero)
        mLeftPos = 0;
    else
        FocusCursor(true);

    MarkDirty();
}

void EditWidget::KeyDown(KeyCode theKey)
{
    if (((theKey < 'A') || (theKey >= 'Z')) && mEditListener->AllowKey(mId, theKey))
        ProcessKey(theKey, 0);

    Widget::KeyDown(theKey);
}

void EditWidget::MouseDown(int x, int y, int theBtnNum, int theClickCount)
{
    Widget::MouseDown(x, y, theBtnNum, theClickCount);
    if (!mIsEditWidgetActive)
        return;

    mHilitePos = -1;
    mCursorPos = GetCharAt(x, y);

    if (theClickCount > 1)
    {
        mHadDoubleClick = true;
        HiliteWord();
    }

    MarkDirty();

    FocusCursor(false);
}

void EditWidget::MouseDrag(int x, int y)
{
    Widget::MouseDrag(x, y);
    if (mIsEditWidgetActive)
    {
        if (mHilitePos == -1)
            mHilitePos = mCursorPos;

        mCursorPos = GetCharAt(x, y);
        MarkDirty();

        FocusCursor(false);
    }
}

/////////////// Drawing ///////////////

void EditWidget::Draw(Graphics* g)
{
    if (mPrimeFont == NULL)
        mPrimeFont = PrimeText::Instance()->TypefaceDefault();

    if (mFont != NULL)
        DrawWithFont(g);
    else if (mPrimeFont != NULL)
        DrawWithPrimeFont(g);
}

void EditWidget::HiliteWord()
{
    SexyString& aString = GetDisplayString();

    if (mCursorPos < (int)aString.length())
    {
        mHilitePos = mCursorPos;
        while ((mHilitePos > 0) && (IsPartOfWord(aString[mHilitePos - 1])))
            mHilitePos--;

        while ((mCursorPos < (int)aString.length() - 1) && (IsPartOfWord(aString[mCursorPos + 1])))
            mCursorPos++;
        if (mCursorPos < (int)aString.length())
            mCursorPos++;
    }
}

void EditWidget::Update()
{
    Widget::Update();

    if (mHasFocus)
    {
        if (mWidgetManager->mApp->mTabletPC)
            UpdateCaretPos();

        if (++mBlinkAcc > mBlinkDelay)
        {
            MarkDirty();
            mBlinkAcc = 0;
            mShowingCursor = !mShowingCursor;
        }

        if (mIsEditWidgetActive && !mWidgetManager->mApp->IsKeyboardShowing())
        {
            if (mString.empty())
                SetText(mClearStringUndo);
            else
                mEditListener->EditWidgetText(mId, mString);
            mClearStringUndo.clear();
            mIsEditWidgetActive = false;
        }
    }
}

int EditWidget::GetCharAt(int x, int y)
{
    int aPos = 0;

    SexyString& aString = GetDisplayString();

    for (int i = mLeftPos; i < (int)aString.length(); i++)
    {
        SexyString aLoSubStr = aString.substr(mLeftPos, i - mLeftPos);
        SexyString aHiSubStr = aString.substr(mLeftPos, i - mLeftPos + 1);

        int aLoLen = 0;
        int aHiLen = 0;
        if (mFont != NULL)
        {
            aLoLen = mFont->StringWidth(aLoSubStr);
            aHiLen = mFont->StringWidth(aHiSubStr);
        }
        else if (mPrimeFont != NULL)
        {
            aLoLen = mPrimeFont->StringWidth(aLoSubStr);
            aHiLen = mPrimeFont->StringWidth(aHiSubStr);
        }
        if (x >= (aLoLen + aHiLen) / 2 + 5)
            aPos = i + 1;
    }

    return aPos;
}

void EditWidget::EnforceMaxPixels()
{
    if (mMaxPixels <= 0 && mWidthCheckList.empty())
        return;

    if (mWidthCheckList.empty())
    {
        if (mFont != NULL)
        {
            while (mFont->StringWidth(mString) > mMaxPixels)
                mString = mString.substr(0, mString.length() - 1);
        }
        else if (mPrimeFont != NULL)
        {
            while (mPrimeFont->StringWidth(mString) > mMaxPixels)
                mString = mString.substr(0, mString.length() - 1);
        }
        return;
    }

    for (WidthCheckList::iterator anItr = mWidthCheckList.begin(); anItr != mWidthCheckList.end(); ++anItr)
    {
        int aWidth = anItr->mWidth;
        if (aWidth <= 0)
        {
            aWidth = mMaxPixels;
            if (aWidth <= 0)
                continue;
        }

        if (anItr->mFont != NULL)
        {
            while (anItr->mFont->StringWidth(mString) > aWidth)
                mString = mString.substr(0, mString.length() - 1);
        }
        else if (anItr->mPrimeFont != NULL)
        {
            while (anItr->mPrimeFont->StringWidth(mString) > aWidth)
                mString = mString.substr(0, mString.length() - 1);
        }
    }
}

void EditWidget::FocusCursor(bool bigJump)
{
    while (mCursorPos < mLeftPos)
    {
        if (bigJump)
            mLeftPos = std::max(0, mLeftPos - 10);
        else
            mLeftPos = std::max(0, mLeftPos - 1);
        MarkDirty();
    }

    if (mFont != NULL)
    {
        SexyString& aString = GetDisplayString();
        while ((mWidth - 8 > 0) && (mFont->StringWidth(aString.substr(0, mCursorPos)) - mFont->StringWidth(aString.substr(0, mLeftPos)) >= mWidth - 8))
        {
            if (bigJump)
                mLeftPos = std::min(mLeftPos + 10, (int)mString.length() - 1);
            else
                mLeftPos = std::min(mLeftPos + 1, (int)mString.length() - 1);

            MarkDirty();
        }
    }
    else if (mPrimeFont != NULL)
    {
        SexyString& aString = GetDisplayString();
        while ((mWidth - 8 > 0) && (mPrimeFont->StringWidth(aString.substr(0, mCursorPos)) - mPrimeFont->StringWidth(aString.substr(0, mLeftPos)) >= mWidth - 8))
        {
            if (bigJump)
                mLeftPos = std::min(mLeftPos + 10, (int)mString.length() - 1);
            else
                mLeftPos = std::min(mLeftPos + 1, (int)mString.length() - 1);

            MarkDirty();
        }
    }
}

void EditWidget::MouseUp(int x, int y, int theBtnNum, int theClickCount)
{
    Widget::MouseUp(x, y, theBtnNum, theClickCount);
    if (!mIsOver)
        return;

    if (!mIsEditWidgetActive)
    {
        mCursorPos = GetCharAt(x, y);
        FocusCursor(false);
        AttachIME();
    }

    if (mHilitePos == mCursorPos)
        mHilitePos = -1;

    if (mHadDoubleClick)
    {
        mHilitePos = -1;
        mCursorPos = GetCharAt(x, y);

        mHadDoubleClick = false;
        HiliteWord();
    }

    MarkDirty();
}

void EditWidget::MarkDirty()
{
    if (mColors[COLOR_BKG].mAlpha != 255)
        Widget::MarkDirtyFull();
    else
        Widget::MarkDirty();
}

void EditWidget::DrawWithFont(Graphics* g)
{
    SexyString& aString = GetDisplayString();

    g->SetColor(mColors[COLOR_BKG]);
    g->FillRect(0, 0, mWidth, mHeight);

    for (int i = 0; i < 2; i++)
    {
        g->PushState();
        g->SetFont(mFont);

        if (i == 1)
        {
            int aCursorX = mFont->StringWidth(aString.substr(0, mCursorPos)) - mFont->StringWidth(aString.substr(0, mLeftPos)) + mTextInset;
            int aHiliteX = aCursorX;
            if ((mHilitePos != -1) && (mCursorPos != mHilitePos))
                aHiliteX = mFont->StringWidth(aString.substr(0, mHilitePos)) - mFont->StringWidth(aString.substr(0, mLeftPos)) + mTextInset;

            if ((!mShowingCursor || !mIsEditWidgetActive) && mHilitePos == -1)
                aCursorX += 2;

            aCursorX = std::min(std::max(0, aCursorX), mWidth - 8);
            aHiliteX = std::min(std::max(0, aHiliteX), mWidth - 8);

            int aWidthAdd = (mHilitePos == -1 || mHilitePos == mCursorPos) ? 0 : mHiliteWidthAdd;
            if (!mIsEditWidgetActive)
                aCursorX = aHiliteX;

            g->ClipRect(mClipInset + std::min(aCursorX, aHiliteX) + mCursorOffset, (mHeight - mFont->GetHeight()) / 2, abs(aHiliteX - aCursorX) + aWidthAdd, mFont->GetHeight() - mFont->GetDescent());
        }
        else
            g->ClipRect(mClipInset, 0, mWidth - mClipInset * 2, mHeight);

        bool hasfocus = mHasFocus || mDrawSelOverride;
        if (i == 1 && hasfocus)
        {
            g->SetColor(mColors[COLOR_HILITE]);
            g->FillRect(0, 0, mWidth, mHeight);
        }

        Color aColor;
        if (i == 0 || !hasfocus)
            aColor = mColors[COLOR_TEXT];
        else
            aColor = mColors[COLOR_HILITE_TEXT];
        g->SetColor(aColor);
        g->SetColor(aColor);
        g->DrawString(aString.substr(mLeftPos), mTextInset, (mHeight - mFont->GetHeight()) / 2 + mFont->GetAscent());

        g->PopState();
    }

    g->SetColor(mColors[COLOR_OUTLINE]);
    g->DrawRect(0, 0, mWidth - 1, mHeight - 1);
}

void EditWidget::DrawWithPrimeFont(Graphics* g)
{
    SexyString& aString = GetDisplayString();

    g->SetColor(mColors[COLOR_BKG]);
    g->FillRect(0, 0, mWidth, mHeight);

    for (int i = 0; i < 2; i++)
    {
        g->PushState();

        if (i == 1)
        {
            int aCursorX = mPrimeFont->StringWidth(aString.substr(0, mCursorPos)) - mPrimeFont->StringWidth(aString.substr(0, mLeftPos)) + mTextInset;
            int aHiliteX = aCursorX;
            if ((mHilitePos != -1) && (mCursorPos != mHilitePos))
                aHiliteX = mPrimeFont->StringWidth(aString.substr(0, mHilitePos)) - mPrimeFont->StringWidth(aString.substr(0, mLeftPos)) + mTextInset;

            if ((!mShowingCursor || !mIsEditWidgetActive) && mHilitePos == -1)
                aCursorX += 2;

            aCursorX = std::min(std::max(0, aCursorX), mWidth - 8);
            aHiliteX = std::min(std::max(0, aHiliteX), mWidth - 8);

            int aWidthAdd = (mHilitePos == -1 || mHilitePos == mCursorPos) ? 0 : mHiliteWidthAdd;
            if (!mIsEditWidgetActive)
                aCursorX = aHiliteX;

            g->ClipRect(mClipInset + std::min(aCursorX, aHiliteX) + mCursorOffset, (mHeight - mPrimeFont->GetHeight()) * 0.5f, abs(aHiliteX - aCursorX) + aWidthAdd, mPrimeFont->GetHeight() - mPrimeFont->GetDescent());
        }
        else
            g->ClipRect(mClipInset, 0, mWidth - mClipInset * 2, mHeight);

        bool hasfocus = mHasFocus || mDrawSelOverride;
        if (i == 1 && hasfocus)
        {
            g->SetColor(mColors[COLOR_HILITE]);
            g->FillRect(0, 0, mWidth, mHeight);
        }

        Color aColor;
        if (i == 0 || !hasfocus)
            aColor = mColors[COLOR_TEXT];
        else
            aColor = mColors[COLOR_HILITE_TEXT];
        g->SetColor(aColor);
        mPrimeFont->DrawString_Simple(g, mTextInset, (mHeight - mPrimeFont->GetAscent()) * 0.5f, aString.substr(mLeftPos), aColor);

        g->PopState();
    }

    g->SetColor(mColors[COLOR_OUTLINE]);
    g->DrawRect(0, 0, mWidth - 1, mHeight - 1);
}

void EditWidget::ProcessKey(KeyCode theKey, SexyChar theChar)
{
    bool shiftDown = mWidgetManager->mKeyDown[KEYCODE_SHIFT];
    bool controlDown = mWidgetManager->mKeyDown[KEYCODE_CONTROL];

    if ((theKey == KEYCODE_SHIFT) || (theKey == KEYCODE_CONTROL) || (theKey == KEYCODE_COMMAND))
        return;

    bool bigChange = false;
    bool removeHilite = !shiftDown;

    if (shiftDown && (mHilitePos == -1))
        mHilitePos = mCursorPos;

    SexyString anOldString = mString;
    int anOldCursorPos = mCursorPos;
    int anOldHilitePos = mHilitePos;
    int anOldLeftPos = mLeftPos;
    if ((theChar == 3) || (theChar == 24))
    {
        if ((mHilitePos != -1) && (mHilitePos != mCursorPos))
        {
            if (mCursorPos < mHilitePos)
                mWidgetManager->mApp->CopyToClipboard(SexyStringToString(GetDisplayString().substr(mCursorPos, mHilitePos)));
            else
                mWidgetManager->mApp->CopyToClipboard(SexyStringToString(GetDisplayString().substr(mHilitePos, mCursorPos)));

            if (theChar == 3)
            {
                removeHilite = false;
            }
            else
            {
                mString = mString.substr(0, std::min(mCursorPos, mHilitePos)) + mString.substr(std::max(mCursorPos, mHilitePos));
                mCursorPos = std::min(mCursorPos, mHilitePos);
                mHilitePos = -1;
                bigChange = true;
            }
        }
    }
    else if (theChar == 22)
    {
        SexyString aBaseString = StringToSexyString(mWidgetManager->mApp->GetClipboard());

        if (aBaseString.length() > 0)
        {
            SexyString aString;

            for (ulong i = 0; i < aBaseString.length(); i++)
            {
                if ((aBaseString[i] == '\r') || (aBaseString[i] == '\n'))
                    break;

                if (mFont->CharWidth(aBaseString[i]) != 0 && mEditListener->AllowChar(mId, aBaseString[i]))
                    aString += aBaseString[i];
            }

            if (mHilitePos == -1)
            {
                mString = mString.substr(0, mCursorPos) + aString + mString.substr(mCursorPos);
            }
            else
            {
                mString = mString.substr(0, std::min(mCursorPos, mHilitePos)) + aString + mString.substr(std::max(mCursorPos, mHilitePos));
                mCursorPos = std::min(mCursorPos, mHilitePos);
                mHilitePos = -1;
            }

            mCursorPos += (int)aString.length();

            bigChange = true;
        }
    }
    else if (theChar == 26)
    {
        mLastModifyIdx = -1;

        SexyString aSwapString = mString;
        int aSwapCursorPos = mCursorPos;
        int aSwapHilitePos = mHilitePos;

        mString = mUndoString;
        mCursorPos = mUndoCursor;
        mHilitePos = mUndoHilitePos;

        mUndoString = aSwapString;
        mUndoCursor = aSwapCursorPos;
        mUndoHilitePos = aSwapHilitePos;

        removeHilite = false;
    }
    else if (theKey == KEYCODE_LEFT)
    {
        if (controlDown)
        {
            while ((mCursorPos > 0) && (!IsPartOfWord(mString[mCursorPos - 1])))
                mCursorPos--;

            while ((mCursorPos > 0) && (IsPartOfWord(mString[mCursorPos - 1])))
                mCursorPos--;
        }
        else if (shiftDown || (mHilitePos == -1))
            mCursorPos--;
        else
            mCursorPos = std::min(mCursorPos, mHilitePos);
    }
    else if (theKey == KEYCODE_RIGHT)
    {
        if (controlDown)
        {
            while ((mCursorPos < (int)mString.length() - 1) && (IsPartOfWord(mString[mCursorPos + 1])))
                mCursorPos++;

            while ((mCursorPos < (int)mString.length() - 1) && (!IsPartOfWord(mString[mCursorPos + 1])))
                mCursorPos++;
        }
        if (shiftDown || (mHilitePos == -1))
            mCursorPos++;
        else
            mCursorPos = std::max(mCursorPos, mHilitePos);
    }
    else if (theKey == KEYCODE_BACK)
    {
        if (mString.length() > 0)
        {
            if ((mHilitePos != -1) && (mHilitePos != mCursorPos))
            {
                mString = mString.substr(0, std::min(mCursorPos, mHilitePos)) + mString.substr(std::max(mCursorPos, mHilitePos));
                mCursorPos = std::min(mCursorPos, mHilitePos);
                mHilitePos = -1;

                bigChange = true;
            }
            else
            {
                if (mCursorPos > 0)
                    mString = mString.substr(0, mCursorPos - 1) + mString.substr(mCursorPos);
                else
                    mString = mString.substr(mCursorPos);
                mCursorPos--;
                mHilitePos = -1;

                if (mCursorPos != mLastModifyIdx)
                    bigChange = true;
                mLastModifyIdx = mCursorPos - 1;
            }
        }
        IMEDispatcher::GetInstancePtr()->AttachIME(this);
        ShowKeyboard();
    }
    else if (theKey == KEYCODE_DELETE)
    {
        if (mString.length() > 0)
        {
            if ((mHilitePos != -1) && (mHilitePos != mCursorPos))
            {
                mString = mString.substr(0, std::min(mCursorPos, mHilitePos)) + mString.substr(std::max(mCursorPos, mHilitePos));
                mCursorPos = std::min(mCursorPos, mHilitePos);
                mHilitePos = -1;

                bigChange = true;
            }
            else
            {
                if (mCursorPos < (int)mString.length())
                    mString = mString.substr(0, mCursorPos) + mString.substr(mCursorPos + 1);

                if (mCursorPos != mLastModifyIdx)
                    bigChange = true;
                mLastModifyIdx = mCursorPos;
            }
        }
    }
    else if (theKey == KEYCODE_HOME)
    {
        mCursorPos = 0;
    }
    else if (theKey == KEYCODE_END)
    {
        mCursorPos = mString.length();
    }
    else if ((theKey == KEYCODE_RETURN) || (theKey == KEYCODE_LF))
    {
        DetachIME();
        mEditListener->EditWidgetText(mId, mString);
        mClearStringUndo.clear();
        mIsEditWidgetActive = false;
        return;
    }

    if ((mMaxChars != -1) && ((int)mString.length() > mMaxChars))
        mString = mString.substr(0, mMaxChars);

    EnforceMaxPixels();

    if (mCursorPos < 0)
        mCursorPos = 0;
    else if (mCursorPos > (int)mString.length())
        mCursorPos = mString.length();

    if (anOldCursorPos != mCursorPos)
    {
        mBlinkAcc = 0;
        mShowingCursor = true;
    }

    FocusCursor(true);

    if (removeHilite || mHilitePos == mCursorPos)
        mHilitePos = -1;

    if (!mEditListener->AllowText(mId, mString))
    {
        mString = anOldString;
        mCursorPos = anOldCursorPos;
        mHilitePos = anOldHilitePos;
        mLeftPos = anOldLeftPos;
    }
    else if (bigChange)
    {
        mUndoString = anOldString;
        mUndoCursor = anOldCursorPos;
        mUndoHilitePos = anOldHilitePos;
    }

    MarkDirty();
}

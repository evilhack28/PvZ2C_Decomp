//
//  MyButtonWidget.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "MyButtonWidget.h"

#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/WidgetManager.h"
#include "PvZ/PrimeText_Game.h"
#include "PvZ/UIHelper.h"

using namespace Sexy;

static int gButtonWidgetColors[][3] = {
	{0, 0, 0},
	{0, 0, 0},
	{0, 0, 0},
	{255, 255, 255},
	{132, 132, 132},
	{212, 212, 212}};

/////////////// Lifecycle ///////////////

MyButtonWidget::MyButtonWidget()
{
	MyButtonWidget(-1, NULL);
}

MyButtonWidget::MyButtonWidget(int theId, ButtonListener* theButtonListener)
{
	mId = theId;
	mFont = NULL;
	mPrimeFont = NULL;
	mLabelJustify = BUTTON_LABEL_CENTER;
	mIconImage = NULL;
	mButtonImage = NULL;
	mOverImage = NULL;
	mDownImage = NULL;
	mDisabledImage = NULL;
	mInverted = false;
	mBtnNoDraw = false;
	mFrameNoDraw = false;
	mButtonListener = theButtonListener;
	mHasAlpha = true;
	mOverAlpha = 0;
	mOverAlphaSpeed = 0;
	mOverAlphaFadeInSpeed = 0;
	mLastPressedBy = -1;
	mLabelOffsetX = 0;
	mLabelOffsetY = 0;

	SetColors(gButtonWidgetColors, NUM_COLORS);
}

MyButtonWidget::~MyButtonWidget()
{
	delete mFont;
	delete mPrimeFont;
}

void MyButtonWidget::AddedToManager(WidgetManager* theWidgetManager)
{
	Widget::AddedToManager(theWidgetManager);
}

void MyButtonWidget::RemovedFromManager(WidgetManager* theWidgetManager)
{
	Widget::RemovedFromManager(theWidgetManager);
}

/////////////// Label ///////////////

void MyButtonWidget::SetLable(const SexyString& theLabel)
{
	mLabel = theLabel;
}

void MyButtonWidget::SetFont(Font* theFont)
{
	delete mFont;
	mFont = theFont->Duplicate();
}

void MyButtonWidget::SetFont(PrimeTypeface* theFont)
{
	delete mPrimeFont;
	if (theFont)
		mPrimeFont = theFont;
}

DrawStringJustification MyButtonWidget::getDrawStringJust() const
{
	switch (mLabelJustify)
	{
	case BUTTON_LABEL_LEFT:
		return DS_ALIGN_LEFT_VERTICAL_MIDDLE;
	case BUTTON_LABEL_CENTER:
		return DS_ALIGN_CENTER_VERTICAL_MIDDLE;
	case BUTTON_LABEL_RIGHT:
		return DS_ALIGN_RIGHT_VERTICAL_MIDDLE;
	default:
		return DS_ALIGN_CENTER;
	}
}

/////////////// State ///////////////

bool MyButtonWidget::IsButtonDown()
{
	return mIsDown && mIsOver && !mDisabled;
}

void MyButtonWidget::SetVisible(bool isVisible)
{
	Widget::SetVisible(isVisible);
}

void MyButtonWidget::SetDisabled(bool isDisabled)
{
	Widget::SetDisabled(isDisabled);

	if (HaveButtonImage(mDisabledImage, mDisabledRect))
		MarkDirty();
}

void MyButtonWidget::Update()
{
	Widget::Update();

	if (mIsDown && mIsOver)
		mButtonListener->ButtonDownTick(mId);

	if (!mIsDown && !mIsOver && mOverAlpha > 0)
	{
		if (mOverAlphaSpeed > 0)
		{
			mOverAlpha -= mOverAlphaSpeed;
			if (mOverAlpha < 0)
				mOverAlpha = 0;
		}
		else
			mOverAlpha = 0;

		MarkDirty();
	}
	else if (mIsOver && mOverAlphaFadeInSpeed > 0 && mOverAlpha < 1)
	{
		mOverAlpha += mOverAlphaFadeInSpeed;
		if (mOverAlpha > 1)
			mOverAlpha = 1;
		MarkDirty();
	}
}

/////////////// Input ///////////////

void MyButtonWidget::MouseEnter()
{
	Widget::MouseEnter();

	if (mOverAlphaFadeInSpeed == 0 && mOverAlpha > 0)
		mOverAlpha = 0;

	if (mIsDown || HaveButtonImage(mOverImage, mOverRect) || mColors[COLOR_LABEL_HILITE] != mColors[COLOR_LABEL])
		MarkDirty();

	mButtonListener->ButtonMouseEnter(mId);
}

void MyButtonWidget::MouseLeave()
{
	Widget::MouseLeave();

	if (mOverAlphaSpeed == 0 && mOverAlpha > 0)
		mOverAlpha = 0;
	else if (mOverAlphaSpeed > 0 && mOverAlpha == 0)
		mOverAlpha = 1;

	if (mIsDown || HaveButtonImage(mOverImage, mOverRect) || mColors[COLOR_LABEL_HILITE] != mColors[COLOR_LABEL])
		MarkDirty();

	mButtonListener->ButtonMouseLeave(mId);
}

void MyButtonWidget::MouseMove(int theX, int theY)
{
	Widget::MouseMove(theX, theY);

	mButtonListener->ButtonMouseMove(mId, theX, theY);
}

void MyButtonWidget::MouseDown(int theX, int theY, int theBtnNum, int theClickCount)
{
	Widget::MouseDown(theX, theY, theBtnNum, theClickCount);

	mButtonListener->ButtonPress(mId, theClickCount);

	MarkDirty();
}

void MyButtonWidget::MouseUp(int theX, int theY, int theBtnNum, int theClickCount)
{
	Widget::MouseUp(theX, theY, theBtnNum, theClickCount);

	if (mIsOver && mWidgetManager->mHasFocus)
		mButtonListener->ButtonDepress(mId);

	MarkDirty();
}

/////////////// Drawing ///////////////

bool MyButtonWidget::HaveButtonImage(Image* theImage, const Rect& theRect)
{
	return theImage != NULL || theRect.mWidth != 0;
}

void MyButtonWidget::DrawButtonImage(Graphics* g, Image* theImage, const Rect& theRect, int x, int y)
{
	if (theRect.mWidth != 0)
		g->DrawImage(mButtonImage, x, y, theRect);
	else
		g->DrawImage(theImage, x, y);
}

void MyButtonWidget::Draw(Graphics* g)
{
	if (mBtnNoDraw)
		return;

	if (mFont == NULL && mLabel.length() > 0)
	{
		DrawWithPrimeFont(g);
		return;
	}

	bool isDown = mIsDown && mIsOver && !mDisabled;
	isDown ^= mInverted;

	int aFontX = 0;
	int aFontY = 0;

	if (mFont != NULL)
	{
		if (mLabelJustify == BUTTON_LABEL_CENTER)
			aFontX = (mWidth - mFont->StringWidth(mLabel)) / 2;
		else if (mLabelJustify == BUTTON_LABEL_RIGHT)
			aFontX = mWidth - mFont->StringWidth(mLabel);
		aFontY = (mHeight + mFont->GetAscent() - mFont->GetAscent() / 6 - 1) / 2;
	}

	g->SetFont(mFont);

	if (mButtonImage == NULL && mDownImage == NULL)
	{
		if (!mFrameNoDraw)
		{
			g->SetColor(mColors[COLOR_BKG]);
			g->FillRect(0, 0, mWidth, mHeight);
		}

		if (isDown)
		{
			if (!mFrameNoDraw)
			{
				g->SetColor(mColors[COLOR_DARK_OUTLINE]);
				g->FillRect(0, 0, mWidth - 1, 1);
				g->FillRect(0, 0, 1, mHeight - 1);

				g->SetColor(mColors[COLOR_LIGHT_OUTLINE]);
				g->FillRect(0, mHeight - 1, mWidth, 1);
				g->FillRect(mWidth - 1, 0, 1, mHeight);

				g->SetColor(mColors[COLOR_MEDIUM_OUTLINE]);
				g->FillRect(1, 1, mWidth - 3, 1);
				g->FillRect(1, 1, 1, mHeight - 3);
			}

			if (mIsOver)
				g->SetColor(mColors[COLOR_LABEL_HILITE]);
			else
				g->SetColor(mColors[COLOR_LABEL]);

			g->DrawString(mLabel, aFontX + 1, aFontY + 1);
		}
		else
		{
			if (!mFrameNoDraw)
			{
				g->SetColor(mColors[COLOR_LIGHT_OUTLINE]);
				g->FillRect(0, 0, mWidth - 1, 1);
				g->FillRect(0, 0, 1, mHeight - 1);

				g->SetColor(mColors[COLOR_DARK_OUTLINE]);
				g->FillRect(0, mHeight - 1, mWidth, 1);
				g->FillRect(mWidth - 1, 0, 1, mHeight);

				g->SetColor(mColors[COLOR_MEDIUM_OUTLINE]);
				g->FillRect(1, mHeight - 2, mWidth - 2, 1);
				g->FillRect(mWidth - 2, 1, 1, mHeight - 2);
			}

			if (mIsOver)
				g->SetColor(mColors[COLOR_LABEL_HILITE]);
			else
				g->SetColor(mColors[COLOR_LABEL]);

			g->DrawString(mLabel, aFontX, aFontY);
		}
	}
	else
	{
		if (!isDown)
		{
			if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect))
				DrawButtonImage(g, mDisabledImage, mDisabledRect, 0, 0);
			else if (mOverAlpha > 0 && HaveButtonImage(mOverImage, mOverRect))
			{
				if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1)
					DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);

				g->SetColorizeImages(true);
				g->SetColor(Color(255, 255, 255, (int)(mOverAlpha * 255)));
				DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
				g->SetColorizeImages(false);
			}
			else if ((mIsOver || mIsDown) && HaveButtonImage(mOverImage, mOverRect))
				DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
			else if (HaveButtonImage(mButtonImage, mNormalRect))
				DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);

			if (mIsOver)
				g->SetColor(mColors[COLOR_LABEL_HILITE]);
			else
				g->SetColor(mColors[COLOR_LABEL]);

			g->DrawString(mLabel, aFontX, aFontY);
		}
		else
		{
			if (HaveButtonImage(mDownImage, mDownRect))
				DrawButtonImage(g, mDownImage, mDownRect, 0, 0);
			else if (HaveButtonImage(mOverImage, mOverRect))
				DrawButtonImage(g, mOverImage, mOverRect, 1, 1);
			else
				DrawButtonImage(g, mButtonImage, mNormalRect, 1, 1);

			g->SetColor(mColors[COLOR_LABEL_HILITE]);
			g->DrawString(mLabel, aFontX + 1, aFontY + 1);
		}
	}
}

void MyButtonWidget::DrawWithPrimeFont(Graphics* g)
{
	bool isDown = mIsDown && mIsOver && !mDisabled;
	isDown ^= mInverted;

	if (mPrimeFont == NULL)
		mPrimeFont = DEBUG_TEXT_FONT_SMALL;

	if (mButtonImage == NULL && mDownImage == NULL)
	{
		if (!mFrameNoDraw)
		{
			g->SetColor(mColors[COLOR_BKG]);
			g->FillRect(0, 0, mWidth, mHeight);
		}

		if (isDown)
		{
			if (!mFrameNoDraw)
			{
				g->SetColor(mColors[COLOR_DARK_OUTLINE]);
				g->FillRect(0, 0, mWidth - 1, 1);
				g->FillRect(0, 0, 1, mHeight - 1);

				g->SetColor(mColors[COLOR_LIGHT_OUTLINE]);
				g->FillRect(0, mHeight - 1, mWidth, 1);
				g->FillRect(mWidth - 1, 0, 1, mHeight);

				g->SetColor(mColors[COLOR_MEDIUM_OUTLINE]);
				g->FillRect(1, 1, mWidth - 3, 1);
				g->FillRect(1, 1, 1, mHeight - 3);
			}

			Color aColor = mColors[COLOR_LABEL];
			if (mIsOver)
			{
				g->SetColor(mColors[COLOR_LABEL_HILITE]);
				aColor = mColors[COLOR_LABEL_HILITE];
			}
			else
			{
				g->SetColor(mColors[COLOR_LABEL]);
				aColor = mColors[COLOR_LABEL];
			}

			WriteWordInRect(g, mLabel, Rect(1, 1, mWidth, mHeight), mPrimeFont, aColor, getDrawStringJust(), false);
		}
		else
		{
			if (!mFrameNoDraw)
			{
				g->SetColor(mColors[COLOR_LIGHT_OUTLINE]);
				g->FillRect(0, 0, mWidth - 1, 1);
				g->FillRect(0, 0, 1, mHeight - 1);

				g->SetColor(mColors[COLOR_DARK_OUTLINE]);
				g->FillRect(0, mHeight - 1, mWidth, 1);
				g->FillRect(mWidth - 1, 0, 1, mHeight);

				g->SetColor(mColors[COLOR_MEDIUM_OUTLINE]);
				g->FillRect(1, mHeight - 2, mWidth - 2, 1);
				g->FillRect(mWidth - 2, 1, 1, mHeight - 2);
			}

			Color aColor = mColors[COLOR_LABEL];
			if (mIsOver)
			{
				g->SetColor(mColors[COLOR_LABEL_HILITE]);
				aColor = mColors[COLOR_LABEL_HILITE];
			}
			else
			{
				g->SetColor(mColors[COLOR_LABEL]);
				aColor = mColors[COLOR_LABEL];
			}

			WriteWordInRect(g, mLabel, Rect(0, 0, mWidth, mHeight), mPrimeFont, aColor, getDrawStringJust(), false);
		}
	}
	else
	{
		if (!isDown)
		{
			if (mDisabled && HaveButtonImage(mDisabledImage, mDisabledRect))
				DrawButtonImage(g, mDisabledImage, mDisabledRect, 0, 0);
			else if (mOverAlpha > 0 && HaveButtonImage(mOverImage, mOverRect))
			{
				if (HaveButtonImage(mButtonImage, mNormalRect) && mOverAlpha < 1)
					DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);

				g->SetColorizeImages(true);
				g->SetColor(Color(255, 255, 255, (int)(mOverAlpha * 255)));
				DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
				g->SetColorizeImages(false);
			}
			else if ((mIsOver || mIsDown) && HaveButtonImage(mOverImage, mOverRect))
				DrawButtonImage(g, mOverImage, mOverRect, 0, 0);
			else if (HaveButtonImage(mButtonImage, mNormalRect))
				DrawButtonImage(g, mButtonImage, mNormalRect, 0, 0);

			Color aColor = mColors[COLOR_LABEL];
			if (mIsOver)
			{
				g->SetColor(mColors[COLOR_LABEL_HILITE]);
				aColor = mColors[COLOR_LABEL_HILITE];
			}
			else
			{
				g->SetColor(mColors[COLOR_LABEL]);
				aColor = mColors[COLOR_LABEL];
			}

			WriteWordInRect(g, mLabel, Rect(0, 0, mWidth, mHeight), mPrimeFont, aColor, getDrawStringJust(), false);
		}
		else
		{
			if (HaveButtonImage(mDownImage, mDownRect))
				DrawButtonImage(g, mDownImage, mDownRect, 0, 0);
			else if (HaveButtonImage(mOverImage, mOverRect))
				DrawButtonImage(g, mOverImage, mOverRect, 1, 1);
			else
				DrawButtonImage(g, mButtonImage, mNormalRect, 1, 1);

			g->SetColor(mColors[COLOR_LABEL_HILITE]);
			Color aColor = mColors[COLOR_LABEL_HILITE];
			WriteWordInRect(g, mLabel, Rect(1, 1, mWidth, mHeight), mPrimeFont, aColor, getDrawStringJust(), false);
		}
	}
}

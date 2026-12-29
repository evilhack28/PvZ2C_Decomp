//
//  ButtonWidget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "ButtonWidget.h"
#include "ButtonListener.h"
#include "SexyAppFramework/Font.h"
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/WidgetManager.h"
#include "SexyAppFramework/PrimeText/PrimeText.h"
#include "ReflectionBuilder.h"

using namespace Sexy;

static int gButtonWidgetColors[][3] = {
	{0, 0, 0},
	{0, 0, 0},
	{0, 0, 0},
	{255, 255, 255},
	{132, 132, 132},
	{212, 212, 212}};

RT_CLASS_IMPLEMENT(ButtonWidget);

/////////////// Lifecycle ///////////////

ButtonWidget::ButtonWidget() : ButtonWidget(-1, NULL)
{
}

ButtonWidget::ButtonWidget(int theId, ButtonListener* theButtonListener)
{
	mId = theId;
	mFont = NULL;
	mPrimeFont = NULL;
	mLabelJustify = BUTTON_LABEL_CENTER;
	mButtonImage = NULL;
	mIconImage = NULL;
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
	mLabelOffsetY = 0;
	mLabelOffsetX = 0;

	SetColors(gButtonWidgetColors, NUM_COLORS);

	mLastPressedBy = -1;
}

ButtonWidget::~ButtonWidget()
{
	delete mFont;
}

/////////////// Fonts ///////////////

void ButtonWidget::SetFont(Font* theFont)
{
	delete mFont;
	mFont = theFont->Duplicate();
}

void ButtonWidget::SetFont(PrimeTypeface* theFont)
{
	mPrimeFont = theFont;
}

void ButtonWidget::EnsureFonts()
{
	if (mFont == NULL && mLabel.length() > 0)
		mPrimeFont = PrimeText::Instance()->TypefaceDefault();
}

/////////////// State ///////////////

bool ButtonWidget::IsButtonDown()
{
	return mIsDown && mIsOver && !mDisabled;
}

void ButtonWidget::SetDisabled(bool isDisabled)
{
	Widget::SetDisabled(isDisabled);

	if (HaveButtonImage(mDisabledImage, mDisabledRect))
		MarkDirty();
}

void ButtonWidget::OnPressed()
{
}

void ButtonWidget::Update()
{
	Widget::Update();

	if (mIsDown && mIsOver && mButtonListener != NULL)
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

void ButtonWidget::MouseEnter()
{
	Widget::MouseEnter();

	if (mOverAlphaFadeInSpeed == 0 && mOverAlpha > 0)
		mOverAlpha = 0;

	if (mIsDown || HaveButtonImage(mOverImage, mOverRect) || mColors[COLOR_LABEL_HILITE] != mColors[COLOR_LABEL])
		MarkDirty();

	if (mButtonListener != NULL)
		mButtonListener->ButtonMouseEnter(mId);
}

void ButtonWidget::MouseLeave()
{
	Widget::MouseLeave();

	if (mOverAlphaSpeed == 0 && mOverAlpha > 0)
		mOverAlpha = 0;
	else if (mOverAlphaSpeed > 0 && mOverAlpha == 0 && gSexyAppBase->mHasFocus)
		mOverAlpha = std::min(1.0, mOverAlphaSpeed * 10.0);

	if (mIsDown || HaveButtonImage(mOverImage, mOverRect) || mColors[COLOR_LABEL_HILITE] != mColors[COLOR_LABEL])
		MarkDirty();

	if (mButtonListener != NULL)
		mButtonListener->ButtonMouseLeave(mId);
}

void ButtonWidget::MouseMove(int theX, int theY)
{
	Widget::MouseMove(theX, theY);

	if (mButtonListener != NULL)
		mButtonListener->ButtonMouseMove(mId, theX, theY);
}

void ButtonWidget::MouseDown(int theX, int theY, int theBtnNum, int theClickCount)
{
	Widget::MouseDown(theX, theY, theBtnNum, theClickCount);

	if (mButtonListener != NULL)
		mButtonListener->ButtonPress(mId, theClickCount);

	MarkDirty();
}

void ButtonWidget::MouseUp(int theX, int theY, int theBtnNum, int theClickCount)
{
	Widget::MouseUp(theX, theY, theBtnNum, theClickCount);

	if (mIsOver && mWidgetManager->mHasFocus && mButtonListener != NULL)
		mButtonListener->ButtonDepress(mId);

	MarkDirty();
}

/////////////// Drawing ///////////////

bool ButtonWidget::HaveButtonImage(Image* theImage, const Rect& theRect)
{
	return theImage != NULL || theRect.mWidth != 0;
}

void ButtonWidget::DrawButtonImage(Graphics* g, Image* theImage, const Rect& theRect, int x, int y)
{
	if (theRect.mWidth != 0)
		g->DrawImage(mButtonImage ? mButtonImage : theImage, x, y, theRect);
	else
		g->DrawImage(theImage, x, y);
}

void ButtonWidget::DrawIcon(Graphics* g, Color& color, int imageX, int imageY, int textX, int textY)
{
	g->SetColor(color);

	if (mIconImage == NULL)
	{
		if (mFont != NULL)
		{
			g->SetFont(mFont);
			g->DrawString(mLabel, textX, textY);
		}
		else if (mPrimeFont != NULL)
			mPrimeFont->DrawString_Simple(g, textX, textY, mLabel);
	}
	else
		g->DrawImage(mIconImage, imageX, imageY);
}

void ButtonWidget::Draw(Graphics* g)
{
	if (mBtnNoDraw)
		return;

	EnsureFonts();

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

	int anIconX = 0;
	int anIconY = 0;

	if (mIconImage != NULL)
	{
		if (mLabelJustify == BUTTON_LABEL_CENTER)
			anIconX = (mWidth - mIconImage->GetWidth()) / 2 + mLabelOffsetX;
		else if (mLabelJustify == BUTTON_LABEL_RIGHT)
			anIconX = mWidth - mIconImage->GetWidth();
		anIconY = (mHeight - mIconImage->GetHeight()) / 2 + mLabelOffsetY;
	}

	Color aColor;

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
				aColor = mColors[COLOR_LABEL_HILITE];
			else
				aColor = mColors[COLOR_LABEL];

			DrawIcon(g, aColor, anIconX + 1, anIconY + 1, aFontX + 1, aFontY + 1);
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
				aColor = mColors[COLOR_LABEL_HILITE];
			else
				aColor = mColors[COLOR_LABEL];

			DrawIcon(g, aColor, anIconX, anIconY, aFontX, aFontY);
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
				aColor = mColors[COLOR_LABEL_HILITE];
			else
				aColor = mColors[COLOR_LABEL];

			DrawIcon(g, aColor, anIconX, anIconY, aFontX, aFontY);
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
			DrawIcon(g, mColors[COLOR_LABEL_HILITE], anIconX + 1, anIconY + 1, aFontX + 1, aFontY + 1);
		}
	}
}

/////////////// Reflection ///////////////

void ButtonWidget::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ButtonWidget);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Widget);

	REFLECTION_CLASSBUILDER_END(ButtonWidget);
}

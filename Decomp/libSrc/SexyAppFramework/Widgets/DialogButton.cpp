//
//  DialogButton.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "DialogButton.h"
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/Font.h"
#include "SexyAppFramework/PrimeText/PrimeTypeface.h"

using namespace Sexy;

static int gDialogButtonColors[][3] = {
	{255, 255, 255},
	{255, 255, 255},
	{0, 0, 0},
	{255, 255, 255},
	{132, 132, 132},
	{212, 212, 212}};

/////////////// Lifecycle ///////////////

DialogButton::DialogButton(Image* theComponentImage, int theId, ButtonListener* theListener) :
	ButtonWidget(theId, theListener)
{
	mComponentImage = theComponentImage;

	if (mComponentImage && mComponentImage->GetCelCount() == 3)
	{
		mNormalRect = mComponentImage->GetCelRect(0);
		mOverRect = mComponentImage->GetCelRect(1);
		mDownRect = mComponentImage->GetCelRect(2);
	}

	mTextOffsetX = mTextOffsetY = 0;
	mTranslateX = mTranslateY = 1;
	mDoFinger = true;

	SetColors(gDialogButtonColors, NUM_COLORS);
}

/////////////// Drawing ///////////////

void DialogButton::Draw(Graphics* g)
{
	if (mBtnNoDraw)
		return;

	if (mComponentImage == NULL)
	{
		ButtonWidget::Draw(g);
		return;
	}

	EnsureFonts();

	bool doTranslate = IsButtonDown();

	if (mNormalRect.mWidth == 0)
	{
		if (doTranslate)
			g->Translate(mTranslateX, mTranslateY);

		g->DrawImageBox(Rect(0, 0, mWidth, mHeight), mComponentImage);
	}
	else
	{
		if (mDisabled && (mDisabledRect.mWidth > 0) && (mDisabledRect.mHeight > 0))
			g->DrawImageBox(mDisabledRect, Rect(0, 0, mWidth, mHeight), mComponentImage);
		else if (IsButtonDown())
			g->DrawImageBox(mDownRect, Rect(0, 0, mWidth, mHeight), mComponentImage);
		else if (mOverAlpha > 0)
		{
			if (mOverAlpha < 1)
				g->DrawImageBox(mNormalRect, Rect(0, 0, mWidth, mHeight), mComponentImage);

			g->SetColorizeImages(true);
			g->SetColor(Color(255, 255, 255, (int)(mOverAlpha * 255)));
			g->DrawImageBox(mOverRect, Rect(0, 0, mWidth, mHeight), mComponentImage);
			g->SetColorizeImages(false);
		}
		else if (mIsOver)
			g->DrawImageBox(mOverRect, Rect(0, 0, mWidth, mHeight), mComponentImage);
		else
			g->DrawImageBox(mNormalRect, Rect(0, 0, mWidth, mHeight), mComponentImage);

		if (doTranslate)
			g->Translate(mTranslateX, mTranslateY);
	}

	if (mPrimeFont != NULL || mFont != NULL)
	{
		Color aColor;
		if (mIsOver)
			aColor = mColors[COLOR_LABEL_HILITE];
		else
			aColor = mColors[COLOR_LABEL];

		if (mFont != NULL)
		{
			g->SetColor(aColor);
			g->SetFont(mFont);

			int aFontX = (mWidth - mFont->StringWidth(mLabel)) / 2;
			int aFontY = (mHeight + mFont->GetAscent() - mFont->GetAscentPadding() - mFont->GetAscent() / 6 - 1) / 2;

			g->DrawString(mLabel, aFontX + mTextOffsetX, aFontY + mTextOffsetY);
		}
		else if (mPrimeFont != NULL)
		{
			int aFontX = (mWidth - mPrimeFont->StringWidth(mLabel)) / 2;
			int aFontY = (mHeight + mPrimeFont->GetAscent() - mPrimeFont->GetAscentPadding() - mPrimeFont->GetAscent() / 6 - 1) / 2;

			mPrimeFont->DrawString_Simple(g, aFontX + mTextOffsetX, aFontY + mTextOffsetY, mLabel);
		}
	}

	if (mIconImage != NULL)
	{
		if (mIsOver)
			g->SetColor(mColors[COLOR_LABEL_HILITE]);
		else
			g->SetColor(mColors[COLOR_LABEL]);

		int aIconX = (mWidth - mIconImage->GetWidth()) / 2;
		int aIconY = (mHeight - mIconImage->GetHeight()) / 2;

		g->DrawImage(mIconImage, aIconX + mTextOffsetX, aIconY + mTextOffsetY);
	}

	if (doTranslate)
		g->Translate(-mTranslateX, -mTranslateY);
}

//
//  HyperlinkWidget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "HyperlinkWidget.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

HyperlinkWidget::HyperlinkWidget(int theId, ButtonListener* theButtonListener) :
	ButtonWidget(theId, theButtonListener),
	mColor(255, 255, 255),
	mOverColor(255, 255, 255)
{
	mFont = NULL;
	mDoFinger = true;
	mPrimeFont = NULL;
	mUnderlineOffset = 3;
	mUnderlineSize = 1;
}

/////////////// Input ///////////////

void HyperlinkWidget::MouseEnter()
{
	ButtonWidget::MouseEnter();

	MarkDirtyFull();
}

void HyperlinkWidget::MouseLeave()
{
	ButtonWidget::MouseLeave();

	MarkDirtyFull();
}

void HyperlinkWidget::Draw(Graphics* g)
{
	EnsureFonts();

	Color aColor;
	if (mIsOver)
		aColor = mOverColor;
	else
		aColor = mColor;

	float aStringWidth;
	int aFontX;
	int aFontY;
	if (mFont != NULL)
	{
		aStringWidth = mFont->StringWidth(mLabel);
		aFontX = (mWidth - mFont->StringWidth(mLabel)) / 2;
		aFontY = (mHeight + mFont->GetAscent()) / 2 - 1;

		g->SetFont(mFont);
		g->DrawString(mLabel, aFontX, aFontY);
	}
	else if (mPrimeFont != NULL)
	{
		aStringWidth = mPrimeFont->StringWidth(mLabel);
		aFontX = (mWidth - mPrimeFont->StringWidth(mLabel)) / 2;
		aFontY = (mHeight + mPrimeFont->GetAscent()) / 2 - 1;

		PrimeGlyphMesh* aMesh = mPrimeFont->PrepareString_Simple(aFontX, aFontY, mLabel);
		delete aMesh;
	}
	else
	{
		aStringWidth = 0;
		aFontX = 0;
		aFontY = 0;
	}

	for (int i = 0; i < mUnderlineSize; i++)
		g->FillRect(aFontX, aFontY + mUnderlineOffset + i, aStringWidth, 1);
}

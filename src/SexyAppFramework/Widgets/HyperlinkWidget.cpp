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

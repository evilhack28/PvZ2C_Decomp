//
//  ScrollbuttonWidget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "ScrollbuttonWidget.h"
#include "SexyAppFramework/Graphics.h"
#include "ReflectionBuilder.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

ScrollbuttonWidget::ScrollbuttonWidget() : ScrollbuttonWidget(-1, NULL)
{
}

ScrollbuttonWidget::ScrollbuttonWidget(int theId, ButtonListener *theButtonListener, int theType) : ButtonWidget(theId, theButtonListener)
{
	mHorizontal = false;
	mType = theType;
}

ScrollbuttonWidget::~ScrollbuttonWidget()
{
}

/////////////// Drawing ///////////////

void ScrollbuttonWidget::Draw(Graphics *g)
{
	if (mButtonImage == NULL && mDownImage == NULL)
	{
		int anArrowOffset = 0;

		g->SetColor(GetColor(COLOR_BKG));
		g->FillRect(0, 0, mWidth, mHeight);

		if (mIsDown && mIsOver && !mDisabled)
		{
			anArrowOffset = 1;
			g->SetColor(GetColor(COLOR_MEDIUM_OUTLINE));
			g->DrawRect(0, 0, mWidth-1, mHeight-1);
		}
		else
		{
			g->SetColor(GetColor(COLOR_LIGHT_OUTLINE));
			g->FillRect(1, 1, mWidth-2, 1);
			g->FillRect(1, 1, 1, mHeight-2);

			g->SetColor(GetColor(COLOR_DARK_OUTLINE));
			g->FillRect(0, mHeight - 1, mWidth, 1);
			g->FillRect(mWidth - 1, 0, 1, mHeight);

			g->SetColor(GetColor(COLOR_MEDIUM_OUTLINE));
			g->FillRect(1, mHeight - 2, mWidth - 2, 1);
			g->FillRect(mWidth - 2, 1, 1, mHeight - 2);
		}

		if (!mDisabled)
			g->SetColor(GetColor(COLOR_DARK_OUTLINE));
		else
			g->SetColor(GetColor(COLOR_MEDIUM_OUTLINE));

		if (mHorizontal || (mType==3 || mType==4))
		{
			for (int i = 0; i < 4; i++)
			{
				if (mId == 0 || mType==3)
					g->FillRect(i + (mWidth-4)/2 + anArrowOffset, mHeight/2 - i - 1 + anArrowOffset, 1, 1 + i*2);
				else
					g->FillRect((3 - i) + (mWidth-4)/2 + anArrowOffset, mHeight/2 - i - 1 + anArrowOffset, 1, 1 + i*2);
			}
		}
		else
		{
			for (int i = 0; i < 4; i++)
			{
				if (mId == 0 || mType==1)
					g->FillRect(mWidth/2 - i - 1 + anArrowOffset, i + (mHeight-4)/2 + anArrowOffset, 1 + i*2, 1);
				else
					g->FillRect(mWidth/2 - i - 1 + anArrowOffset, (3 - i) + (mHeight-4)/2 + anArrowOffset, 1 + i*2, 1);
			}
		}
	}
	else
	{
		int aCel;
		if (mType > 0)
		{
			aCel = mType - 1;
			if (aCel > 2 && mButtonImage->mNumCols <= 2)
				aCel = mType - 3;
		}
		else
		{
			aCel = 0;
			if (mHorizontal && mButtonImage->mNumCols > 2)
				aCel = 2;
			if (mId == 1)
				aCel++;
		}

		if (mIsDown && mIsOver && !mDisabled)
			g->DrawImageCel(mDownImage, 0, 0, aCel);
		else if (mDisabled && mDisabledImage != NULL)
			g->DrawImageCel(mDisabledImage, 0, 0, aCel);
		else
			g->DrawImageCel(mButtonImage, 0, 0, aCel);
	}
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ScrollbuttonWidget);

void ScrollbuttonWidget::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ScrollbuttonWidget);
	REFLECTION_CLASSBUILDER_END(ScrollbuttonWidget);
}

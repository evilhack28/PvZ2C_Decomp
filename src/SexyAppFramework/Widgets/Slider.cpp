//
//  Slider.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-11.
//

#include "SexyAppFramework/Common.h"

#include "Slider.h"
#include "SliderListener.h"
#include "SexyAppFramework/Graphics.h"
#include "SexyAppFramework/Image.h"
#include "SexyAppFramework/SexyApp.h"
#include "SexyAppFramework/WidgetManager.h"
#include "SexyAppFramework/InteractiveSoundManager.h"
#include "ReflectionBuilder.h"

using namespace Sexy;

RT_CLASS_IMPLEMENT(Slider);

/////////////// Lifecycle ///////////////

Slider::Slider() : Slider(NULL, NULL, -1, NULL)
{
}

Slider::Slider(Image* theTrackImage, Image* theThumbImage, int theId, SliderListener* theListener) :
	mListener(theListener),
	mVal(0.0),
	mId(theId),
	mTrackImage(theTrackImage),
	mThumbImage(theThumbImage),
	mUsedFillImage(NULL),
	mKnobRotationRadsPerValUnit(0),
	mOutlineColor(Color::White),
	mBkgColor(80, 80, 80),
	mSliderColor(Color::White),
	mKnobSize(5),
	mKnobShadowOffsets(0, 0)
{
	mDragging = false;
	mHorizontal = true;
	mNumSteps = 1;
	mRelX = mRelY = 0;
	mSlidingLeft = false;
	mSlidingRight = false;
	mStepSound = NULL;
	mStepMode = false;
	mCurStep = 0;
	mFillInset = 0;
	mDrawKnobShadow = false;
	mKnobInsideFactor = 0;
	mSlideSpeed = 0.01f;
}

/////////////// Accessors ///////////////

void Slider::SetValue(double theValue)
{
	double anOldVal = mVal;

	mVal = theValue;
	if (mVal < 0.0)
		mVal = 0.0;
	else if (mVal > 1.0)
		mVal = 1.0;

	if (mVal != anOldVal)
		mListener->SliderVal(mId, mVal);

	MarkDirtyFull();
}

void Slider::SetFillImage(Image* image, int gapFromZero)
{
	mUsedFillImage = image;
	mUsedFillGapFromZero = gapFromZero;
}

void Slider::SetStepMode(int num_steps, int cur_step, char const* step_sound)
{
	mNumSteps = num_steps;
	mStepMode = true;
	SetStepValue(cur_step);
	mStepSound = step_sound;
}

void Slider::SetStepValue(int cur_step)
{
	if (cur_step < 0)
		cur_step = 0;
	if (cur_step > mNumSteps)
		cur_step = mNumSteps;

	if (mCurStep != cur_step)
	{
		mCurStep = cur_step;
		SetValue((double)cur_step / mNumSteps);
		if (mStepSound != NULL)
			gSexyApp->mInteractiveSoundManager->SendEvent(mStepSound);
	}
}

void Slider::SetKnobInside(int knobInsideFactor)
{
	mKnobInsideFactor = knobInsideFactor * 0.5f;
}

void Slider::SetKnobRotationRate(float knobRotationRadiansPerSliderValUnit)
{
	mKnobRotationRadsPerValUnit = knobRotationRadiansPerSliderValUnit;
}

void Slider::SetDrawKnobShadow(bool drawShadow)
{
	mDrawKnobShadow = drawShadow;
	if (drawShadow)
		mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_CLIP;
	else
		mWidgetFlagsMod.mRemoveFlags &= WIDGETFLAGS_CLIP;
}

void Slider::SetKnobShadowOffsets(Point offsets)
{
	mKnobShadowOffsets = offsets;
}

bool Slider::HasTransparencies()
{
	return true;
}

/////////////// Update ///////////////

void Slider::Update()
{
	Widget::Update();

	mSlidingLeft = false;
	mSlidingRight = false;
}

/////////////// Input ///////////////

void Slider::MouseMove(int x, int y)
{
	if (mHorizontal)
	{
		int aThumbWidth = mThumbImage == NULL ? mKnobSize : mThumbImage->GetCelWidth();
		int aThumbX = (int)(mVal * (mWidth - aThumbWidth));

		if (x >= aThumbX && x < aThumbX + aThumbWidth)
			mWidgetManager->mApp->SetCursor(CURSOR_DRAGGING);
		else
			mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
	}
	else
	{
		int aThumbHeight = mThumbImage == NULL ? mKnobSize : mThumbImage->GetCelHeight();
		int aThumbY = (int)(mVal * (mHeight - aThumbHeight));

		if (y >= aThumbY && y < aThumbY + aThumbHeight)
			mWidgetManager->mApp->SetCursor(CURSOR_DRAGGING);
		else
			mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
	}
}

void Slider::MouseDown(int x, int y, int theClickCount)
{
	if (mHorizontal)
	{
		int aThumbWidth = mThumbImage == NULL ? mKnobSize : mThumbImage->GetCelWidth();
		int aThumbX = (int)(mVal * (mWidth - aThumbWidth));

		if (x >= aThumbX && x < aThumbX + aThumbWidth)
		{
			mWidgetManager->mApp->SetCursor(CURSOR_DRAGGING);
			mDragging = true;
			mRelX = x - aThumbX;
		}
		else
		{
			double pos = (double)x / mWidth;
			SetValue(pos);
		}
	}
	else
	{
		int aThumbHeight = mThumbImage == NULL ? mKnobSize : mThumbImage->GetCelHeight();
		int aThumbY = (int)(mVal * (mHeight - aThumbHeight));

		if (y >= aThumbY && y < aThumbY + aThumbHeight)
		{
			mWidgetManager->mApp->SetCursor(CURSOR_DRAGGING);
			mDragging = true;
			mRelY = y - aThumbY;
		}
		else
		{
			double pos = (double)y / mHeight;
			SetValue(pos);
		}
	}
}

void Slider::MouseDrag(int x, int y)
{
	if (mDragging)
	{
		double anOldVal = mVal;

		if (mHorizontal)
		{
			int aThumbWidth = mThumbImage ? mThumbImage->GetCelWidth() : mKnobSize;
			mVal = (x - mRelX) / (double)(mWidth - aThumbWidth);
		}
		else
		{
			int aThumbHeight = mThumbImage ? mThumbImage->GetCelHeight() : mKnobSize;
			mVal = (y - mRelY) / (double)(mHeight - aThumbHeight);
		}

		if (mVal < 0.0)
			mVal = 0.0;
		if (mVal > 1.0)
			mVal = 1.0;

		if (mVal != anOldVal)
		{
			mListener->SliderVal(mId, mVal);
			MarkDirtyFull();
		}
	}
}

void Slider::MouseUp(int x, int y)
{
	mDragging = false;
	mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
	mListener->SliderVal(mId, mVal);
	mListener->SliderReleased(mId, mVal);
}

void Slider::MouseLeave()
{
	if (!mDragging)
		mWidgetManager->mApp->SetCursor(CURSOR_POINTER);
}

/////////////// Drawing ///////////////

void Slider::GetDrawPositions(Rect& barRect, float& knobPos)
{
	barRect = Rect(0, 0, mWidth, mHeight);

	if (mHorizontal)
	{
		float aKnobSize = mThumbImage ? mThumbImage->GetCelWidth() : mKnobSize;
		barRect.mX = aKnobSize * mKnobInsideFactor;
		barRect.mWidth = mWidth - aKnobSize * mKnobInsideFactor * 2;
		knobPos = aKnobSize * 0.5f + (mWidth - aKnobSize) * mVal;
	}
	else
	{
		float aKnobSize = mThumbImage ? mThumbImage->GetCelHeight() : mKnobSize;
		barRect.mY = aKnobSize * mKnobInsideFactor;
		barRect.mHeight = mHeight - aKnobSize * mKnobInsideFactor * 2;
		knobPos = aKnobSize * 0.5f + (mHeight - aKnobSize) * mVal;
	}
}


/////////////// Reflection ///////////////

void Slider::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(Slider);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(Widget);

	REFLECTION_CLASSBUILDER_END(Slider);
}

//
//  ScrollWidget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-18.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/drivers/misc/iphoneos/ScrollWidget.h"
#include "SexyAppFramework/drivers/misc/iphoneos/PageControl.h"
#include "SexyAppFramework/SexyVector.h"
#include "SexyAppFramework/WidgetManager.h"
#include "ReflectionBuilder.h"

static const int FRAMEWORK_UPDATE_RATE = 100;

int ticksForSeconds(float seconds)
{
	return (int)(FRAMEWORK_UPDATE_RATE * seconds);
}

static const int SCROLL_INDICATORS_FLASH_TICKS = ticksForSeconds(1.0f);

Sexy::FPoint PointAddScaled(const Sexy::FPoint &augend, const Sexy::FPoint &addend, float factor)
{
	Sexy::FPoint result;
	result.mX = augend.mX + addend.mX * factor;
	result.mY = augend.mY + addend.mY * factor;
	return result;
}

void DrawHorizontalStretchableImage(Sexy::Graphics *g, Sexy::Image *image, const Sexy::Rect &destRect)
{
	int width = image->GetWidth();
	int height = image->GetHeight();
	Sexy::Rect leftSrc(0, 0, (width - 1) / 2, height);
	Sexy::Rect midSrc(leftSrc.mWidth, 0, 1, height);
	Sexy::Rect rightSrc(midSrc.mX + midSrc.mWidth, 0, width - leftSrc.mWidth - midSrc.mWidth, height);
	int y = destRect.mY + (destRect.mHeight - height) / 2;
	Sexy::Rect midDest(destRect.mX + leftSrc.mWidth, y, destRect.mWidth - leftSrc.mWidth - rightSrc.mWidth, height);
	g->DrawImage(image, destRect.mX, y, leftSrc);
	g->DrawImage(image, midDest, midSrc);
	g->DrawImage(image, destRect.mX + destRect.mWidth - rightSrc.mWidth, y, rightSrc);
}

void DrawVerticalStretchableImage(Sexy::Graphics *g, Sexy::Image *image, const Sexy::Rect &destRect)
{
	int width = image->GetWidth();
	int height = image->GetHeight();
	Sexy::Rect topSrc(0, 0, width, (height - 1) / 2);
	Sexy::Rect midSrc(0, topSrc.mHeight, width, 1);
	Sexy::Rect bottomSrc(0, midSrc.mY + midSrc.mHeight, width, height - topSrc.mHeight - midSrc.mHeight);
	int x = destRect.mX + (destRect.mWidth - width) / 2;
	Sexy::Rect midDest(x, destRect.mY + topSrc.mHeight, width, destRect.mHeight - topSrc.mHeight - bottomSrc.mHeight);
	g->DrawImage(image, x, destRect.mY, topSrc);
	g->DrawImage(image, midDest, midSrc);
	g->DrawImage(image, x, destRect.mY + destRect.mHeight - bottomSrc.mHeight, bottomSrc);
}

namespace Sexy
{

/////////////// Accessors ///////////////

void ScrollWidget::SetScrollSnapper(ScrollSnapper *scrollSnapper)
{
	mScrollSnapper = scrollSnapper;
}

void ScrollWidget::FlashIndicators()
{
	mIndicatorsFlashTimer = std::max(mIndicatorsFlashTimer, SCROLL_INDICATORS_FLASH_TICKS);
}

void ScrollWidget::SetPageControl(PageControl *pageControl)
{
	mPageControl = pageControl;
	if (mPagingEnabled)
		mPageControl->SetNumberOfPages(mPageCountHorizontal);
}

void ScrollWidget::SetAlignment(Alignment alignX, Alignment alignY)
{
	mAlignX = alignX;
	mAlignY = alignY;
	CacheDerivedValues();
}

void ScrollWidget::SetScrollMode(ScrollMode mode)
{
	mScrollMode = mode;
	CacheDerivedValues();
}

void ScrollWidget::SetScrollInsets(const Insets &insets)
{
	mScrollInsets = insets;
	CacheDerivedValues();
}

void ScrollWidget::SetIndicatorsInsets(const Insets &insets)
{
	mIndicatorsInsets = insets;
}

void ScrollWidget::EnablePaging(bool enable)
{
	mPagingEnabled = enable;
}

void ScrollWidget::EnableBackgroundFill(bool enable)
{
	mFillBackground = enable;
}

void ScrollWidget::EnableOverlays(bool enable)
{
	mDrawOverlays = enable;
}

void ScrollWidget::SetBackgroundImage(Image *image)
{
	mBackgroundImage = image;
}

int ScrollWidget::GetPageVertical()
{
	return mCurrentPageVertical;
}

void ScrollWidget::EnableBounce(bool enable)
{
	mBounceEnabled = enable;
}

void ScrollWidget::EnableIndicators(Image *indicatorsImage, Image *indicatorsBackgroundImage)
{
	mIndicatorsImage = indicatorsImage;
	mIndicatorsBackgroundImage = indicatorsBackgroundImage;
}

void ScrollWidget::SetPermanentIndicators(bool permanent)
{
	if (permanent)
	{
		mIndicatorsFlashTimer = 0x7fffffff;
		mIndicatorsOpacity = 1.0f;
	}
	else
	{
		mIndicatorsFlashTimer = 0;
		mIndicatorsOpacity = 0.0f;
	}
}

void ScrollWidget::SetPageHorizontal(int page, bool animated)
{
	SetPage(page, mCurrentPageVertical, animated);
}

void ScrollWidget::SetPageVertical(int page, bool animated)
{
	SetPage(mCurrentPageHorizontal, page, animated);
}

int ScrollWidget::GetPageHorizontal()
{
	return mCurrentPageHorizontal;
}

bool ScrollWidget::GetNeedsScroller() const
{
	return mScrollPractical != SCROLL_DISABLED;
}

FPoint ScrollWidget::GetScrollOffset() const
{
	return mScrollOffset;
}

FPoint ScrollWidget::GetScrollMin() const
{
	return mScrollMin;
}

FPoint ScrollWidget::GetScrollMax() const
{
	return mScrollMax;
}

Widget *ScrollWidget::GetClientWidget()
{
	return mClient;
}

bool ScrollWidget::GetIsTrackingTouch()
{
	return mScrollTracking;
}

void ScrollWidget::SetTimeDTForScrolling(const float dt)
{
	mTimeDTForScrolling = dt;
}

void ScrollWidget::ClientSizeChanged()
{
	if (mClient)
		CacheDerivedValues();
}

void ScrollWidget::CancelCurrentScroll()
{
	if (mScrollTouchID != 0)
		mScrollForcePassThrough = true;
}

void ScrollWidget::RemoveWidget(Widget *theWidget)
{
	if (mClient == theWidget)
		mClient = NULL;
	super::RemoveWidget(theWidget);
}

/////////////// Lifecycle ///////////////

ScrollWidget::ScrollWidget(ScrollWidgetListener *listener)
{
	mScrollSnapper = &DefaultScrollSnapper::GetInstance();
	Init(listener);
}

ScrollWidget::ScrollWidget()
{
	mScrollSnapper = &DefaultScrollSnapper::GetInstance();
	Init(NULL);
}

ScrollWidget::~ScrollWidget()
{
	RemoveAllWidgets(true, true);
}

void ScrollWidget::Init(ScrollWidgetListener *listener)
{
	mListener = listener;
	mScrollMode = SCROLL_VERTICAL;
	mClient = NULL;
	mClientLastDown = NULL;
	mPageControl = NULL;
	mIndicatorsProxy = NULL;
	mIndicatorsImage = NULL;
	mIndicatorsBackgroundImage = NULL;
	mAlignX = ALIGN_MIN;
	mAlignY = ALIGN_MIN;
	mScrollInsets = Insets(0, 0, 0, 0);
	mScrollTracking = false;
	mScrollForcePassThrough = false;
	mSeekScrollTarget = false;
	mBounceEnabled = true;
	mPagingEnabled = false;
	mCheckClientWidget = false;
	mClientWidgetChecked = false;
	mIndicatorsInsets = Insets(0, 0, 0, 0);
	mIndicatorsFlashTimer = 0;
	mBackgroundImage = NULL;
	mFillBackground = false;
	mDrawOverlays = false;
	mScrollTouchID = 0;
	mIndicatorsOpacity = 0.0f;
	mTimeDTForScrolling = 0.01f;
	mScrollDragThreshold = FPoint(6.0f, 6.0f);
	mWasPreviouslyScrollingToTarget = false;
	mCircleScroll = false;
	mCircleAdditionWidth = 0;
	mThresholdScale = 1.0f;
	mScrollOffset = FPoint(0.0f, 0.0f);
	mScrollVelocity = FPoint(0.0f, 0.0f);
	mClip = true;
	mIndicatorsProxy = new ProxyWidget(this);
	mIndicatorsProxy->mZOrder = 0x7fffffff;
	mIndicatorsProxy->mMouseVisible = false;
	mIndicatorsProxy->Resize(0, 0, mWidth, mHeight);
	super::AddWidget(mIndicatorsProxy);
}

/////////////// Layout ///////////////

/////////////// Scrolling ///////////////

void ScrollWidget::Resize(int x, int y, int width, int height)
{
	super::Resize(x, y, width, height);
	if (mIndicatorsProxy)
		mIndicatorsProxy->Resize(0, 0, width, height);
	CacheDerivedValues();
}

void ScrollWidget::AddWidget(Widget *theWidget)
{
	if (!mClient)
	{
		mClient = theWidget;
		theWidget->mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_ALLOW_MOUSE;
		theWidget->Move((int)mScrollOffset.mX, (int)mScrollOffset.mY);
		super::AddWidget(mClient);
		CacheDerivedValues();
	}
}

void ScrollWidget::SetScrollOffset(FPoint anOffset, bool animated)
{
	if (animated)
	{
		mScrollTarget = anOffset;
		mSeekScrollTarget = true;
	}
	else
	{
		mScrollOffset = anOffset;
		mScrollVelocity = FPoint(0.0f, 0.0f);
		if (mClient)
			mClient->Move((int)mScrollOffset.mX, (int)mScrollOffset.mY);
	}
	CircleSetScrollOffset(anOffset, animated);
}

void ScrollWidget::ScrollToMin(bool animated)
{
	SetScrollOffset(mScrollMax, animated);
}

void ScrollWidget::ScrollToPoint(const Point &point, bool animated)
{
	if (!mIsDown)
	{
		FPoint offset;
		offset.mX = -point.mX;
		offset.mY = -point.mY;
		SetScrollOffset(offset, animated);
	}
}

void ScrollWidget::SetPage(int hpage, int vpage, bool animated)
{
	if (mPagingEnabled)
	{
		mCurrentPageHorizontal = std::max(0, std::min(hpage, mPageCountHorizontal - 1));
		mCurrentPageVertical = std::max(0, std::min(vpage, mPageCountVertical - 1));
		FPoint offset;
		offset.mX = mScrollInsets.mLeft - mCurrentPageHorizontal * mPageSize.mX;
		offset.mY = mScrollInsets.mTop - mCurrentPageVertical * mPageSize.mY;
		SetScrollOffset(offset, animated);
	}
}

void ScrollWidget::AddOverlayImage(Image *image, const Point &offset)
{
	mDrawOverlays = true;
	Overlays::iterator it;
	for (it = mOverlays.begin(); it != mOverlays.end(); ++it)
	{
		if (it->image == image)
		{
			it->offset = offset;
			return;
		}
	}
	Overlay overlay;
	overlay.image = image;
	overlay.offset = offset;
	mOverlays.push_back(overlay);
}

/////////////// Update ///////////////

void ScrollWidget::Update()
{
	Widget::Update();

	if (mVisible && !mDisabled)
	{
		if (!mIsDown && !mScrollTracking)
		{
			float aMinX = mScrollMin.mX;
			float aMinY = mScrollMin.mY;
			float aMaxX = mScrollMax.mX;
			float aMaxY = mScrollMax.mY;

			if (mSeekScrollTarget)
			{
				if (reinterpret_cast<const SexyVector2&>((const FPoint&)(mScrollTarget - mScrollOffset)).MagnitudeSquared() < 0.01f)
				{
					mScrollOffset = mScrollTarget;
					mSeekScrollTarget = false;
					if (mListener)
						mListener->ScrollTargetReached(this);
					if (mPagingEnabled && mPageControl)
						mPageControl->SetCurrentPage(mCurrentPageHorizontal);
				}
				else
				{
					aMinX = aMaxX = mScrollTarget.mX;
					aMinY = aMaxY = mScrollTarget.mY;
				}
			}

			if (reinterpret_cast<SexyVector2&>(mScrollVelocity).MagnitudeSquared() < 0.0001f)
			{
				mScrollVelocity = FPoint(0.0f, 0.0f);
				if (mCheckClientWidget && !mClientWidgetChecked)
				{
					CheckClientWidget();
					mClientWidgetChecked = true;
				}
			}
			else
			{
				bool outX = mScrollOffset.mX < aMinX || mScrollOffset.mX >= aMaxX;
				bool outY = mScrollOffset.mY < aMinY || mScrollOffset.mY >= aMaxY;
				FPoint aFriction;
				aFriction.mX = outX ? 0.85f : 0.975f;
				aFriction.mY = outY ? 0.85f : 0.975f;
				mScrollOffset = PointAddScaled(mScrollOffset, mScrollVelocity, mTimeDTForScrolling);
				mScrollVelocity = mScrollVelocity * aFriction;
				if (mCheckClientWidget && !mScrollTracking)
					CheckClientWidget();
			}

			if (mScrollOffset.mX < aMinX)
			{
				if (!mBounceEnabled && !mSeekScrollTarget)
				{
					mScrollOffset.mX = aMinX;
					mScrollVelocity.mX = 0.0f;
				}
				else
					mScrollOffset.mX += (aMinX - mScrollOffset.mX) * 0.1f;
			}
			else if (mScrollOffset.mX > aMaxX)
			{
				if (!mBounceEnabled && !mSeekScrollTarget)
				{
					mScrollOffset.mX = aMaxX;
					mScrollVelocity.mX = 0.0f;
				}
				else
					mScrollOffset.mX += (aMaxX - mScrollOffset.mX) * 0.1f;
			}

			if (mScrollOffset.mY < aMinY)
			{
				if (!mBounceEnabled && !mSeekScrollTarget)
				{
					mScrollOffset.mY = aMinY;
					mScrollVelocity.mY = 0.0f;
				}
				else
					mScrollOffset.mY += (aMinY - mScrollOffset.mY) * 0.1f;
			}
			else if (mScrollOffset.mY > aMaxY)
			{
				if (!mBounceEnabled && !mSeekScrollTarget)
				{
					mScrollOffset.mY = aMaxY;
					mScrollVelocity.mY = 0.0f;
				}
				else
					mScrollOffset.mY += (aMaxY - mScrollOffset.mY) * 0.1f;
			}

			if (mClient)
				mClient->Move((int)mScrollOffset.mX, (int)mScrollOffset.mY);

			if (mIndicatorsFlashTimer > 0)
				mIndicatorsFlashTimer--;
		}
		else
			FlashIndicators();

		if (mIndicatorsFlashTimer > 0)
		{
			if (mIndicatorsOpacity < 1.0f)
				mIndicatorsOpacity = std::min(1.0f, mIndicatorsOpacity + 0.05f);
		}
		else if (mIndicatorsFlashTimer == 0 && mIndicatorsOpacity > 0.0f)
			mIndicatorsOpacity = std::max(0.0f, mIndicatorsOpacity - 0.02f);
	}

	MarkDirty();
}

/////////////// Drawing ///////////////

void ScrollWidget::Draw(Graphics *g)
{
	super::Draw(g);
	if (mBackgroundImage)
		g->DrawImage(mBackgroundImage, 0, 0);
	else if (mFillBackground)
	{
		g->SetColor(GetColor(COLOR_BACKGROUND));
		g->FillRect(0, 0, mWidth, mHeight);
	}
}

void ScrollWidget::DrawProxyWidget(Graphics *g, ProxyWidget *proxyWidget)
{
	Color color(255, 255, 255, (int)(255.0f * mIndicatorsOpacity));
	if (mIndicatorsBackgroundImage && color.mAlpha)
	{
		int width = mIndicatorsImage->GetWidth();
		int height = mIndicatorsImage->GetHeight();
		Insets& insets = mIndicatorsInsets;
		g->SetColor(color);
		g->SetColorizeImages(true);
		if (mScrollPractical & SCROLL_HORIZONTAL)
		{
			int num2 = mWidth - insets.mLeft - insets.mRight - ((mScrollMode & SCROLL_VERTICAL) ? width : 0);
			int num3 = (int)(float)num2;
			int num4 = num2 - num3;
			float num5 = std::min(0, mWidth - mClient->mWidth - mScrollInsets.mRight);
			float num6 = mScrollInsets.mLeft;
			float num7 = 1.0f - (mScrollOffset.mX - num5) / (num6 - num5);
			int num8 = (int)(num4 * num7);
			int num9 = num8 + num3;
			num8 = std::min(std::max(0, num8), num2 - width);
			num9 = std::min(std::max(width, num9), num2);
			Rect destRect;
			destRect.mX = insets.mLeft + num8;
			destRect.mY = mHeight - insets.mBottom - height;
			destRect.mWidth = num9 - num8;
			destRect.mHeight = height;
			DrawHorizontalStretchableImage(g, mIndicatorsBackgroundImage, destRect);
		}
		if (mScrollPractical & SCROLL_VERTICAL)
		{
			int num2 = mHeight - insets.mTop - insets.mBottom - ((mScrollMode & SCROLL_HORIZONTAL) ? height : 0);
			int num3 = (int)(float)num2;
			int num4 = num2 - num3;
			float num5 = std::min(0, mHeight - mClient->mHeight - mScrollInsets.mBottom);
			float num6 = mScrollInsets.mTop;
			float num7 = 1.0f - (mScrollOffset.mY - num5) / (num6 - num5);
			int num8 = (int)(num4 * num7);
			int num9 = num8 + num3;
			num8 = std::min(std::max(0, num8), num2 - height);
			num9 = std::min(std::max(height, num9), num2);
			Rect destRect;
			destRect.mX = mWidth - insets.mRight - width;
			destRect.mY = insets.mTop + num8;
			destRect.mWidth = width;
			destRect.mHeight = num9 - num8;
			DrawVerticalStretchableImage(g, mIndicatorsBackgroundImage, destRect);
		}
	}
	if (mIndicatorsImage && color.mAlpha)
	{
		int width = mIndicatorsImage->GetWidth();
		int height = mIndicatorsImage->GetHeight();
		Insets& insets = mIndicatorsInsets;
		g->SetColor(color);
		g->SetColorizeImages(true);
		if (mScrollPractical & SCROLL_HORIZONTAL)
		{
			float num = (float)mWidth / (float)mClient->Width();
			int num2 = mWidth - insets.mLeft - insets.mRight - ((mScrollMode & SCROLL_VERTICAL) ? width : 0);
			int num3 = (int)((float)num2 * num);
			int num4 = num2 - num3;
			float num5 = std::min(0, mWidth - mClient->mWidth - mScrollInsets.mRight);
			float num6 = mScrollInsets.mLeft;
			float num7 = 1.0f - (mScrollOffset.mX - num5) / (num6 - num5);
			int num8 = (int)(num4 * num7);
			int num9 = num8 + num3;
			num8 = std::min(std::max(0, num8), num2 - width);
			num9 = std::min(std::max(width, num9), num2);
			Rect destRect;
			destRect.mX = insets.mLeft + num8;
			destRect.mY = mHeight - insets.mBottom - height;
			destRect.mWidth = num9 - num8;
			destRect.mHeight = height;
			DrawHorizontalStretchableImage(g, mIndicatorsImage, destRect);
		}
		if (mScrollPractical & SCROLL_VERTICAL)
		{
			float num = (float)mHeight / (float)mClient->Height();
			int num2 = mHeight - insets.mTop - insets.mBottom - ((mScrollMode & SCROLL_HORIZONTAL) ? height : 0);
			int num3 = (int)((float)num2 * num);
			int num4 = num2 - num3;
			float num5 = std::min(0, mHeight - mClient->mHeight - mScrollInsets.mBottom);
			float num6 = mScrollInsets.mTop;
			float num7 = 1.0f - (mScrollOffset.mY - num5) / (num6 - num5);
			int num8 = (int)(num4 * num7);
			int num9 = num8 + num3;
			num8 = std::min(std::max(0, num8), num2 - height);
			num9 = std::min(std::max(height, num9), num2);
			Rect destRect;
			destRect.mX = mWidth - insets.mRight - width;
			destRect.mY = insets.mTop + num8;
			destRect.mWidth = width;
			destRect.mHeight = num9 - num8;
			DrawVerticalStretchableImage(g, mIndicatorsImage, destRect);
		}
	}
	if (mDrawOverlays)
	{
		g->SetColorizeImages(false);
		Overlays::iterator it;
		for (it = mOverlays.begin(); it != mOverlays.end(); ++it)
			g->DrawImage(it->image, it->offset.mX, it->offset.mY);
	}
}

/////////////// Touch ///////////////

void ScrollWidget::SnapToPage()
{
	FPoint center;
	center.mX = mScrollInsets.mLeft + mPageSize.mX * 0.5f;
	center.mY = mScrollInsets.mTop + mPageSize.mY * 0.5f;
	FPoint rel(center - mScrollOffset);
	int hpage = (int)floorf(rel.mX / mPageSize.mX);
	int vpage = (int)floorf(rel.mY / mPageSize.mY);
	hpage = std::max(0, std::min(hpage, mPageCountHorizontal - 1));
	vpage = std::max(0, std::min(vpage, mPageCountVertical - 1));
	FPoint target;
	target.mX = mScrollInsets.mLeft - hpage * mPageSize.mX;
	target.mY = mScrollInsets.mTop - vpage * mPageSize.mY;
	if (mScrollVelocity.mX > mThresholdScale * 60.0f && target.mX < mScrollOffset.mX)
		hpage--;
	else if (mScrollVelocity.mX < -mThresholdScale * 60.0f && target.mX > mScrollOffset.mX)
		hpage++;
	if (mThresholdScale * 60.0f < mScrollVelocity.mY && target.mY < mScrollOffset.mY)
		vpage--;
	else if (mScrollVelocity.mY < -mThresholdScale * 60.0f && target.mY > mScrollOffset.mY)
		vpage++;
	SetPage(hpage, vpage, true);
}

void ScrollWidget::CircleTouchMotion(FPoint delta)
{
	if (mCircleScroll)
	{
		float margin = (mCircleAdditionWidth * 3) / 10;
		if (mScrollOffset.mX < margin + mScrollMin.mX && delta.mX < 0.0f)
		{
			mScrollOffset.mX = (float)mCircleAdditionWidth + mScrollOffset.mX;
			mScrollOffsetReference = FPoint(mCircleAdditionWidth + mScrollOffsetReference.mX, mScrollOffsetReference.mY);
		}
		else if (mScrollOffset.mX > mScrollMax.mX - margin && delta.mX > 0.0f)
		{
			mScrollOffset.mX = mScrollOffset.mX - mCircleAdditionWidth;
			mScrollOffsetReference = FPoint(mScrollOffsetReference.mX - mCircleAdditionWidth, mScrollOffsetReference.mY);
		}
	}
}

void ScrollWidget::TouchesCanceled()
{
	if (mClient && mClientLastDown && !mScrollTracking)
	{
		mClientLastDown->TouchesCanceled();
		mClientLastDown->mIsDown = false;
		mClientLastDown = NULL;
	}
	if (mScrollTracking)
		mScrollSnapper->DoSnap(this);
	mScrollTracking = false;
	mScrollTouchID = 0;
	MarkDirty();
}

void ScrollWidget::TouchBegan(const Touch &touch)
{
	if (mClient && mScrollTouchID == 0)
	{
		mScrollVelocity = FPoint(0.0f, 0.0f);
		mWasPreviouslyScrollingToTarget = false;
		if (mSeekScrollTarget)
		{
			mWasPreviouslyScrollingToTarget = true;
			if (mListener)
				mListener->ScrollTargetInterrupted(this);
			if (mPagingEnabled && mPageControl)
				mPageControl->SetCurrentPage(mCurrentPageHorizontal);
		}
		mScrollTouchReference = FPoint(touch.location.mX, touch.location.mY);
		mScrollOffset = mScrollOffsetReference = FPoint(mClient->mX, mClient->mY);
		mScrollTouchID = touch.ident;
		mScrollTracking = false;
		mSeekScrollTarget = false;
		mScrollForcePassThrough = false;
		mScrollLastTimestamp = touch.timestamp;
		Touch transformedTouch;
		mClientLastDown = GetClientWidgetAt(touch, transformedTouch);
		if (mClientLastDown->WantsFocus())
			mWidgetManager->SetFocus(mClientLastDown);
		mClientLastDown->mIsDown = true;
		mClientLastDown->mIsOver = true;
		mClientLastDown->TouchBegan(transformedTouch);
		if (mCheckClientWidget)
			mClientWidgetChecked = false;
	}
	MarkDirty();
}

void ScrollWidget::TouchEnded(const Touch &touch)
{
	if (mScrollTouchID == (int32)touch.ident)
	{
		if (mScrollTracking)
		{
			TouchMotion(touch);
			mScrollTracking = false;
			mWasPreviouslyScrollingToTarget = false;
			mScrollSnapper->DoSnap(this);
			if (mPagingEnabled)
				SnapToPage();
		}
		else if (mClientLastDown)
		{
			Point delta(GetAbsPos() - mClientLastDown->GetAbsPos());
			Point touchPoint(touch.location.mX, touch.location.mY);
			Point location(touchPoint + delta);
			Touch transformedTouch(touch);
			transformedTouch.location.mX += delta.mX;
			transformedTouch.location.mY += delta.mY;
			transformedTouch.previousLocation.mX += delta.mX;
			transformedTouch.previousLocation.mY += delta.mY;
			mClientLastDown->TouchEnded(transformedTouch);
			mClientLastDown->mIsDown = false;
			mClientLastDown = NULL;
		}
		if (mWasPreviouslyScrollingToTarget)
		{
			mWasPreviouslyScrollingToTarget = false;
			mScrollSnapper->DoSnap(this);
		}
		mScrollTouchID = 0;
		if (mListener)
			mListener->ScrollTouchEnd(touch);
		MarkDirty();
	}
}

void ScrollWidget::CheckClientWidget()
{
	for (WidgetList::iterator it = mClient->mWidgets.begin(); it != mClient->mWidgets.end(); ++it)
	{
		Widget *widget = *it;
		if (widget)
		{
			bool visible = widget->mVisible;
			int x = widget->mX + mClient->mX;
			if ((double)(x + widget->mWidth) + (double)mWidth * 0.5 < 0.0 || (double)x > (double)mWidth * 1.5)
			{
				if (visible)
					widget->SetVisible(false);
			}
			else if (!visible)
				widget->SetVisible(true);
		}
	}
}

///////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(ScrollWidget);

void ScrollWidget::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(ScrollWidget);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;
	REFLECTION_CLASSBUILDER_END(ScrollWidget);
}
void ScrollWidget::TouchMoved(const Touch &touch)
{
	if (mScrollTouchID != (int32)touch.ident)
		return;

	FPoint delta(FPoint(touch.location.mX, touch.location.mY) - mScrollTouchReference);
	if (mClient && !mScrollForcePassThrough)
	{
		if (!mScrollTracking && (((mScrollPractical & SCROLL_HORIZONTAL) && fabsf(delta.mX) > mThresholdScale * mScrollDragThreshold.mX) || ((mScrollPractical & SCROLL_VERTICAL) && fabsf(delta.mY) > mThresholdScale * mScrollDragThreshold.mY)))
			mScrollTracking = true;
		if (mScrollTracking && mClientLastDown)
		{
			mClientLastDown->TouchesCanceled();
			mClientLastDown->mIsDown = false;
			mClientLastDown = NULL;
		}
	}
	if (mScrollTracking)
	{
		mScrollSnapper->SelectSnapTarget(this);
		TouchMotion(touch);
		if (mCheckClientWidget)
			CheckClientWidget();
	}
	else if (mClientLastDown)
	{
		Point delta(GetAbsPos() - mClientLastDown->GetAbsPos());
		Point touchPoint(touch.location.mX, touch.location.mY);
		Point location(touchPoint + delta);
		Point clientPoint(location.mX + mClientLastDown->mX, location.mY + mClientLastDown->mY);
		Rect insetRect = mClientLastDown->GetInsetRect();
		bool isOver = insetRect.Contains(clientPoint);
		if (isOver && !mClientLastDown->mIsOver)
		{
			mClientLastDown->mIsOver = true;
			mClientLastDown->MouseEnter();
		}
		else if (!isOver && mClientLastDown->mIsOver)
		{
			mClientLastDown->MouseLeave();
			mClientLastDown->mIsOver = false;
		}
		Touch transformedTouch(touch);
		transformedTouch.location.mX += delta.mX;
		transformedTouch.location.mY += delta.mY;
		transformedTouch.previousLocation.mX += delta.mX;
		transformedTouch.previousLocation.mY += delta.mY;
		mClientLastDown->TouchMoved(transformedTouch);
	}
	MarkDirty();
}

Widget *ScrollWidget::GetClientWidgetAt(const Touch &touch, Touch &o_transformedTouch)
{
	int x = touch.location.mX - mClient->mX;
	int y = touch.location.mY - mClient->mY;
	int widgetX;
	int widgetY;
	int flags = WIDGETFLAGS_ALLOW_MOUSE | mWidgetManager->GetWidgetFlags();
	bool found;
	Widget* widget;

	if (mClientLastDown)
	{
		Point clientPos = mClient->GetAbsPos();
		Point downPos = mClientLastDown->GetAbsPos();
		widget = mClientLastDown;
		widgetX = touch.location.mX + clientPos.mX - downPos.mX;
		widgetY = touch.location.mY + clientPos.mY - downPos.mY;
	}
	else
	{
		mClient->mWidgetFlagsMod.mRemoveFlags &= ~WIDGETFLAGS_ALLOW_MOUSE;
		widget = mClient->GetWidgetAtHelper(x, y, flags, &found, &widgetX, &widgetY);
		mClient->mWidgetFlagsMod.mRemoveFlags |= WIDGETFLAGS_ALLOW_MOUSE;
	}

	if (!widget || widget->mDisabled)
	{
		widgetX = x;
		widgetY = y;
		widget = mClient;
	}

	o_transformedTouch = touch;
	o_transformedTouch.previousLocation.mX += widgetX - touch.location.mX;
	o_transformedTouch.previousLocation.mY += widgetY - touch.location.mY;
	o_transformedTouch.location.mX = widgetX;
	o_transformedTouch.location.mY = widgetY;
	return widget;
}

void ScrollWidget::ScrollRectIntoView(const Rect &rect, bool animated)
{
	if (!mIsDown)
	{
		float right = rect.mX + rect.mWidth;
		float bottom = rect.mY + rect.mHeight;
		float minX = std::max(std::min(0.0f, (float)mScrollMin.mX), (float)-rect.mX);
		float minY = std::max(std::min(0.0f, (float)mScrollMin.mY), (float)-rect.mY);
		float maxX = std::min((float)mScrollMax.mX, mWidth - right);
		float maxY = std::min((float)mScrollMax.mY, mHeight - bottom);
		FPoint offset;
		offset.mX = std::min(maxX, std::max(minX, (float)mScrollOffset.mX));
		offset.mY = std::min(maxY, std::max(minY, (float)mScrollOffset.mY));
		SetScrollOffset(offset, animated);
	}
}

void ScrollWidget::TouchMotion(const Touch &touch)
{
	FPoint delta(FPoint(touch.location.mX, touch.location.mY) - mScrollTouchReference);
	FPoint offset(mScrollOffset);

	if (mScrollPractical & SCROLL_HORIZONTAL)
	{
		offset.mX = mScrollOffsetReference.mX + delta.mX;
		float min = mScrollMin.mX;
		float max = mScrollMax.mX;
		if (offset.mX < min)
		{
			offset.mX = mBounceEnabled ? offset.mX + 0.5f * (min - offset.mX) : min;
			mScrollVelocity.mX = 0.0f;
		}
		else if (offset.mX > max)
		{
			offset.mX = mBounceEnabled ? offset.mX + 0.5f * (max - offset.mX) : max;
			mScrollVelocity.mX = 0.0f;
		}
		else
		{
			double dt = touch.timestamp - mScrollLastTimestamp;
			float dX = offset.mX - mScrollOffset.mX;
			if (dt > 0.0)
			{
				double velocity = dX / dt;
				double blend = std::min(1.0, dt / 0.1f);
				mScrollVelocity.mX = blend * velocity + (1.0 - blend) * mScrollVelocity.mX;
			}
		}
	}

	if (mScrollPractical & SCROLL_VERTICAL)
	{
		offset.mY = mScrollOffsetReference.mY + delta.mY;
		float min = mScrollMin.mY;
		float max = mScrollMax.mY;
		if (offset.mY < min)
		{
			offset.mY = mBounceEnabled ? offset.mY + 0.5f * (min - offset.mY) : min;
			mScrollVelocity.mY = 0.0f;
		}
		else if (offset.mY > max)
		{
			offset.mY = mBounceEnabled ? offset.mY + 0.5f * (max - offset.mY) : max;
			mScrollVelocity.mY = 0.0f;
		}
		else
		{
			float dY = offset.mY - mScrollOffset.mY;
			double dt = touch.timestamp - mScrollLastTimestamp;
			double velocity = dY / dt;
			double blend = std::min(1.0, dt / 0.1f);
			mScrollVelocity.mY = blend * velocity + (1.0 - blend) * mScrollVelocity.mY;
		}
	}

	mScrollOffset = offset;
	mScrollLastTimestamp = touch.timestamp;
	CircleTouchMotion(delta);

	if (mClient)
		mClient->Move((int)mScrollOffset.mX, (int)mScrollOffset.mY);

	if (mListener)
		mListener->ScrollTouchMotion(touch);
}

}

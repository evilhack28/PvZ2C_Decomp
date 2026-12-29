#pragma once

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Widget.h"
#include "SexyAppFramework/Image.h"
#include "SexyAppFramework/Font.h"
#include "SexyAppFramework/ButtonListener.h"
#include "PvZ/TodLib/TodCommon.h"

namespace Sexy
{

class MyButtonWidget : public Widget
{
public:
	enum ButtonJustification {
		BUTTON_LABEL_LEFT	= -1,
		BUTTON_LABEL_CENTER,
		BUTTON_LABEL_RIGHT
	};
	enum
	{
		COLOR_LABEL,
		COLOR_LABEL_HILITE,
		COLOR_DARK_OUTLINE,
		COLOR_LIGHT_OUTLINE,
		COLOR_MEDIUM_OUTLINE,
		COLOR_BKG,
		NUM_COLORS
	};

	int						mId;
	SexyString				mLabel;
	int						mLabelJustify;
	Image*					mButtonImage;
	Image*					mIconImage;
	Image*					mOverImage;
	Image*					mDownImage;
	Image*					mDisabledImage;
	Rect					mNormalRect;
	Rect					mOverRect;
	Rect					mDownRect;
	Rect					mDisabledRect;

	bool					mInverted;
	bool					mBtnNoDraw;
	bool					mFrameNoDraw;
	ButtonListener*			mButtonListener;

	PrimeTypeface*			mPrimeFont;
	Font*					mFont;

	int						mLastPressedBy;

	double					mOverAlpha;
	double					mOverAlphaSpeed;
	double					mOverAlphaFadeInSpeed;

	int						mLabelOffsetX, mLabelOffsetY;

	virtual bool			HaveButtonImage(Image* theImage, const Rect& theRect);
	virtual void			DrawButtonImage(Graphics* g, Image* theImage, const Rect& theRect, int x, int y);

public:
	MyButtonWidget();
	MyButtonWidget(int theId, ButtonListener* theButtonListener);
	virtual ~MyButtonWidget();

	virtual void			SetFont(PrimeTypeface* theFont);
	virtual void			SetFont(Font* theFont);
	virtual bool			IsButtonDown();
	virtual void			AddedToManager(WidgetManager* theWidgetManager);
	virtual void			RemovedFromManager(WidgetManager* theWidgetManager);
	virtual void			SetVisible(bool isVisible);
	virtual void			Draw(Graphics* g);
	virtual void			SetDisabled(bool isDisabled);
	virtual void			MouseEnter();
	virtual void			MouseLeave();
	virtual void			MouseMove(int theX, int theY);
	virtual void			MouseDown(int theX, int theY, int theBtnNum, int theClickCount);
	virtual void			MouseUp(int theX, int theY, int theBtnNum, int theClickCount);
	virtual void			Update();

	void					SetLable(const SexyString& theLabel);

private:
	void					DrawWithPrimeFont(Graphics* g);
	DrawStringJustification	getDrawStringJust() const;
};

}

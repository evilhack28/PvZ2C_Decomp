#pragma once

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Widget.h"
#include "SexyAppFramework/Image.h"

#include "InterfaceHand.h"

class HandWidget : public Sexy::Widget, public InterfaceHand
{
public:
	HandWidget();

	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager);
	virtual void UpdateF(float theFrac);
	virtual void Draw(Sexy::Graphics* g);

	virtual std::pair<double, double> GetHandPosCenter();
	virtual std::pair<double, double> GetHandPosLeftTop();
	virtual std::pair<double, double> GetHandSize();
	virtual void MoveTo(double i_x, double i_y);
	virtual void SetHandVisible(bool i_visible);

	bool GetHandVisiable();
	std::pair<double, double> GetPosition();

private:
	void OnInitialize();
	Sexy::Image* HandImgGet();

	Sexy::Image* m_imgHand;
	double m_x;
	double m_y;
	double m_targetX;
	double m_targetY;
	double m_stepX;
	double m_stepY;
	double m_moveTime;
	float m_maxScale;
	float m_minScale;
	float m_scale;
	float m_scaleTime;
};

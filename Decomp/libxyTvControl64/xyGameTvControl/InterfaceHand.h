#pragma once

#include <utility>

class InterfaceHand
{
public:
	virtual ~InterfaceHand() = default;
	virtual std::pair<double, double> GetHandPosCenter() = 0;
	virtual std::pair<double, double> GetHandPosLeftTop() = 0;
	virtual std::pair<double, double> GetHandSize() = 0;
	virtual void MoveTo(double i_x, double i_y) = 0;
	virtual void SetHandVisible(bool i_visible) = 0;
};

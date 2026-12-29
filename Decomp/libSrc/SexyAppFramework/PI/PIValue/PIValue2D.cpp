//
//  PIValue2D.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/PIEffect.h"

namespace Sexy
{

/////////////// Values ///////////////

FPoint PIValue2D::GetValueAt(float theTime)
{
	if (mLastTime == theTime)
		return mLastPoint;
	mLastTime = theTime;

	if (mValuePoint2DVector.size() == 1)
		return mLastPoint = mValuePoint2DVector[0].mValue;

	if (mBezier.IsInitialized())
	{
		mLastPoint = mBezier.Evaluate(theTime);
		return mLastPoint;
	}

	for (int i = 1; i < (int)mValuePoint2DVector.size(); i++)
	{
		PIValuePoint2D* aP1 = &mValuePoint2DVector[i - 1];
		PIValuePoint2D* aP2 = &mValuePoint2DVector[i];
		if ((theTime >= aP1->mTime && theTime <= aP2->mTime) || i == (int)mValuePoint2DVector.size() - 1)
		{
			mLastPoint = aP1->mValue + (aP2->mValue - aP1->mValue) * std::min(1.0f, (theTime - aP1->mTime) / (aP2->mTime - aP1->mTime));
			return mLastPoint;
		}
	}
	return mLastPoint = FPoint(0, 0);
}

FPoint PIValue2D::GetVelocityAt(float theTime)
{
	if (mLastVelocityTime == theTime)
		return mLastVelocity;
	mLastVelocityTime = theTime;

	if (mValuePoint2DVector.size() < 2)
		return FPoint(0, 0);

	if (mBezier.IsInitialized())
	{
		mLastVelocity = mBezier.Velocity(theTime, false);
		return mLastVelocity;
	}

	for (int i = 1; i < (int)mValuePoint2DVector.size(); i++)
	{
		PIValuePoint2D* aP1 = &mValuePoint2DVector[i - 1];
		PIValuePoint2D* aP2 = &mValuePoint2DVector[i];
		if ((theTime >= aP1->mTime && theTime <= aP2->mTime) || i == (int)mValuePoint2DVector.size() - 1)
		{
			mLastVelocity = aP2->mValue - aP1->mValue;
			return mLastVelocity;
		}
	}
	return mLastVelocity = FPoint(0, 0);
}

}

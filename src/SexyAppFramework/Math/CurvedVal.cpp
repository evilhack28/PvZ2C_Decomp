//
//  CurvedVal.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-30.
//

#include "SexyAppFramework/Common.h"
#include "CurvedVal.h"
#include "SexyAppBase.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

CurvedVal::CurvedVal()
{
	InitVarDefaults();
}

CurvedVal::CurvedVal(const std::string& theData, CurvedVal* theLinkedVal)
{
	InitVarDefaults();
	SetCurve(theData, theLinkedVal);
}

CurvedVal::CurvedVal(const char** theDataP, CurvedVal* theLinkedVal)
{
	InitVarDefaults();
	SetCurve(theDataP, theLinkedVal);
}

CurvedVal::~CurvedVal()
{
}

/////////////// Accessors ///////////////

std::string CurvedVal::GetCurveStr()
{
	return mDataStr;
}

void CurvedVal::SetCurveStr(const std::string& theData)
{
	SetCurve(theData);
}

bool CurvedVal::IsInitialized()
{
	return mRamp != RAMP_NONE;
}

void CurvedVal::SetMode(int theMode)
{
	mMode = theMode;
}

void CurvedVal::SetRamp(int theRamp)
{
	mRamp = theRamp;
}

void CurvedVal::SetOutRange(double theMin, double theMax)
{
	mOutMin = theMin;
	mOutMax = theMax;
}

void CurvedVal::SetInRange(double theMin, double theMax)
{
	mInMin = theMin;
	mInMax = theMax;
}

void CurvedVal::ClearTrigger()
{
	mTriggered = false;
}

void CurvedVal::SetConstant(double theValue)
{
	mTriggered = false;
	mLinkedVal = NULL;
	mRamp = RAMP_LINEAR;
	mInVal = 0;
	mInMax = 0;
	mInMin = 0;
	mOutMax = theValue;
	mOutMin = theValue;
}

/////////////// Curve ///////////////

void CurvedVal::SetCurve(const std::string& theData, CurvedVal* theLinkedVal)
{
	mDataP = NULL;
	mCurDataPStr = NULL;
	if (mAppUpdateCountSrc != NULL)
		mInitAppUpdateCount = *mAppUpdateCountSrc;
	mLinkedVal = theLinkedVal;
	mTriggered = false;
	mRamp = RAMP_CURVEDATA;
	ParseDataString(theData);
	mInVal = mInMin;
}

void CurvedVal::SetCurve(const char** theDataP, CurvedVal* theLinkedVal)
{
	mDataP = theDataP;
	mCurDataPStr = *theDataP;
	if (mAppUpdateCountSrc != NULL)
		mInitAppUpdateCount = *mAppUpdateCountSrc;
	mLinkedVal = theLinkedVal;
	mTriggered = false;
	mRamp = RAMP_CURVEDATA;
	ParseDataString(mCurDataPStr);
	mInVal = mInMin;
}

void CurvedVal::SetCurveMult(const std::string& theData, CurvedVal* theLinkedVal)
{
	double aMult = GetOutVal();
	SetCurve(theData, theLinkedVal);
	mOutMax *= aMult;
}

void CurvedVal::SetCurveMult(const char** theDataP, CurvedVal* theLinkedVal)
{
	double aMult = GetOutVal();
	SetCurve(theDataP, theLinkedVal);
	mOutMax *= aMult;
}

double CurvedVal::GetInValAtUpdate(int theUpdateCount)
{
	return mInMin + theUpdateCount * mIncRate;
}

int CurvedVal::GetLengthInUpdates()
{
	if (mIncRate != 0)
		return (int)ceil((mInMax - mInMin) / mIncRate);
	return -1;
}

double CurvedVal::GetOutVal()
{
	return mCurOutVal = GetOutVal(GetInVal());
}

double CurvedVal::GetOutValDelta()
{
	return GetOutVal() - mPrevOutVal;
}

bool CurvedVal::IncInVal()
{
	if (mIncRate == 0)
		return false;
	return IncInVal(mIncRate);
}

bool CurvedVal::SetInVal(double theVal, bool theRealignAutoInc)
{
	mPrevOutVal = GetOutVal();
	mTriggered = false;
	mPrevInVal = theVal;
	if (mAutoInc && theRealignAutoInc)
		mInitAppUpdateCount -= (int)((theVal - mInVal) * 100.0);
	mInVal = theVal;

	bool aClamped = CheckClamping();
	bool aResult = true;
	if (!aClamped)
	{
		if (!mTriggered)
		{
			mTriggered = true;
			return false;
		}
		aResult = mSingleTrigger;
	}
	return aResult;
}

bool CurvedVal::IncInVal(double theInc)
{
	mPrevOutVal = GetOutVal();
	double aOld = mInVal;
	mPrevInVal = aOld;
	mInVal = theInc + aOld;

	bool aClamped = CheckClamping();
	bool aResult = true;
	if (!aClamped)
	{
		if (!mTriggered)
		{
			mTriggered = true;
			return false;
		}
		aResult = mSingleTrigger;
	}
	return aResult;
}

bool CurvedVal::CheckInThreshold(double theInVal)
{
	double aPrev = mPrevInVal;
	double aCur = mInVal;
	if (mAutoInc)
	{
		aCur = GetInVal();
		aPrev = aCur - mIncRate * 1.5;
	}
	return (theInVal > aPrev) & (theInVal <= aCur);
}

bool CurvedVal::CheckUpdatesFromEndThreshold(int theUpdateCount)
{
	return CheckInThreshold(GetInValAtUpdate(GetLengthInUpdates() - theUpdateCount));
}

bool CurvedVal::HasBeenTriggered()
{
	if (mAutoInc)
		return mTriggered = (GetInVal() == mInMax);
	return mTriggered;
}

bool CurvedVal::IsDoingCurve()
{
	return GetInVal() != mInMax && mRamp != RAMP_NONE;
}

bool CurvedVal::CheckCurveChange()
{
	if (mDataP != NULL && *mDataP != mCurDataPStr)
	{
		mCurDataPStr = *mDataP;
		ParseDataString(mCurDataPStr);
		return true;
	}
	return false;
}

/////////////// Intercept ///////////////

void CurvedVal::Intercept(const char** theDataP, CurvedVal* theInterceptCv, double theCheckInIncrPct, bool theStopAtLocalMin)
{
	double aCurOutVal = theInterceptCv == NULL ? *this : *theInterceptCv;
	SetCurve(theDataP);
	SetInVal(FindClosestInToOutVal(aCurOutVal, theCheckInIncrPct, 0.0, 1.0, theStopAtLocalMin), true);
}

void CurvedVal::Intercept(const std::string& theData, CurvedVal* theInterceptCv, double theCheckInIncrPct, bool theStopAtLocalMin)
{
	double aCurOutVal = theInterceptCv == NULL ? *this : *theInterceptCv;
	SetCurve(theData);
	SetInVal(FindClosestInToOutVal(aCurOutVal, theCheckInIncrPct, 0.0, 1.0, theStopAtLocalMin), true);
}

double CurvedVal::FindClosestInToOutVal(double theTargetOutVal, double theCheckInIncrPct, double theCheckInRangeMinPct, double theCheckInRangeMaxPct, bool theStopAtLocalMin)
{
	double aDelta = mInMax - mInMin;
	double aToVal = mInMin + theCheckInRangeMaxPct * aDelta;
	double aBestOutVal = 0;
	double aBestInVal = -1.0;
	for (double aCheckInVal = mInMin + theCheckInRangeMinPct * aDelta; aCheckInVal <= aToVal; aCheckInVal += theCheckInIncrPct * aDelta)
	{
		double aCurDelta = abs(theTargetOutVal - GetOutVal(aCheckInVal));
		if (aBestInVal < 0.0 || aCurDelta < aBestOutVal)
		{
			aBestOutVal = aCurDelta;
			aBestInVal = aCheckInVal;
		}
		else if (theStopAtLocalMin)
			return aBestInVal;
	}
	return aBestInVal;
}

bool CurvedVal::CheckClamping()
{
	CheckCurveChange();
	if (mMode == MODE_CLAMP)
	{
		if (mInVal < mInMin)
		{
			mInVal = mInMin;
			return false;
		}
		if (mInVal > mInMax)
		{
			mInVal = mInMax;
			return false;
		}
	}
	else if ((mMode == MODE_REPEAT) || (mMode == MODE_PING_PONG))
	{
		double aRangeSpan = mInMax - mInMin;
		if (mInVal > mInMax || mInVal < mInMin)
			mInVal = mInMin + fmod(mInVal - mInMin + aRangeSpan, aRangeSpan);
	}
	return true;
}

void CurvedVal::InitVarDefaults()
{
	mMode = MODE_CLAMP;
	mRamp = RAMP_NONE;
	mCurveCacheRecord = NULL;
	mSingleTrigger = false;
	mNoClip = false;
	mOutputSync = false;
	mTriggered = false;
	mIsHermite = false;
	mAutoInc = false;
	mInitAppUpdateCount = 0;
	mAppUpdateCountSrc = gSexyAppBase ? &gSexyAppBase->mUpdateCount : 0;
	mOutMin = 0.0;
	mOutMax = 1.0;
	mInMin = 0.0;
	mInMax = 1.0;
	mLinkedVal = NULL;
	mCurOutVal = 0.0;
	mInVal = 0.0;
	mPrevInVal = 0.0;
	mIncRate = 0;
	mPrevOutVal = 0;
	mDataP = NULL;
	mCurDataPStr = NULL;
}

double CurvedVal::GetInVal()
{
	double anInVal = mInVal;
	if (mLinkedVal != NULL)
	{
		if (mLinkedVal->mOutputSync)
			anInVal = mLinkedVal->GetOutVal();
		else
			anInVal = mLinkedVal->GetInVal();
	}
	else if (mAutoInc)
	{
		if (mAppUpdateCountSrc != NULL)
			anInVal = mInMin + (*mAppUpdateCountSrc - mInitAppUpdateCount) * mIncRate;
		if (mMode == MODE_REPEAT || mMode == MODE_PING_PONG)
			anInVal = fmod(anInVal - mInMin, mInMax - mInMin) + mInMin;
		else
			anInVal = std::min(anInVal, mInMax);
	}
	if (mMode == MODE_PING_PONG)
	{
		double aCheckInVal = (float)((anInVal - mInMin) / (mInMax - mInMin));
		if (aCheckInVal > 0.5)
			return mInMin + (1.0 - aCheckInVal) * 2 * (mInMax - mInMin);
		else
			return mInMin + aCheckInVal * 2 * (mInMax - mInMin);
	}
	else
		return anInVal;
}

// GetOutVal(double) draft, 150/269 with SEXYMATH_PI; game uses 3.14159 literal

}

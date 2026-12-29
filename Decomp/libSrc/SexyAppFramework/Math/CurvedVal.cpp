//
//  CurvedVal.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-30.
//

#include "SexyAppFramework/Common.h"
#include "CurvedVal.h"
#include "SexyAppBase.h"
#include "BSpline.h"

namespace Sexy
{

static float CVCharToFloat(char theChar)
{
    if (theChar >= '\\')
        theChar--;
    return (float)((theChar - '#') / 90.0);
}

static int CVCharToInt(char theChar)
{
    if (theChar >= '\\')
        theChar--;
    return theChar - '#';
}

static float CVStrToAngle(const std::string& theStr)
{
    int aAngleInt = 0;
    aAngleInt += CVCharToInt(theStr[0]);
    aAngleInt *= 90;
    aAngleInt += CVCharToInt(theStr[1]);
    aAngleInt *= 90;
    aAngleInt += CVCharToInt(theStr[2]);
    return (float)(aAngleInt * 360.0 / (90.0 * 90.0 * 90.0));
}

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

double CurvedVal::GetOutVal(double theInVal)
{
	double anAngle;
	switch (mRamp)
	{
	case RAMP_NONE:
	case RAMP_LINEAR:
		if (mMode == MODE_PING_PONG)
		{
			if (theInVal - mInMin <= (mInMax - mInMin) / 2.0)
				return mOutMin + (theInVal - mInMin) / (mInMax - mInMin) * (mOutMax - mOutMin) * 2.0;
			else
				return mOutMin + (1.0 - (theInVal - mInMin) / (mInMax - mInMin)) * (mOutMax - mOutMin) * 2.0;
		}
		else
		{
			if (mInMin == mInMax)
				return mOutMin;
			else
				return mOutMin + (theInVal - mInMin) / (mInMax - mInMin) * (mOutMax - mOutMin);
		}
	case RAMP_SLOW_TO_FAST:
		anAngle = (theInVal - mInMin) / (mInMax - mInMin) * 3.14159 / 2.0;
		if (mMode == MODE_PING_PONG)
			anAngle *= 2.0;
		if (anAngle > 3.14159 / 2.0)
			anAngle = 3.14159 - anAngle;
		return mOutMin + (1.0 - cos(anAngle)) * (mOutMax - mOutMin);
	case RAMP_FAST_TO_SLOW:
		anAngle = (theInVal - mInMin) / (mInMax - mInMin) * 3.14159 / 2.0;
		if (mMode == MODE_PING_PONG)
			anAngle *= 2.0;
		return mOutMin + sinf(anAngle) * (mOutMax - mOutMin);
	case RAMP_SLOW_FAST_SLOW:
		anAngle = (theInVal - mInMin) / (mInMax - mInMin) * 3.14159;
		if (mMode == MODE_PING_PONG)
			anAngle *= 2.0;
		return mOutMin + (1.0 - cos(anAngle)) / 2.0 * (mOutMax - mOutMin);
	case RAMP_FAST_SLOW_FAST:
		anAngle = (theInVal - mInMin) / (mInMax - mInMin) * 3.14159;
		if (mMode == MODE_PING_PONG)
			anAngle *= 2.0;
		if (anAngle > 3.14159)
			anAngle = 3.14159 * 2 - anAngle;
		if (anAngle < 3.14159 / 2.0)
			return mOutMin + sinf(anAngle) / 2.0 * (mOutMax - mOutMin);
		else
			return mOutMin + (2.0 - sinf(anAngle)) / 2.0 * (mOutMax - mOutMin);
	case RAMP_CURVEDATA:
	{
		CheckCurveChange();

		if (mCurveCacheRecord == NULL)
			return 0;

		if (mInMax - mInMin == 0)
			return 0;

		float aCheckInVal = std::min((float)((theInVal - mInMin) / (mInMax - mInMin)), 1.0f);
		if (mMode == MODE_PING_PONG)
		{
			if (aCheckInVal > 0.5f)
				aCheckInVal = (1.0f - aCheckInVal) * 2.0f;
			else
				aCheckInVal *= 2.0f;
		}

		if (mIsHermite)
		{
			double anOutVal = mOutMin + mCurveCacheRecord->mHermiteCurve.Evaluate(aCheckInVal) * (mOutMax - mOutMin);
			if (!mNoClip)
			{
				if (mOutMin < mOutMax)
					anOutVal = std::min(std::max(anOutVal, mOutMin), mOutMax);
				else
					anOutVal = std::max(std::min(anOutVal, mOutMin), mOutMax);
			}
			return anOutVal;
		}

		float aGX = aCheckInVal * (CV_NUM_SPLINE_POINTS - 1);
		int aLeft = (int)aGX;
		if (aLeft == CV_NUM_SPLINE_POINTS - 1)
			return mOutMin + mCurveCacheRecord->mTable[aLeft] * (mOutMax - mOutMin);

		float aFrac = aGX - aLeft;
		return mOutMin + (mCurveCacheRecord->mTable[aLeft] * (1.0f - aFrac) + mCurveCacheRecord->mTable[aLeft + 1] * aFrac) * (mOutMax - mOutMin);
	}
	default:
		return mOutMin;
	}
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

void CurvedVal::GenerateTable(DataPointVector* theDataPointVector, float* theBuffer, int theSize)
{
    BSpline aSpline;
    for (int i = 0; i < (int)theDataPointVector->size(); i++)
    {
        DataPoint* aPoint = &(*theDataPointVector)[i];
        aSpline.AddPoint(aPoint->mX, aPoint->mY);
    }
    aSpline.CalculateSpline();

    bool first = true;
    int aLastGX = 0;
    float aLastY;
    for (int i = 1; i < (int)theDataPointVector->size(); i++)
    {
        DataPoint* aPrevPoint = &(*theDataPointVector)[i - 1];
        DataPoint* aPoint = &(*theDataPointVector)[i];
        int aStartX = (int)((theSize - 1) * aPrevPoint->mX + 0.5);
        int anEndX = (int)((theSize - 1) * aPoint->mX + 0.5);
        for (int aCheckX = aStartX; aCheckX <= anEndX; ++aCheckX)
        {
            float aT = (float)(i - 1) + (float)(aCheckX - aStartX) / (float)(anEndX - aStartX);
            float aSY = aSpline.GetYPoint(aT);
            float aSX = aSpline.GetXPoint(aT);
            int aGX = (int)((theSize - 1) * aSX + 0.5);
            if (aGX >= aLastGX && aGX <= anEndX)
            {
                if (!first)
                {
                    if (aGX > aLastGX + 1)
                    {
                        for (int j = aLastGX; j <= aGX; j++)
                        {
                            float aDist = (float)(j - aLastGX) / (float)(aGX - aLastGX);
                            float aVal = aDist * aSY + (1 - aDist) * aLastY;
                            if (!mNoClip)
                                aVal = std::min(std::max(aVal, 0.0f), 1.0f);
                            theBuffer[j] = aVal;
                        }
                    }
                    else
                    {
                        float aVal = aSY;
                        if (!mNoClip)
                            aVal = std::min(std::max(aVal, 0.0f), 1.0f);
                        theBuffer[aGX] = aVal;
                    }
                }
                aLastGX = aGX;
                aLastY = aSY;
                first = false;
            }
        }
    }

    for (int i = 0; i < (int)theDataPointVector->size(); i++)
    {
        DataPoint* aPoint = &(*theDataPointVector)[i];
        theBuffer[(int)((theSize - 1) * aPoint->mX + 0.5)] = aPoint->mY;
    }
}

void CurvedVal::ParseDataString(const std::string& theString)
{
    mDataStr = theString;
    mIncRate = 0.0;
    mOutMin = 0.0;
    mOutMax = 1.0;
    mSingleTrigger = false;
    mNoClip = false;
    mOutputSync = false;
    mIsHermite = false;
    mAutoInc = false;

    int anIdx = 0;
    int aVersion = 0;
    if (theString[0] >= 'a' && theString[0] <= 'b')
        aVersion = theString[0] - 'a';
    anIdx++;

    if (aVersion >= 1)
    {
        int aFlags = CVCharToInt(theString[anIdx++]);
        mNoClip = (aFlags & DFLAG_NOCLIP) != 0;
        mSingleTrigger = (aFlags & DFLAG_SINGLETRIGGER) != 0;
        mOutputSync = (aFlags & DFLAG_OUTPUTSYNC) != 0;
        mIsHermite = (aFlags & DFLAG_HERMITE) != 0;
        mAutoInc = (aFlags & DFLAG_AUTOINC) != 0;
    }

    int aCommaPos = theString.find(',', anIdx);
    if (aCommaPos == -1)
    {
        mIsHermite = true;
        return;
    }

    double aVal = 0.0;
    StringToDouble(theString.substr(anIdx, aCommaPos - anIdx), &aVal);
    mOutMin = (float)aVal;
    anIdx = aCommaPos + 1;
    aCommaPos = theString.find(',', anIdx);
    if (aCommaPos == -1)
        return;

    aVal = 0.0;
    StringToDouble(theString.substr(anIdx, aCommaPos - anIdx), &aVal);
    mOutMax = (float)aVal;
    anIdx = aCommaPos + 1;
    aCommaPos = theString.find(',', anIdx);
    if (aCommaPos == -1)
        return;

    aVal = 0.0;
    StringToDouble(theString.substr(anIdx, aCommaPos - anIdx), &aVal);
    mIncRate = (float)aVal;
    anIdx = aCommaPos + 1;

    if (aVersion >= 1)
    {
        aCommaPos = theString.find(',', anIdx);
        if (aCommaPos == -1)
            return;

        aVal = 0.0;
        StringToDouble(theString.substr(anIdx, aCommaPos - anIdx), &aVal);
        mInMax = (float)aVal;
        anIdx = aCommaPos + 1;
    }

    std::string aCurveString = theString.substr(anIdx);
    CurveCacheMap::iterator anItr = mCurveCacheMap.find(aCurveString);
    if (anItr == mCurveCacheMap.end())
    {
        anItr = mCurveCacheMap.insert(CurveCacheMap::value_type(aCurveString, CurveCacheRecord())).first;
        mCurveCacheRecord = &anItr->second;

        DataPointVector aDataPointVector;
        float aCurTime = 0;
        while (anIdx < (int)theString.length())
        {
            char aChar = theString[anIdx++];
            DataPoint aDataPoint;
            aDataPoint.mX = aCurTime;
            aDataPoint.mY = CVCharToFloat(aChar);
            if (mIsHermite)
            {
                aDataPoint.mAngleDeg = CVStrToAngle(theString.substr(anIdx, 3));
                anIdx += 3;
            }
            else
                aDataPoint.mAngleDeg = 0;
            aDataPointVector.push_back(aDataPoint);

            while (anIdx < (int)theString.length())
            {
                aChar = theString[anIdx++];
                if (aChar == ' ')
                {
                    aCurTime += 0.1f;
                    continue;
                }
                aCurTime = std::min(aCurTime + CVCharToFloat(aChar) * 0.1f, 1.0f);
                break;
            }
        }

        GenerateTable(&aDataPointVector, mCurveCacheRecord->mTable, CV_NUM_SPLINE_POINTS);
        mCurveCacheRecord->mDataStr = theString;
        mCurveCacheRecord->mHermiteCurve.mPoints.clear();
        for (int i = 0; i < (int)aDataPointVector.size(); i++)
        {
            DataPoint* aPoint = &aDataPointVector[i];
            float aSlope = tanf(SexyMath::DegToRad(aPoint->mAngleDeg));
            mCurveCacheRecord->mHermiteCurve.mPoints.push_back(SexyMathHermite::SPoint(aPoint->mX, aPoint->mY, aSlope));
        }
        mCurveCacheRecord->mHermiteCurve.Rebuild();
    }
    else
        mCurveCacheRecord = &anItr->second;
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

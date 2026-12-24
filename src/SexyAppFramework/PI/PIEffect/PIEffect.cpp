//
//  PIEffect.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-29.
//

#include "SexyAppFramework/Common.h"

#include "PIEffect.h"
#include "ReflectionBuilder.h"
#include "ResourceManager.h"
#include "SexyCache.h"
#include "SexyAppBase.h"
#include "AutoCrit.h"
#include "Endian.h"
#include "DeviceImage.h"
#include "ImageLib/ImageLib.h"
#include "Crypt/md5.h"

/////////////// Lifecycle ///////////////

PIEffect::PIEffect()
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mPIEffectSet.insert(this);
	}
	mLoaded = false;
	mFileIdx = 0;
	mWriteFP = NULL;
	mAutoPadImages = true;
	mUpdateCnt = 0;
	mFrameNum = 0;
	mCurNumParticles = 0;
	mCurNumEmitters = 0;
	mLastDrawnPixelCount = 0;
	mFirstFrameNum = 0;
	mLastFrameNum = 0;
	mWantsSRand = true;
	mAnimSpeed = 1.0f;
	mColor = Color::White;
	mDebug = false;
	mClip = false;
	mDrawBlockers = true;
	mEmitAfterTimeline = false;
	mDrawTransform.LoadIdentity();
	mEmitterTransform.LoadIdentity();
	mReadBuffer = NULL;
	mReadBufferLen = 0;
	mFrameTime = gSexyAppBase->mFrameTime;
	if (mFrameTime < 10.0f)
		mFrameTime *= 2;
	mDef = new PIEffectDef();
}

PIEffect::PIEffect(const PIEffect& rhs) :
	mFileChecksum(rhs.mFileChecksum),
	mVersion(rhs.mVersion),
	mSrcFileName(rhs.mSrcFileName),
	mStartupState(rhs.mStartupState),
	mNotes(rhs.mNotes),
	mWidth(rhs.mWidth),
	mHeight(rhs.mHeight),
	mBkgColor(rhs.mBkgColor),
	mFramerate(rhs.mFramerate),
	mFirstFrameNum(rhs.mFirstFrameNum),
	mLastFrameNum(rhs.mLastFrameNum),
	mNotesParams(rhs.mNotesParams),
	mError(rhs.mError),
	mLoaded(rhs.mLoaded),
	mAnimSpeed(rhs.mAnimSpeed),
	mColor(rhs.mColor),
	mDebug(rhs.mDebug),
	mClip(rhs.mClip),
	mDrawBlockers(rhs.mDrawBlockers),
	mEmitAfterTimeline(rhs.mEmitAfterTimeline),
	mRandSeeds(rhs.mRandSeeds),
	mWantsSRand(rhs.mWantsSRand),
	mDrawTransform(rhs.mDrawTransform),
	mEmitterTransform(rhs.mEmitterTransform),
	mFrameTime(rhs.mFrameTime)
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mPIEffectSet.insert(this);
	}
	mFileIdx = 0;
	mWriteFP = NULL;
	mFrameNum = 0;
	mUpdateCnt = 0;
	mIsNewFrame = false;
	mHasEmitterTransform = false;
	mHasDrawTransform = false;
	mDrawTransformSimple = false;
	mCurNumParticles = 0;
	mCurNumEmitters = 0;
	mLastDrawnPixelCount = 0;
	mDef = rhs.mDef;
	mDef->mRefCount++;
	mLayerVector.resize(mDef->mLayerDefVector.size());
	for (int aLayerIdx = 0; aLayerIdx < (int)mLayerVector.size(); aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		aLayer->mLayerDef = aLayerDef;
		aLayer->mEmitterInstanceVector.resize(aLayerDef->mEmitterInstanceDefVector.size());
		for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayerDef->mEmitterInstanceDefVector.size(); anEmitterIdx++)
		{
			const PIEmitterInstance* aRHSEmitterInstance = &rhs.mLayerVector[aLayerIdx].mEmitterInstanceVector[anEmitterIdx];
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
			PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];
			PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
			anEmitterInstance->mEmitterInstanceDef = anEmitterInstanceDef;
			anEmitterInstance->mTintColor = aRHSEmitterInstance->mTintColor;
			anEmitterInstance->mParticleDefInstanceVector.resize(anEmitter->mParticleDefVector.size());
			anEmitterInstance->mSuperEmitterParticleDefInstanceVector.resize(aRHSEmitterInstance->mSuperEmitterParticleDefInstanceVector.size());
		}
	}
	mReadBuffer = NULL;
	mReadBufferLen = 0;
	DetermineGroupFlags();
	ResetAnim();
}

PIEffect::~PIEffect()
{
	{
		AutoCrit aCrit(gSexyAppBase->mCritSect);
		gSexyAppBase->mPIEffectSet.erase(gSexyAppBase->mPIEffectSet.find(this));
	}
	ResetAnim();
	Deref();
}

/////////////// Accessors ///////////////

void PIEffect::SetImageOpts(DeviceImage* theImage)
{
}

float PIEffect::GetRandFloat()
{
	return (mRand.Next() % 20000000) * 0.0000001f - 1.0f;
}

float PIEffect::GetRandFloatU()
{
	return (mRand.Next() % 10000000) * 0.0000001f;
}

float PIEffect::GetRandSign()
{
	float aSign = 1.0f;
	if (mRand.Next() % 2)
		aSign = -1.0f;
	return aSign;
}

float PIEffect::GetVariationScalar()
{
	float aRand = GetRandFloat();
	return GetRandFloat() * aRand;
}

float PIEffect::GetVariationScalarU()
{
	float aRand = GetRandFloatU();
	return GetRandFloatU() * aRand;
}

PILayer* PIEffect::GetLayer(int theIdx)
{
	if (theIdx < (int)mDef->mLayerDefVector.size())
		return &mLayerVector[theIdx];
	return NULL;
}

ImagePtr PIEffect::GetImage(const std::string& theName, const std::string& theFilename)
{
	RtMixedPtr<Image> anImage;
	gSexyAppBase->mResourceManager->GetImage(anImage, GetPathFrom(theFilename, GetFileDir(mSrcFileName, true)));
	return anImage;
}

std::string PIEffect::GetNotesParam(const std::string& theName, const std::string& theDefault)
{
	StringToStringMap::iterator anItr = mNotesParams.find(Upper(theName));
	if (anItr == mNotesParams.end())
		return theDefault;
	return (*anItr).second;
}

bool PIEffect::SetCacheUpToDate()
{
	return gSexyCache.SetUpToDate(GetAppFullPath(mSrcFileName), "PIEffect0");
}

bool PIEffect::HasTimelineExpired()
{
	return mFrameNum >= mLastFrameNum;
}

/////////////// Logic ///////////////

static int sParticleDefCount;

static void* GetData(PIEffect* theEffect, void* thePtr, int theSize)
{
	uchar* aPtr = (uchar*)thePtr;
	for (int i = 0; i < theSize; i++)
	{
		if (theEffect->mChecksumPos == PI_BUFSIZE)
		{
			theEffect->mChecksumPos = 0;
			int aCount = std::min(PI_BUFSIZE, (int)theEffect->mReadBufferLen - theEffect->mBufPos) / 4;
			for (int j = 0; j < aCount; j++)
				theEffect->mFileChecksum += j ^ ((ulong*)(theEffect->mReadBufferDataPtr + theEffect->mBufPos))[j];
		}
		aPtr[i] = theEffect->mReadBufferDataPtr[theEffect->mBufPos++];
		theEffect->mChecksumPos++;
	}
	return thePtr;
}

static void GetBestStripSize(int theCount, int theCelWidth, int theCelHeight, int& theNumCols, int& theNumRows)
{
	float aBestRatio = 100.0f;
	theNumCols = theCount;
	theNumRows = 1;
	for (int aCheckRows = 1; aCheckRows <= theCount; aCheckRows++)
	{
		int aCheckCols = theCount / aCheckRows;
		if (aCheckCols * aCheckRows == theCount)
		{
			float aRatioH = (float)(theCelWidth * aCheckCols) / (theCelHeight * aCheckRows);
			float aLowestRatio = std::max(aRatioH, 1.0f / aRatioH);
			if (aLowestRatio + 0.0001f < aBestRatio)
			{
				theNumRows = aCheckRows;
				theNumCols = aCheckCols;
				aBestRatio = aLowestRatio;
			}
		}
	}
}

bool IsIdentityMatrix(const SexyMatrix3& theMatrix)
{
	return theMatrix.m01 == 0 && theMatrix.m02 == 0 && theMatrix.m10 == 0 && theMatrix.m12 == 0 && theMatrix.m20 == 0 && theMatrix.m21 == 0 && theMatrix.m00 == 1 && theMatrix.m11 == 1 && theMatrix.m22 == 1;
}

float GetMatrixScale(const SexyMatrix3& theMatrix)
{
	double aScaleX = theMatrix.m00 * theMatrix.m00 + theMatrix.m01 * theMatrix.m01;
	double aScaleY = theMatrix.m10 * theMatrix.m10 + theMatrix.m11 * theMatrix.m11;
	return sqrt(aScaleY * aScaleX);
}

FPoint TransformFPoint(const SexyMatrix3& theMatrix, const FPoint& thePoint)
{
	SexyVector2 aVector(thePoint.mX, thePoint.mY);
	aVector = theMatrix * aVector;
	return FPoint(aVector.x, aVector.y);
}

static float DegToRad(float theDeg)
{
	return theDeg * (SEXYMATH_PI / 180.0f);
}

inline uint InterpColor(uint theColor1, uint theColor2, float thePct)
{
	uint aPct = thePct * 256;
	uint anInvPct = 256 - aPct;
	return (((theColor1 & 0xFF00FF) * anInvPct + (theColor2 & 0xFF00FF) * aPct) >> 8 & 0xFF00FF) | (((theColor1 & 0xFF00) * anInvPct + (theColor2 & 0xFF00) * aPct) >> 8 & 0xFF00) | (theColor1 & 0xFF000000);
}

bool LineSegmentIntersects(const FPoint& aPtA1, const FPoint& aPtA2, const FPoint& aPtB1, const FPoint& aPtB2, float* thePos, FPoint* theIntersectionPoint)
{
	double aDenom = (aPtB2.mY - aPtB1.mY) * (aPtA2.mX - aPtA1.mX) - (aPtB2.mX - aPtB1.mX) * (aPtA2.mY - aPtA1.mY);
	if (aDenom == 0)
		return false;
	double aUa = ((aPtB2.mX - aPtB1.mX) * (aPtA1.mY - aPtB1.mY) - (aPtB2.mY - aPtB1.mY) * (aPtA1.mX - aPtB1.mX)) / aDenom;
	if (aUa >= 0 && aUa <= 1)
	{
		double aUb = ((aPtA2.mX - aPtA1.mX) * (aPtA1.mY - aPtB1.mY) - (aPtA2.mY - aPtA1.mY) * (aPtA1.mX - aPtB1.mX)) / aDenom;
		if (aUb >= 0 && aUb <= 1)
		{
			if (thePos != NULL)
				*thePos = aUa;
			if (theIntersectionPoint != NULL)
				*theIntersectionPoint = aPtA1 + (aPtA2 - aPtA1) * aUa;
			return true;
		}
	}
	return false;
}

PIEffect* PIEffect::Duplicate()
{
	return new PIEffect(*this);
}

bool PIEffect::Fail(const std::string& theError)
{
	if (mError.length() == 0)
		mError = theError;
	return false;
}

void PIEffect::Deref()
{
	if (--mDef->mRefCount <= 0)
	{
		delete mDef;
		mDef = NULL;
	}
}

int PIEffect::CountParticles(PIParticleInstance* theStart)
{
	int aCount = 0;
	while (theStart != NULL)
	{
		aCount++;
		theStart = theStart->mNext;
	}
	return aCount;
}

std::string PIEffect::ReadString()
{
	uchar aLen = *(uchar*)GetData(this, &mBufTemp, 1);
	std::string aString;
	aString.resize(aLen);
	if (aLen > 0)
		GetData(this, &aString[0], aLen);
	return aString;
}

std::string PIEffect::ReadStringS()
{
	int aLen = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	if (aLen == -1)
	{
		EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		aLen = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	}
	else if (aLen & 0x8000)
	{
		std::string aString = mStringVector[aLen & 0x7FFF];
		mStringVector.push_back(aString);
		return aString;
	}
	std::string aString;
	aString.resize(aLen);
	if (aLen > 0)
		GetData(this, &aString[0], aLen);
	mStringVector.push_back(aString);
	mStringVector.push_back(aString);
	return aString;
}

bool PIEffect::ExpectCmd(const std::string& theCmdExpected)
{
	if (mIsPPF)
		return true;
	std::string aCmd = ReadStringS();
	if (aCmd != theCmdExpected)
		return Fail("Expected '" + theCmdExpected + "'");
	return true;
}

void PIEffect::ReadEPoint(PIValue2D* theValue2D)
{
	int aCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	for (int i = 0; i < aCount; i++)
	{
		ExpectCmd("CPointKey");
		PIValuePoint2D aPoint;
		aPoint.mTime = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aPoint.mValue.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		aPoint.mValue.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		theValue2D->mValuePoint2DVector.push_back(aPoint);
	}
}

void PIEffect::WriteByte(char theByte)
{
	fwrite(&theByte, 1, 1, mWriteFP);
}

void PIEffect::WriteInt(int theInt)
{
	fwrite(&theInt, 4, 1, mWriteFP);
}

void PIEffect::WriteShort(short theShort)
{
	fwrite(&theShort, 2, 1, mWriteFP);
}

void PIEffect::WriteFloat(float theFloat)
{
	fwrite(&theFloat, 4, 1, mWriteFP);
}

void PIEffect::WriteBool(bool theValue)
{
	WriteByte(theValue);
}

void PIEffect::WriteString(const std::string& theString)
{
	WriteByte(theString.length());
	if (theString.length() > 0)
		fwrite(theString.c_str(), 1, theString.length(), mWriteFP);
}

void PIEffect::Clear()
{
	mError.clear();
	ResetAnim();
	mStringVector.clear();
	mNotesParams.clear();
	mDef->mEmitterVector.clear();
	mDef->mTextureVector.clear();
	mDef->mLayerDefVector.clear();
	mDef->mEmitterRefMap.clear();
	mRandSeeds.clear();
	mVersion = 0;
	mLoaded = false;
}

PILayer* PIEffect::GetLayer(const std::string& theName)
{
	for (int i = 0; i < (int)mDef->mLayerDefVector.size(); i++)
	{
		if (theName.length() == 0 || stricmp(mDef->mLayerDefVector[i].mName.c_str(), theName.c_str()) == 0)
			return &mLayerVector[i];
	}
	return NULL;
}

void PIEffect::SaveParticleDefInstance(Buffer& theBuffer, PIParticleDefInstance* theParticleDefInstance)
{
	theBuffer.WriteFloat(theParticleDefInstance->mNumberAcc);
	theBuffer.WriteFloat(theParticleDefInstance->mCurNumberVariation);
	theBuffer.WriteInt(theParticleDefInstance->mParticlesEmitted);
	theBuffer.WriteInt(theParticleDefInstance->mTicks);
}

void PIEffect::SaveParticle(Buffer& theBuffer, PILayer* theLayer, PIParticleInstance* theParticle)
{
	theParticle->mLifePct = theParticle->mLifePctInt / 2147483648.0f;
	theParticle->mTicks = theParticle->mLifePct * theParticle->mLife;
	theBuffer.WriteFloat(theParticle->mTicks);
	theBuffer.WriteFloat(theParticle->mLife);
	theBuffer.WriteFloat(theParticle->mLifePct);
	theBuffer.WriteFloat(theParticle->mZoom);
	theBuffer.WriteFPoint(theParticle->mPos);
	theBuffer.WriteFPoint(theParticle->mVel);
	theBuffer.WriteFPoint(theParticle->mEmittedPos);
	if (theParticle->mParticleDef && theParticle->mParticleDef->mAttachToEmitter)
	{
		theBuffer.WriteFPoint(theParticle->mOrigPos);
		theBuffer.WriteFloat(theParticle->mOrigEmitterAng);
	}
	theBuffer.WriteFloat(theParticle->mImgAngle);
	int aVariationFlags = 0;
	for (int i = 0; i < PIParticleInstance::NUM_VARIATIONS; i++)
	{
		if (fabsf(theParticle->mVariationValues[i]) >= 0.00001f)
			aVariationFlags |= 1 << i;
	}
	theBuffer.WriteShort(aVariationFlags);
	for (int i = 0; i < PIParticleInstance::NUM_VARIATIONS; i++)
	{
		if (aVariationFlags & (1 << i))
			theBuffer.WriteFloat(theParticle->mVariationValues[i]);
	}
	theBuffer.WriteFloat(theParticle->mSrcSizeXMult);
	theBuffer.WriteFloat(theParticle->mSrcSizeYMult);
	if (theParticle->mParticleDef && theParticle->mParticleDef->mRandomGradientColor)
		theBuffer.WriteFloat(theParticle->mGradientRand);
	if (theParticle->mParticleDef && theParticle->mParticleDef->mAnimStartOnRandomFrame)
		theBuffer.WriteShort(theParticle->mAnimFrameRand);
	if (theLayer->mLayerDef->mDeflectorVector.size())
		theBuffer.WriteFloat(theParticle->mThicknessHitVariation);
}

bool PIEffect::SaveState(Buffer& theBuffer, bool shortened)
{
	if (mError.length() != 0)
		return false;

	theBuffer.mWriteBitPos = (theBuffer.mWriteBitPos + 7) & ~7;
	int aSizeWritePos = theBuffer.mWriteBitPos / 8;
	theBuffer.WriteInt(0);
	theBuffer.WriteShort(1);
	if (!shortened)
	{
		theBuffer.WriteString(mSrcFileName);
		theBuffer.WriteInt(mFileChecksum);
	}
	theBuffer.WriteFloat(mFrameNum);
	if (!shortened)
	{
		theBuffer.WriteString(mRand.Serialize());
		theBuffer.WriteBoolean(mEmitAfterTimeline);
		theBuffer.WriteTransform2D(mEmitterTransform);
		theBuffer.WriteTransform2D(mDrawTransform);
	}
	if (mFrameNum > 0)
	{
		for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
		{
			PILayer* aLayer = &mLayerVector[aLayerIdx];
			PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
			for (int anEmitterInstanceIdx = 0; anEmitterInstanceIdx < (int)aLayer->mEmitterInstanceVector.size(); anEmitterInstanceIdx++)
			{
				PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterInstanceIdx];
				PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterInstanceIdx];
				if (!IsIdentityMatrix(anEmitterInstance->mTransform))
				{
					theBuffer.WriteBoolean(true);
					theBuffer.WriteTransform2D(anEmitterInstance->mTransform);
				}
				else
					theBuffer.WriteBoolean(false);
				theBuffer.WriteBoolean(anEmitterInstance->mWasActive);
				theBuffer.WriteBoolean(anEmitterInstance->mWithinLifeFrame);

				std::map<PIEmitter*, PIParticleDefToIdMap> anEmitterParticleDefMap;
				PIEmitter* aDefEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
				for (int aParticleDefIdx = 0; aParticleDefIdx < (int)aDefEmitter->mParticleDefVector.size(); aParticleDefIdx++)
				{
					PIParticleDef* aParticleDef = &aDefEmitter->mParticleDefVector[aParticleDefIdx];
					PIParticleDefInstance* aParticleDefInstance = &anEmitterInstance->mParticleDefInstanceVector[aParticleDefIdx];
					anEmitterParticleDefMap[aDefEmitter][aParticleDef] = aParticleDefIdx;
					SaveParticleDefInstance(theBuffer, aParticleDefInstance);
				}

				PIEmitterToIdMap aFreeEmitterMap;
				for (int aFreeEmitterIdx = 0; aFreeEmitterIdx < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); aFreeEmitterIdx++)
				{
					PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mFreeEmitterIndices[aFreeEmitterIdx]];
					for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
					{
						PIParticleDef* aParticleDef = &anEmitter->mParticleDefVector[aParticleDefIdx];
						anEmitterParticleDefMap[anEmitter][aParticleDef] = aParticleDefIdx;
					}
					PIParticleDefInstance* aParticleDefInstance = &anEmitterInstance->mSuperEmitterParticleDefInstanceVector[aFreeEmitterIdx];
					SaveParticleDefInstance(theBuffer, aParticleDefInstance);
					aFreeEmitterMap.insert(PIEmitterToIdMap::value_type(anEmitter, aFreeEmitterIdx));
				}

				PIFreeEmitterInstance* aChildEmitterInstance = (PIFreeEmitterInstance*)anEmitterInstance->mSuperEmitterGroup.mHead;
				theBuffer.WriteInt(CountParticles(aChildEmitterInstance));
				for (; aChildEmitterInstance != NULL; aChildEmitterInstance = (PIFreeEmitterInstance*)aChildEmitterInstance->mNext)
				{
					theBuffer.WriteShort(aFreeEmitterMap[aChildEmitterInstance->mEmitterSrc]);
					SaveParticle(theBuffer, aLayer, aChildEmitterInstance);
					PIEmitter* anEmitter = aChildEmitterInstance->mEmitterSrc;
					for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
					{
						PIParticleDefInstance* aParticleDefInstance = &aChildEmitterInstance->mEmitter.mParticleDefInstanceVector[aParticleDefIdx];
						SaveParticleDefInstance(theBuffer, aParticleDefInstance);
					}
					PIParticleInstance* aParticleInstance = aChildEmitterInstance->mEmitter.mParticleGroup.mHead;
					theBuffer.WriteInt(CountParticles(aParticleInstance));
					for (; aParticleInstance != NULL; aParticleInstance = aParticleInstance->mNext)
					{
						theBuffer.WriteShort(anEmitterParticleDefMap[aParticleInstance->mEmitterSrc][aParticleInstance->mParticleDef]);
						SaveParticle(theBuffer, aLayer, aParticleInstance);
					}
				}

				PIParticleInstance* aParticleInstance = anEmitterInstance->mParticleGroup.mHead;
				theBuffer.WriteInt(CountParticles(aParticleInstance));
				for (; aParticleInstance != NULL; aParticleInstance = aParticleInstance->mNext)
				{
					theBuffer.WriteShort(anEmitterParticleDefMap[aParticleInstance->mEmitterSrc][aParticleInstance->mParticleDef]);
					SaveParticle(theBuffer, aLayer, aParticleInstance);
				}
			}
		}
	}
	*(int*)&theBuffer.mData[aSizeWritePos] = theBuffer.mWriteBitPos / 8 - aSizeWritePos - 4;
	return true;
}

void PIEffect::LoadParticleDefInstance(const Buffer& theBuffer, PIParticleDefInstance* theParticleDefInstance)
{
	theParticleDefInstance->mNumberAcc = theBuffer.ReadFloat();
	theParticleDefInstance->mCurNumberVariation = theBuffer.ReadFloat();
	theParticleDefInstance->mParticlesEmitted = theBuffer.ReadInt();
	theParticleDefInstance->mTicks = theBuffer.ReadInt();
}

void PIEffect::LoadParticle(const Buffer& theBuffer, PILayer* theLayer, PIParticleInstance* theParticle)
{
	theParticle->mTicks = theBuffer.ReadFloat();
	theParticle->mLife = theBuffer.ReadFloat();
	theParticle->mLifePct = theBuffer.ReadFloat();
	theParticle->mZoom = theBuffer.ReadFloat();
	theParticle->mPos = theBuffer.ReadFPoint();
	theParticle->mVel = theBuffer.ReadFPoint();
	theParticle->mEmittedPos = theBuffer.ReadFPoint();
	theParticle->mLifeValueDeltaIdx = 0;
	theParticle->mLifePctInt = (int)(theParticle->mLifePct * 2147483648.0f);
	theParticle->mLifePctIntInc = (int)(2147483648.0f / (1000.0f / (mFrameTime * mAnimSpeed) * theParticle->mLife));
	if (theParticle->mParticleDef && theParticle->mParticleDef->mAttachToEmitter)
	{
		theParticle->mOrigPos = theBuffer.ReadFPoint();
		theParticle->mOrigEmitterAng = theBuffer.ReadFloat();
	}
	theParticle->mImgAngle = theBuffer.ReadFloat();
	int aVariationFlags = theBuffer.ReadShort();
	for (int i = 0; i < PIParticleInstance::NUM_VARIATIONS; i++)
	{
		if (aVariationFlags & (1 << i))
			theParticle->mVariationValues[i] = theBuffer.ReadFloat();
		else
			theParticle->mVariationValues[i] = 0;
	}
	theParticle->mSrcSizeXMult = theBuffer.ReadFloat();
	theParticle->mSrcSizeYMult = theBuffer.ReadFloat();
	theParticle->mColorMask = 0xFFFFFFFF;
	theParticle->mColorOr = 0;
	if (theParticle->mParticleDef && theParticle->mParticleDef->mRandomGradientColor)
	{
		theParticle->mGradientRand = theBuffer.ReadFloat();
		theParticle->mColorMask &= 0xFF000000;
	}
	if (theParticle->mParticleDef && theParticle->mParticleDef->mUseNextColorKey)
	{
		PIParticleDef* aDef = theParticle->mParticleDef;
		int aKeyframe = theParticle->mNum / aDef->mNumberOfEachColor % (int)aDef->mColor.mInterpolatorPointVector.size();
		theParticle->mColorOr |= aDef->mColor.GetKeyframeNum(aKeyframe) & 0xFFFFFF;
		theParticle->mColorMask &= 0xFF000000;
	}
	if (theParticle->mParticleDef && theParticle->mParticleDef->mAnimStartOnRandomFrame)
		theParticle->mAnimFrameRand = theBuffer.ReadShort();
	if (theLayer->mLayerDef->mDeflectorVector.size())
		theParticle->mThicknessHitVariation = theBuffer.ReadFloat();
	if (theParticle->mParticleDef && theParticle->mParticleDef->mAnimStartOnRandomFrame)
		theParticle->mAnimFrameRand = mRand.Next() & 0x7FFF;
	else
		theParticle->mAnimFrameRand = 0;
}

bool PIEffect::LoadState(const Buffer& theBuffer, bool shortened)
{
	if (mError.length() != 0)
		return false;

	ResetAnim();
	theBuffer.mReadBitPos = (theBuffer.mReadBitPos + 7) & ~7;
	int aSize = theBuffer.ReadInt();
	int anEnd = aSize + theBuffer.mReadBitPos / 8;
	int aVersion = theBuffer.ReadShort();
	if (!shortened)
	{
		std::string aSrcFileName = theBuffer.ReadString();
		if (!mLoaded)
			LoadEffect(aSrcFileName);
		int aChecksum = theBuffer.ReadInt();
		if (aChecksum != mFileChecksum)
		{
			theBuffer.mReadBitPos = anEnd * 8;
			return false;
		}
	}
	mFrameNum = theBuffer.ReadFloat();
	if (!shortened)
	{
		mRand.SRand(theBuffer.ReadString());
		mWantsSRand = false;
	}
	if (!shortened)
	{
		mEmitAfterTimeline = theBuffer.ReadBoolean();
		mEmitterTransform = theBuffer.ReadTransform2D();
		mDrawTransform = theBuffer.ReadTransform2D();
	}
	else if (aVersion == 0)
	{
		theBuffer.ReadBoolean();
		SexyTransform2D aTrans;
		theBuffer.ReadBytes((uchar*)&aTrans, 36);
		theBuffer.ReadBytes((uchar*)&aTrans, 36);
	}
	if (mFrameNum > 0)
	{
		for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
		{
			PILayer* aLayer = &mLayerVector[aLayerIdx];
			PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
			for (int anEmitterInstanceIdx = 0; anEmitterInstanceIdx < (int)aLayerDef->mEmitterInstanceDefVector.size(); anEmitterInstanceIdx++)
			{
				PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterInstanceIdx];
				PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterInstanceIdx];
				if (theBuffer.ReadBoolean())
					anEmitterInstance->mTransform = theBuffer.ReadTransform2D();
				anEmitterInstance->mWasActive = theBuffer.ReadBoolean();
				anEmitterInstance->mWithinLifeFrame = theBuffer.ReadBoolean();
				PIEmitter* aDefEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
				for (int aParticleDefIdx = 0; aParticleDefIdx < (int)aDefEmitter->mParticleDefVector.size(); aParticleDefIdx++)
					LoadParticleDefInstance(theBuffer, &anEmitterInstance->mParticleDefInstanceVector[aParticleDefIdx]);
				for (int aFreeEmitterIdx = 0; aFreeEmitterIdx < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); aFreeEmitterIdx++)
					LoadParticleDefInstance(theBuffer, &anEmitterInstance->mSuperEmitterParticleDefInstanceVector[aFreeEmitterIdx]);
				int aSuperEmitterCount = theBuffer.ReadInt();
				for (int aSuperEmitterIdx = 0; aSuperEmitterIdx < aSuperEmitterCount; aSuperEmitterIdx++)
				{
					PIFreeEmitterInstance* aChildEmitterInstance = mFreeEmitterPool.Alloc();
					int anEmitterIdx = theBuffer.ReadShort();
					aChildEmitterInstance->mEmitterSrc = mDef->mEmitterVector[anEmitterInstanceDef->mFreeEmitterIndices[anEmitterIdx]];
					aChildEmitterInstance->mParentFreeEmitter = NULL;
					aChildEmitterInstance->mParticleDef = NULL;
					aChildEmitterInstance->mNum = aSuperEmitterIdx;
					LoadParticle(theBuffer, aLayer, aChildEmitterInstance);
					PIEmitter* anEmitter = aChildEmitterInstance->mEmitterSrc;
					aChildEmitterInstance->mEmitter.mParticleDefInstanceVector.resize(anEmitter->mParticleDefVector.size());
					for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
						LoadParticleDefInstance(theBuffer, &aChildEmitterInstance->mEmitter.mParticleDefInstanceVector[aParticleDefIdx]);
					if (aSuperEmitterIdx > 0)
					{
						anEmitterInstance->mSuperEmitterGroup.mTail->mNext = aChildEmitterInstance;
						aChildEmitterInstance->mPrev = anEmitterInstance->mSuperEmitterGroup.mTail;
					}
					else
						anEmitterInstance->mSuperEmitterGroup.mHead = aChildEmitterInstance;
					anEmitterInstance->mSuperEmitterGroup.mTail = aChildEmitterInstance;
					anEmitterInstance->mSuperEmitterGroup.mCount++;
					int aParticleCount = theBuffer.ReadInt();
					for (int aParticleIdx = 0; aParticleIdx < aParticleCount; aParticleIdx++)
					{
						PIParticleInstance* aParticleInstance = mParticlePool.Alloc();
						aParticleInstance->mEmitterSrc = aChildEmitterInstance->mEmitterSrc;
						aParticleInstance->mParentFreeEmitter = aChildEmitterInstance;
						int aParticleDefIdx = theBuffer.ReadShort();
						aParticleInstance->mParticleDef = &aParticleInstance->mEmitterSrc->mParticleDefVector[aParticleDefIdx];
						aParticleInstance->mParticleDefInstance = &aChildEmitterInstance->mEmitter.mParticleDefInstanceVector[aParticleDefIdx];
						aParticleInstance->mNum = aParticleIdx;
						LoadParticle(theBuffer, aLayer, aParticleInstance);
						CalcParticleTransform(aLayer, anEmitterInstance, aParticleInstance->mEmitterSrc, aParticleInstance->mParticleDef, &aChildEmitterInstance->mEmitter.mParticleGroup, aParticleInstance);
						if (aParticleIdx > 0)
						{
							aChildEmitterInstance->mEmitter.mParticleGroup.mTail->mNext = aParticleInstance;
							aParticleInstance->mPrev = aChildEmitterInstance->mEmitter.mParticleGroup.mTail;
						}
						else
							aChildEmitterInstance->mEmitter.mParticleGroup.mHead = aParticleInstance;
						aChildEmitterInstance->mEmitter.mParticleGroup.mTail = aParticleInstance;
						aChildEmitterInstance->mEmitter.mParticleGroup.mCount++;
					}
				}
				int aParticleCount = theBuffer.ReadInt();
				for (int aParticleIdx = 0; aParticleIdx < aParticleCount; aParticleIdx++)
				{
					PIParticleInstance* aParticleInstance = mParticlePool.Alloc();
					aParticleInstance->mEmitterSrc = aDefEmitter;
					aParticleInstance->mParentFreeEmitter = NULL;
					int aParticleDefIdx = theBuffer.ReadShort();
					aParticleInstance->mParticleDef = &aParticleInstance->mEmitterSrc->mParticleDefVector[aParticleDefIdx];
					aParticleInstance->mParticleDefInstance = &anEmitterInstance->mParticleDefInstanceVector[aParticleDefIdx];
					aParticleInstance->mNum = aParticleIdx;
					LoadParticle(theBuffer, aLayer, aParticleInstance);
					CalcParticleTransform(aLayer, anEmitterInstance, aParticleInstance->mEmitterSrc, aParticleInstance->mParticleDef, &anEmitterInstance->mParticleGroup, aParticleInstance);
					if (aParticleIdx > 0)
					{
						anEmitterInstance->mParticleGroup.mTail->mNext = aParticleInstance;
						aParticleInstance->mPrev = anEmitterInstance->mParticleGroup.mTail;
					}
					else
						anEmitterInstance->mParticleGroup.mHead = aParticleInstance;
					anEmitterInstance->mParticleGroup.mTail = aParticleInstance;
					anEmitterInstance->mParticleGroup.mCount++;
				}
			}
		}
	}
	else
		theBuffer.mReadBitPos = anEnd * 8;
	return true;
}

bool PIEffect::LoadEffect(const std::string& theFileName)
{
	if (mDef->mRefCount > 1)
	{
		Deref();
		mDef = new PIEffectDef();
	}
	Clear();
	mVersion = 0;
	mFileChecksum = 0;
	mSrcFileName = theFileName;
	if (!gSexyAppBase->ReadBufferFromFile(theFileName, mReadBuffer, mReadBufferLen))
		return Fail("Unable to open file: " + theFileName);
	mReadBufferDataPtr = (uint8*)mReadBuffer;
	mIsPPF = Lower(theFileName).find(".ppf") != std::string::npos;
	mBufPos = 0;
	mChecksumPos = PI_BUFSIZE;

	std::string aHeader = ReadString();
	if (mIsPPF)
		mVersion = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	if (mVersion < 0)
		Fail("PPF version too old");
	mNotes = ReadString();

	int anImgNum = 0;
	short aTexCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	for (int aTexIdx = 0; aTexIdx < aTexCount; aTexIdx++)
	{
		ExpectCmd("CMultiTexture");
		PITexture* aTexture = new PITexture;
		aTexture->mName = ReadString();
		int aNumCels = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		aTexture->mNumCels = aNumCels;
		if (mIsPPF)
		{
			int aRowCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
			aTexture->mPadded = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			std::string aFileName = ReadString();
			aTexture->mImageStrip = GetImage(aTexture->mName, aFileName);
			if ((Image*)aTexture->mImageStrip == NULL)
			{
				Fail("Unable to load image: " + aFileName);
			}
			else
			{
				if (aTexture->mImageStrip->mNumCols == 1 && aTexture->mImageStrip->mNumRows == 1)
				{
					aTexture->mImageStrip->mNumCols = aNumCels / aRowCount;
					aTexture->mImageStrip->mNumRows = aRowCount;
				}
				SetImageOpts(aTexture->mImageStrip->Cast<DeviceImage>());
				for (int aCelIdx = 0; aCelIdx < aNumCels; aCelIdx++)
				{
					Rect aRect = aTexture->mImageStrip->GetCelRect(aCelIdx);
					PITextureChunk aChunk;
					if (aTexture->mPadded)
					{
						aRect.mX++;
						aRect.mY++;
						aRect.mWidth -= 2;
						aRect.mHeight -= 2;
					}
					aChunk.mSrcTexture = aTexture;
					if ((Image*)aTexture->mImageStrip->mAtlasImage == NULL)
					{
						aChunk.mImage = aTexture->mImageStrip;
						aChunk.mU1 = aRect.mX / (float)aTexture->mImageStrip->mWidth;
						aChunk.mV1 = aRect.mY / (float)aTexture->mImageStrip->mHeight;
						aChunk.mU2 = (aRect.mX + aRect.mWidth) / (float)aTexture->mImageStrip->mWidth;
						aChunk.mV2 = (aRect.mY + aRect.mHeight) / (float)aTexture->mImageStrip->mHeight;
					}
					else
					{
						mDef->mUsesAtlases = true;
						aChunk.mImage = aTexture->mImageStrip->mAtlasImage;
						aChunk.mU1 = (aTexture->mImageStrip->mAtlasStartX + aRect.mX) / (float)aTexture->mImageStrip->mAtlasImage->mWidth;
						aChunk.mV1 = (aTexture->mImageStrip->mAtlasStartY + aRect.mY) / (float)aTexture->mImageStrip->mAtlasImage->mHeight;
						aChunk.mU2 = (aTexture->mImageStrip->mAtlasStartX + aRect.mX + aRect.mWidth) / (float)aTexture->mImageStrip->mAtlasImage->mWidth;
						aChunk.mV2 = (aTexture->mImageStrip->mAtlasStartY + aRect.mY + aRect.mHeight) / (float)aTexture->mImageStrip->mAtlasImage->mHeight;
					}
					aChunk.mScaleRef = (float)std::max(aRect.mWidth, aRect.mHeight);
					aChunk.mScaleXFactor = aRect.mWidth / aChunk.mScaleRef;
					aChunk.mScaleYFactor = aRect.mHeight / aChunk.mScaleRef;
					aTexture->mTextureChunkVector.push_back(aChunk);
				}
			}
		}
		else
		{
			aTexture->mPadded = false;
			for (int aCelIdx = 0; aCelIdx < aNumCels; aCelIdx++)
			{
				ExpectCmd("CTexture");
				std::string aName = ReadString();
				EndianInt(*(int*)GetData(this, &mBufTemp, 4));
				int aWidth = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
				int aHeight = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
				int aBitsPerPixel = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
				EndianInt(*(int*)GetData(this, &mBufTemp, 4));

				bool isNew = true;
				MixedImagePtr anImage;
				gSexyAppBase->mResourceManager->GetImage(anImage, "!" + mSrcFileName + ":" + StrFormat("%d", anImgNum++), NULL, &isNew);
				DeviceImage* aDeviceImage = ((Image*)anImage)->Cast<DeviceImage>();
				aDeviceImage->Create(aWidth, aHeight);
				SetImageOpts(aDeviceImage);
				uint32* aBits = aDeviceImage->GetBits();
				for (int i = 0; i < aWidth * aHeight; i++)
				{
					if (aBitsPerPixel == 8)
					{
						ulong aColor = ((ulong)*(uchar*)GetData(this, &mBufTemp, 1) << 24) | 0xFFFFFF;
						aBits[i] = aColor;
					}
					else
					{
						ulong aColor = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
						aColor = (aColor & 0xFF00FF00) | ((aColor & 0xFF) << 16) | ((aColor & 0xFF0000) >> 16);
						aBits[i] = aColor;
					}
				}
				if (isNew)
					aDeviceImage->BitsChanged();
				aTexture->mImageVector.push_back(anImage);

				Rect aRect = ((Image*)anImage)->GetCelRect(0);
				PITextureChunk aChunk;
				if (aTexture->mPadded)
				{
					aRect.mX++;
					aRect.mY++;
					aRect.mWidth -= 2;
					aRect.mHeight -= 2;
				}
				aChunk.mSrcTexture = aTexture;
				aChunk.mImage = anImage;
				aChunk.mU1 = aRect.mX / (float)((Image*)anImage)->mWidth;
				aChunk.mV1 = aRect.mY / (float)((Image*)anImage)->mHeight;
				aChunk.mU2 = (aRect.mX + aRect.mWidth) / (float)((Image*)anImage)->mWidth;
				aChunk.mV2 = (aRect.mY + aRect.mHeight) / (float)((Image*)anImage)->mHeight;
				aChunk.mScaleRef = (float)std::max(aRect.mWidth, aRect.mHeight);
				aChunk.mScaleXFactor = aRect.mWidth / aChunk.mScaleRef;
				aChunk.mScaleYFactor = aRect.mHeight / aChunk.mScaleRef;
				aTexture->mTextureChunkVector.push_back(aChunk);
			}
		}
		mDef->mTextureVector.push_back(aTexture);
	}

	short anEmitterCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	mDef->mEmitterVector.reserve(anEmitterCount);
	mDef->mEmitterVector.resize(anEmitterCount);
	for (int anEmitterIdx = 0; anEmitterIdx < anEmitterCount; anEmitterIdx++)
	{
		mDef->mEmitterVector[anEmitterIdx] = new PIEmitter();
		ExpectCmd("CEmitterType");
		if (!mIsPPF)
			mDef->mEmitterRefMap[mStringVector.size()] = anEmitterIdx;
		ReadEmitterType(mDef->mEmitterVector[anEmitterIdx]);
	}

	std::vector<bool> anEmitterDefUsedVector;
	anEmitterDefUsedVector.reserve(mDef->mEmitterVector.size());
	anEmitterDefUsedVector.resize(mDef->mEmitterVector.size());
	std::vector<bool> aTextureUsedVector;
	aTextureUsedVector.reserve(mDef->mTextureVector.size());
	aTextureUsedVector.resize(mDef->mTextureVector.size());

	short aLayerCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	mLayerVector.resize(aLayerCount);
	mDef->mLayerDefVector.resize(aLayerCount);
	for (int aLayerIdx = 0; aLayerIdx < aLayerCount; aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		aLayer->mLayerDef = aLayerDef;
		ExpectCmd("CLayer");
		aLayerDef->mName = ReadString();

		short anInstanceCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		aLayer->mEmitterInstanceVector.reserve(anInstanceCount);
		aLayer->mEmitterInstanceVector.resize(anInstanceCount);
		aLayerDef->mEmitterInstanceDefVector.reserve(anInstanceCount);
		aLayerDef->mEmitterInstanceDefVector.resize(anInstanceCount);
		for (int anInstanceIdx = 0; anInstanceIdx < anInstanceCount; anInstanceIdx++)
		{
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anInstanceIdx];
			PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anInstanceIdx];
			anEmitterInstance->mEmitterInstanceDef = anEmitterInstanceDef;
			ExpectCmd("CEmitter");
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterInstanceDef->mFramesToPreload = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterInstanceDef->mName = ReadString();
			anEmitterInstanceDef->mEmitterGeom = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			bool isClosed = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			if (isClosed && anEmitterInstanceDef->mEmitterGeom == PIEmitterInstanceDef::GEOM_ECLIPSE)
				anEmitterInstanceDef->mEmitterGeom = PIEmitterInstanceDef::GEOM_CIRCLE;
			anEmitterInstanceDef->mEmitIn = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			anEmitterInstanceDef->mEmitOut = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;

			ulong aColor = ((ulong)*(uchar*)GetData(this, &mBufTemp, 1) << 16) | 0xFF000000;
			GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			aColor |= (ulong)*(uchar*)GetData(this, &mBufTemp, 1) << 8;
			GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			aColor |= *(uchar*)GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			GetData(this, &mBufTemp, 1);
			anEmitterInstance->mTintColor = Color::FromInt(aColor);

			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterInstanceDef->mEmitAtPointsNum = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterInstanceDef->mEmitterDefIdx = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterDefUsedVector[anEmitterInstanceDef->mEmitterDefIdx] = true;

			PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
			anEmitterInstance->mParticleDefInstanceVector.resize(anEmitter->mParticleDefVector.size());
			for (int i = 0; i < (int)anEmitter->mParticleDefVector.size(); i++)
				aTextureUsedVector[anEmitter->mParticleDefVector[i].mTextureIdx] = true;

			ReadValue2D(&anEmitterInstanceDef->mPosition);
			int aPointCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
			for (int i = 0; i < aPointCount; i++)
			{
				ExpectCmd("CEPoint");
				EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				PIValue2D aPoint;
				ReadEPoint(&aPoint);
				anEmitterInstanceDef->mPoints.push_back(aPoint);
			}

			for (int i = 0; i < 17; i++)
				ReadValue(&anEmitterInstanceDef->mValues[i]);
			anEmitterInstanceDef->mEmitAtPointsNum2 = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			ReadValue(&anEmitterInstanceDef->mValues[17]);
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			ReadValue(&anEmitterInstanceDef->mValues[18]);

			int aMaskCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
			std::string aMaskFileName;
			for (int i = 0; i < aMaskCount; i++)
				aMaskFileName = ReadString();
			bool hasMask = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			std::string aMaskName = ReadString();
			if (hasMask)
				anEmitterInstance->mMaskImage = GetImage(aMaskName, aMaskFileName);
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterInstanceDef->mInvertMask = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			anEmitterInstanceDef->mIsSuperEmitter = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;

			int aFreeCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
			for (int i = 0; i < aFreeCount; i++)
			{
				if (mIsPPF)
				{
					int anIdx = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
					anEmitterInstanceDef->mFreeEmitterIndices.push_back(anIdx);
					anEmitterDefUsedVector[anInstanceIdx] = true;
				}
				else
				{
					int anIdx = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
					anEmitterInstanceDef->mFreeEmitterIndices.push_back(mDef->mEmitterRefMap[anIdx]);
					anEmitterDefUsedVector[mDef->mEmitterRefMap[anIdx]] = true;
				}
			}
			anEmitterInstance->mSuperEmitterParticleDefInstanceVector.resize(aFreeCount);
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		}

		short aDeflectorCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		for (int aDeflectorIdx = 0; aDeflectorIdx < aDeflectorCount; aDeflectorIdx++)
		{
			PIDeflector aDeflector;
			ExpectCmd("CDeflector");
			aDeflector.mName = ReadString();
			aDeflector.mBounce = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aDeflector.mHits = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aDeflector.mThickness = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aDeflector.mVisible = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			ReadValue2D(&aDeflector.mPos);
			int aPointCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
			for (int i = 0; i < aPointCount; i++)
			{
				ExpectCmd("CEPoint");
				EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				PIValue2D aPoint;
				ReadEPoint(&aPoint);
				aDeflector.mPoints.push_back(aPoint);
			}
			aDeflector.mCurPoints.resize(aDeflector.mPoints.size());
			ReadValue(&aDeflector.mActive);
			ReadValue(&aDeflector.mAngle);
			aLayerDef->mDeflectorVector.push_back(aDeflector);
		}

		short aBlockerCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		for (int aBlockerIdx = 0; aBlockerIdx < aBlockerCount; aBlockerIdx++)
		{
			PIBlocker aBlocker;
			ExpectCmd("CBlocker");
			aBlocker.mName = ReadString();
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			ReadValue2D(&aBlocker.mPos);
			int aPointCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
			for (int i = 0; i < aPointCount; i++)
			{
				ExpectCmd("CEPoint");
				EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				PIValue2D aPoint;
				ReadEPoint(&aPoint);
				aBlocker.mPoints.push_back(aPoint);
			}
			ReadValue(&aBlocker.mActive);
			ReadValue(&aBlocker.mAngle);
			aLayerDef->mBlockerVector.push_back(aBlocker);
		}

		ReadValue2D(&aLayerDef->mOffset);
		aLayerDef->mOrigOffset = aLayerDef->mOffset.GetValueAt(0);
		ReadValue(&aLayerDef->mAngle);

		std::string aLayerBkgImgName = ReadString();
		for (int i = 0; i < 32; i++)
			GetData(this, &mBufTemp, 1);
		short aBkgImgCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		std::string aBkgImgFileName;
		for (int i = 0; i < aBkgImgCount; i++)
			aBkgImgFileName = ReadString();
		for (int i = 0; i < 36; i++)
			GetData(this, &mBufTemp, 1);

		short aForceCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		for (int aForceIdx = 0; aForceIdx < aForceCount; aForceIdx++)
		{
			ExpectCmd("CForce");
			PIForce aForce;
			aForce.mName = ReadString();
			aForce.mVisible = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
			ReadValue2D(&aForce.mPos);
			ReadValue(&aForce.mActive);
			PIValue aDummyValue;
			ReadValue(&aDummyValue);
			ReadValue(&aForce.mStrength);
			ReadValue(&aForce.mWidth);
			ReadValue(&aForce.mHeight);
			ReadValue(&aForce.mAngle);
			ReadValue(&aForce.mDirection);
			aLayerDef->mForceVector.push_back(aForce);
		}
		for (int i = 0; i < 28; i++)
			GetData(this, &mBufTemp, 1);
	}

	// Drop emitters and textures that nothing references
	std::vector<int> anEmitterRemapVector;
	anEmitterRemapVector.resize(mDef->mEmitterVector.size());
	int aNewIdx = 0;
	for (int i = 0; i < (int)mDef->mEmitterVector.size(); i++)
	{
		if (anEmitterDefUsedVector[i])
			anEmitterRemapVector[i] = aNewIdx++;
	}
	int aCheckIdx = 0;
	int aDestIdx = 0;
	for (int i = 0; i < (int)mDef->mEmitterVector.size(); i++)
	{
		if (!anEmitterDefUsedVector[aCheckIdx])
		{
			delete mDef->mEmitterVector[aDestIdx];
			i--;
			mDef->mEmitterVector.erase(mDef->mEmitterVector.begin() + aDestIdx);
		}
		else
		{
			aDestIdx++;
		}
		aCheckIdx++;
	}
	for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		for (int anInstanceIdx = 0; anInstanceIdx < (int)aLayerDef->mEmitterInstanceDefVector.size(); anInstanceIdx++)
		{
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anInstanceIdx];
			anEmitterInstanceDef->mEmitterDefIdx = anEmitterRemapVector[anEmitterInstanceDef->mEmitterDefIdx];
			for (int i = 0; i < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); i++)
				anEmitterInstanceDef->mFreeEmitterIndices[i] = anEmitterRemapVector[anEmitterInstanceDef->mFreeEmitterIndices[i]];
		}
	}

	std::vector<int> aTextureRemapVector;
	aTextureRemapVector.resize(mDef->mTextureVector.size());
	aNewIdx = 0;
	for (int i = 0; i < (int)mDef->mTextureVector.size(); i++)
	{
		if (aTextureUsedVector[i])
			aTextureRemapVector[i] = aNewIdx++;
	}
	aCheckIdx = 0;
	aDestIdx = 0;
	for (int i = 0; i < (int)mDef->mTextureVector.size(); i++)
	{
		if (!aTextureUsedVector[aCheckIdx])
		{
			delete mDef->mTextureVector[aDestIdx];
			i--;
			mDef->mTextureVector.erase(mDef->mTextureVector.begin() + aDestIdx);
		}
		else
		{
			aDestIdx++;
		}
		aCheckIdx++;
	}
	for (int anEmitterIdx = 0; anEmitterIdx < (int)mDef->mEmitterVector.size(); anEmitterIdx++)
	{
		PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterIdx];
		for (int i = 0; i < (int)anEmitter->mParticleDefVector.size(); i++)
		{
			PIParticleDef* aParticleDef = &anEmitter->mParticleDefVector[i];
			aParticleDef->mTextureIdx = aTextureRemapVector[aParticleDef->mTextureIdx];
		}
	}

	ulong aBkgColor = ((ulong)*(uchar*)GetData(this, &mBufTemp, 1) << 16) | 0xFF000000;
	GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	aBkgColor |= (ulong)*(uchar*)GetData(this, &mBufTemp, 1) << 8;
	GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	aBkgColor |= *(uchar*)GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	GetData(this, &mBufTemp, 1);
	mBkgColor = Color(aBkgColor);
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	mFramerate = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	mWidth = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	mHeight = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	mFirstFrameNum = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	mLastFrameNum = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	std::string aThumbnailName = ReadString();
	GetData(this, &mBufTemp, 1);
	EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	EndianShort(*(short*)GetData(this, &mBufTemp, 2));

	if (mIsPPF && mVersion >= 1)
	{
		int aSize = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		if (aSize > 0)
		{
			mStartupState.mData.resize(aSize);
			mStartupState.mDataBitSize = aSize * 8;
			GetData(this, &mStartupState.mData[0], aSize);
		}
	}
	else
	{
		mStartupState.Clear();
	}

	int aPos = 0;
	while (aPos < (int)mNotes.length())
	{
		std::string aLine;
		int aNextPos = mNotes.find('\n', aPos);
		if (aNextPos != -1)
		{
			aLine = Trim(mNotes.substr(aPos, aNextPos - aPos));
			aPos = aNextPos + 1;
		}
		else
		{
			aLine = Trim(mNotes.substr(aPos));
			aPos = mNotes.length();
		}
		if (aLine.length() > 0)
		{
			int aColonPos = aLine.find(':');
			if (aColonPos != -1)
				mNotesParams[Upper(aLine.substr(0, aColonPos))] = Trim(aLine.substr(aColonPos + 1));
			else
				mNotesParams[Upper(aLine)] = "";
		}
	}

	std::string aRandStr = GetNotesParam("Rand");
	aPos = 0;
	while (aPos < (int)aRandStr.length())
	{
		int aCommaPos = aRandStr.find(',', aPos);
		if (aCommaPos != -1)
		{
			mRandSeeds.push_back(atoi(Trim(aRandStr.substr(aPos, aCommaPos - aPos)).c_str()));
			aPos = aCommaPos + 1;
		}
		else
		{
			mRandSeeds.push_back(atoi(Trim(aRandStr.substr(aPos)).c_str()));
			break;
		}
	}

	mEmitAfterTimeline = GetNotesParam("EmitAfter", "no") != "no";
	DetermineGroupFlags();
	if (mError.length() == 0 && !gSexyAppBase->mReloadingResources)
		WriteToCache();
	return mLoaded = mError.length() == 0;
}

std::string PIEffect::WriteImage(const std::string& theName, int theIdx, DeviceImage* theImage, bool* hasPadding)
{
	int aDotPos = mDestFileName.find('.');
	std::string aDestName = mDestFileName.substr(0, aDotPos);
	aDestName += StrFormat("_%d_", theIdx) + theName;
	ImageLib::Image anImage;
	anImage.mWidth = theImage->mWidth;
	anImage.mHeight = theImage->mHeight;
	anImage.mBits = theImage->GetBits();
	ImageLib::WritePNGImage(aDestName + ".png", &anImage);
	anImage.mBits = NULL;
	return GetFileName(aDestName);
}

void PIEffect::WriteValue2D(PIValue2D* theValue2D)
{
	int aKeyCount = theValue2D->mValuePoint2DVector.size();
	bool hasCurve = aKeyCount > 1 && theValue2D->mBezier.mControls != NULL;
	WriteShort(aKeyCount);
	if (aKeyCount > 1)
		WriteBool(hasCurve);
	int aCtlPoint = 0;
	for (int aKeyIdx = 0; aKeyIdx < aKeyCount; aKeyIdx++)
	{
		PIValuePoint2D* aValuePoint = &theValue2D->mValuePoint2DVector[aKeyIdx];
		WriteInt((int)aValuePoint->mTime);
		WriteFloat(aValuePoint->mValue.mX);
		WriteFloat(aValuePoint->mValue.mY);
		if (hasCurve)
		{
			if (aKeyIdx != 0)
			{
				WriteFloat(theValue2D->mBezier.mControls[aCtlPoint].mX - aValuePoint->mValue.mX);
				WriteFloat(theValue2D->mBezier.mControls[aCtlPoint].mY - aValuePoint->mValue.mY);
				aCtlPoint++;
			}
			else
			{
				WriteFloat(0);
				WriteFloat(0);
			}
			if (aKeyIdx != aKeyCount - 1)
			{
				WriteFloat(theValue2D->mBezier.mControls[aCtlPoint].mX - aValuePoint->mValue.mX);
				WriteFloat(theValue2D->mBezier.mControls[aCtlPoint].mY - aValuePoint->mValue.mY);
			}
			else
			{
				WriteFloat(0);
				WriteFloat(0);
			}
			aCtlPoint++;
		}
	}
}

void PIEffect::WriteValue(PIValue* theValue)
{
	int aKeyCount = theValue->mValuePointVector.size();
	bool hasCurve = aKeyCount > 1 && theValue->mBezier.mControls != NULL;
	uchar aFlags = std::min(aKeyCount, 7);
	if (hasCurve)
		aFlags |= 8;
	if (theValue->mValuePointVector.size())
	{
		if (theValue->mValuePointVector[0].mTime == 0)
			aFlags |= 0x10;
		if (theValue->mValuePointVector[0].mValue != 0)
		{
			if (theValue->mValuePointVector[0].mValue == 1)
				aFlags |= 0x40;
			else if (theValue->mValuePointVector[0].mValue == 2)
				aFlags |= 0x60;
		}
		else
			aFlags |= 0x20;
	}
	WriteByte(aFlags);
	if (aKeyCount >= 7)
		WriteShort(aKeyCount);
	int aCtlPoint = 0;
	for (int aKeyIdx = 0; aKeyIdx < (int)theValue->mValuePointVector.size(); aKeyIdx++)
	{
		PIValuePoint* aValuePoint = &theValue->mValuePointVector[aKeyIdx];
		if (aKeyIdx != 0 || (aFlags & 0x10) == 0)
			WriteFloat(aValuePoint->mTime);
		if (aKeyIdx != 0 || (aFlags & 0x60) == 0)
			WriteFloat(aValuePoint->mValue);
		if (hasCurve)
		{
			FPoint aPt(aValuePoint->mTime, aValuePoint->mValue);
			if (aKeyIdx != 0)
			{
				WriteFloat(theValue->mBezier.mControls[aCtlPoint].mX - aPt.mX);
				WriteFloat(theValue->mBezier.mControls[aCtlPoint].mY - aPt.mY);
				aCtlPoint++;
			}
			else
			{
				WriteFloat(0);
				WriteFloat(0);
			}
			if (aKeyIdx != (int)theValue->mValuePointVector.size() - 1)
			{
				WriteFloat(theValue->mBezier.mControls[aCtlPoint].mX - aPt.mX);
				WriteFloat(theValue->mBezier.mControls[aCtlPoint].mY - aPt.mY);
			}
			else
			{
				WriteFloat(0);
				WriteFloat(0);
			}
			aCtlPoint++;
		}
	}
}

void PIEffect::WriteEmitterType(PIEmitter* theEmitter)
{
	WriteInt(0);
	WriteString(theEmitter->mName);
	WriteBool(theEmitter->mKeepInOrder);
	WriteInt(0);
	WriteBool(theEmitter->mOldestInFront);
	WriteShort(theEmitter->mParticleDefVector.size());
	for (int aParticleIdx = 0; aParticleIdx < (int)theEmitter->mParticleDefVector.size(); aParticleIdx++)
	{
		PIParticleDef* aParticleDef = &theEmitter->mParticleDefVector[theEmitter->mOldestInFront ? theEmitter->mParticleDefVector.size() - aParticleIdx - 1 : aParticleIdx];
		WriteInt(0);
		WriteInt(0);
		WriteInt(0);
		WriteFloat(0);
		WriteInt(0);
		WriteInt(0);
		WriteInt(0);
		WriteInt(1);
		WriteInt(0);
		WriteInt(0);
		WriteInt(0);
		WriteInt(2);
		WriteInt(0);
		WriteInt(0);
		WriteInt(0);
		WriteInt(3);
		WriteBool(aParticleDef->mIntense);
		WriteBool(aParticleDef->mSingleParticle);
		WriteBool(aParticleDef->mPreserveColor);
		WriteBool(aParticleDef->mAttachToEmitter);
		WriteFloat(aParticleDef->mAttachVal);
		WriteBool(aParticleDef->mFlipHorz);
		WriteBool(aParticleDef->mFlipVert);
		WriteBool(aParticleDef->mAnimStartOnRandomFrame);
		WriteInt(aParticleDef->mRepeatColor);
		WriteInt(aParticleDef->mRepeatAlpha);
		WriteBool(aParticleDef->mLinkTransparencyToColor);
		WriteString(aParticleDef->mName);
		WriteBool(aParticleDef->mAngleAlignToMotion);
		WriteBool(aParticleDef->mAngleRandomAlign);
		WriteBool(aParticleDef->mAngleKeepAlignedToMotion);
		WriteInt(aParticleDef->mAngleValue);
		WriteInt(aParticleDef->mAngleAlignOffset);
		WriteInt(aParticleDef->mAnimSpeed);
		WriteBool(aParticleDef->mRandomGradientColor);
		WriteInt(0);
		WriteInt(aParticleDef->mTextureIdx);
		WriteShort(aParticleDef->mColor.mInterpolatorPointVector.size());
		for (int aColorIdx = 0; aColorIdx < (int)aParticleDef->mColor.mInterpolatorPointVector.size(); aColorIdx++)
		{
			PIInterpolatorPoint* aPoint = &aParticleDef->mColor.mInterpolatorPointVector[aColorIdx];
			WriteByte(aPoint->mValue >> 16);
			WriteByte(aPoint->mValue >> 8);
			WriteByte(aPoint->mValue);
			WriteFloat(aPoint->mTime);
		}
		WriteShort(aParticleDef->mAlpha.mInterpolatorPointVector.size());
		for (int anAlphaIdx = 0; anAlphaIdx < (int)aParticleDef->mAlpha.mInterpolatorPointVector.size(); anAlphaIdx++)
		{
			PIInterpolatorPoint* aPoint = &aParticleDef->mAlpha.mInterpolatorPointVector[anAlphaIdx];
			WriteByte(aPoint->mValue);
			WriteFloat(aPoint->mTime);
		}
		for (int aValIdx = 0; aValIdx < PIParticleDef::VALUE_EMISSION_ANGLE; aValIdx++)
			WriteValue(&aParticleDef->mValues[aValIdx]);
		WriteFloat(aParticleDef->mRefPointOfs.mX);
		WriteFloat(aParticleDef->mRefPointOfs.mY);
		WriteInt(0);
		WriteInt(0);
		WriteBool(aParticleDef->mLockAspect);
		WriteValue(&aParticleDef->mValues[PIParticleDef::VALUE_SIZE_Y]);
		WriteValue(&aParticleDef->mValues[PIParticleDef::VALUE_SIZE_Y_VARIATION]);
		WriteValue(&aParticleDef->mValues[PIParticleDef::VALUE_SIZE_Y_OVER_LIFE]);
		WriteInt(aParticleDef->mAngleRange);
		WriteInt(aParticleDef->mAngleOffset);
		WriteBool(aParticleDef->mGetColorFromLayer);
		WriteBool(aParticleDef->mUpdateColorFromLayer);
		WriteBool(aParticleDef->mUseEmitterAngleAndRange);
		WriteValue(&aParticleDef->mValues[PIParticleDef::VALUE_EMISSION_ANGLE]);
		WriteValue(&aParticleDef->mValues[PIParticleDef::VALUE_EMISSION_RANGE]);
		WriteInt(0);
		WriteValue(&aParticleDef->mValues[PIParticleDef::VALUE_EMISSION_RANGE]);
		WriteBool(aParticleDef->mUseKeyColorsOnly);
		WriteBool(aParticleDef->mUpdateTransparencyFromLayer);
		WriteBool(aParticleDef->mUseNextColorKey);
		WriteInt(aParticleDef->mNumberOfEachColor);
		WriteBool(aParticleDef->mGetTransparencyFromLayer);
	}
	WriteInt(999);
	for (int aValIdx = 0; aValIdx < PIEmitter::NUM_VALUES; aValIdx++)
		WriteValue(&theEmitter->mValues[aValIdx]);
	WriteInt(0);
	WriteInt(0);
}

void PIEffect::WriteEPoint(PIValue2D* theValue2D)
{
	WriteShort(theValue2D->mValuePoint2DVector.size());
	for (int i = 0; i < (int)theValue2D->mValuePoint2DVector.size(); i++)
	{
		PIValuePoint2D* aPoint = &theValue2D->mValuePoint2DVector[i];
		WriteInt(aPoint->mTime);
		WriteFloat(aPoint->mValue.mX);
		WriteFloat(aPoint->mValue.mY);
	}
}

bool PIEffect::SaveAsPPF(const std::string& theFileName, bool saveInitialState)
{
	mError.clear();
	mDestFileName = theFileName;
	mWriteFP = fopen(theFileName.c_str(), "wb");
	if (mWriteFP == NULL)
		return Fail("Unable to create file: " + theFileName);

	WriteString("PPF1");
	WriteInt(1);
	WriteString(mNotes);

	int anImageCount = 0;
	WriteShort(mDef->mTextureVector.size());
	for (int aTexIdx = 0; aTexIdx < (int)mDef->mTextureVector.size(); aTexIdx++)
	{
		PITexture* aTexture = mDef->mTextureVector[aTexIdx];
		int aRowCount = 1;
		bool hasPadding = false;
		std::string aFileName;
		if (aTexture->mImageVector.size() == 0)
		{
			aRowCount = aTexture->mImageStrip->mNumRows;
			aFileName = WriteImage(aTexture->mName, anImageCount++, aTexture->mImageStrip->Cast<DeviceImage>(), &hasPadding);
		}
		else
		{
			if (aTexture->mImageVector.size() == 1)
			{
				aFileName = WriteImage(aTexture->mName, anImageCount++, aTexture->mImageVector[0]->Cast<DeviceImage>(), &hasPadding);
			}
			else
			{
				if (mAutoPadImages)
				{
					for (int aCelIdx = 0; aCelIdx < aTexture->mNumCels; aCelIdx++)
					{
						DeviceImage* anImage = aTexture->mImageVector[aCelIdx]->Cast<DeviceImage>();
						uint32* aBits = anImage->GetBits();
						for (int x = 0; x < anImage->mWidth; x++)
						{
							hasPadding |= (aBits[x] & 0xFF000000) != 0;
							hasPadding |= (aBits[x + anImage->mWidth * (anImage->mHeight - 1)] & 0xFF000000) != 0;
						}
						for (int y = 1; y < anImage->mHeight - 1; y++)
						{
							hasPadding |= (aBits[anImage->mWidth * y] & 0xFF000000) != 0;
							hasPadding |= (aBits[anImage->mWidth * y + anImage->mWidth - 1] & 0xFF000000) != 0;
						}
					}
				}
				int aPadding = hasPadding ? 1 : 0;
				int aCelWidth = aTexture->mImageVector[0]->mWidth + aPadding * 2;
				int aCelHeight = aTexture->mImageVector[0]->mHeight + aPadding * 2;
				int aNumCols = aTexture->mNumCels;
				int aNumRows = 1;
				GetBestStripSize(aTexture->mNumCels, aCelWidth, aCelHeight, aNumCols, aNumRows);
				DeviceImage* aNewImage = new DeviceImage();
				aNewImage->Create(aNumCols * aCelWidth, aNumRows * aCelHeight);
				aNewImage->SetImageMode(true, true);
				{
					Graphics g(aNewImage);
					for (int i = 0; i < aTexture->mNumCels; i++)
						g.DrawImage(aTexture->mImageVector[i], aPadding + aCelWidth * (i % aNumCols), aPadding + aCelHeight * (i / aNumCols));
				}
				aNewImage->mNumCols = aNumCols;
				aNewImage->mNumRows = aNumRows;
				aRowCount = aNumRows;
				aFileName = WriteImage(aTexture->mName, anImageCount++, aNewImage, &hasPadding);
				delete aNewImage;
			}
		}
		WriteString(aTexture->mName);
		WriteShort(aTexture->mNumCels);
		WriteShort(aRowCount);
		WriteBool(hasPadding);
		WriteString(aFileName);
	}

	WriteShort(mDef->mEmitterVector.size());
	for (int anEmitterIdx = 0; anEmitterIdx < (int)mDef->mEmitterVector.size(); anEmitterIdx++)
		WriteEmitterType(mDef->mEmitterVector[anEmitterIdx]);

	WriteShort(mDef->mLayerDefVector.size());
	for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		WriteString(aLayerDef->mName);

		WriteShort(aLayerDef->mEmitterInstanceDefVector.size());
		for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayerDef->mEmitterInstanceDefVector.size(); anEmitterIdx++)
		{
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
			PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteFloat(0);
			WriteInt(0);
			WriteInt(0);
			WriteInt(anEmitterInstanceDef->mFramesToPreload);
			WriteInt(0);
			WriteString(anEmitterInstanceDef->mName);
			WriteInt(anEmitterInstanceDef->mEmitterGeom);
			WriteFloat(0);
			WriteFloat(0);
			WriteBool(anEmitterInstanceDef->mEmitterGeom == PIEmitterInstanceDef::GEOM_CIRCLE);
			WriteBool(anEmitterInstanceDef->mEmitIn);
			WriteBool(anEmitterInstanceDef->mEmitOut);
			WriteInt(anEmitterInstance->mTintColor.mRed);
			WriteInt(anEmitterInstance->mTintColor.mGreen);
			WriteInt(anEmitterInstance->mTintColor.mBlue);
			WriteInt(0);
			WriteInt(anEmitterInstanceDef->mEmitAtPointsNum);
			WriteInt(anEmitterInstanceDef->mEmitterDefIdx);
			WriteValue2D(&anEmitterInstanceDef->mPosition);
			WriteShort(anEmitterInstanceDef->mPoints.size());
			for (int aPointIdx = 0; aPointIdx < (int)anEmitterInstanceDef->mPoints.size(); aPointIdx++)
			{
				WriteFloat(0);
				WriteFloat(0);
				WriteEPoint(&anEmitterInstanceDef->mPoints[aPointIdx]);
			}
			for (int aValueIdx = 0; aValueIdx < PIEmitterInstanceDef::VALUE_SIZE_Y; aValueIdx++)
				WriteValue(&anEmitterInstanceDef->mValues[aValueIdx]);
			WriteInt(anEmitterInstanceDef->mEmitAtPointsNum2);
			WriteInt(0);
			WriteValue(&anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SIZE_Y]);
			WriteInt(0);
			WriteValue(&anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_UNKNOWN4]);
			DeviceImage* aMaskImage = anEmitterInstance->mMaskImage->Cast<DeviceImage>();
			if (aMaskImage != NULL)
			{
				WriteShort(1);
				std::string aFileName = WriteImage(anEmitterInstanceDef->mName, anImageCount++, aMaskImage, NULL);
				WriteString(aFileName);
				WriteBool(true);
				WriteString("");
			}
			else
			{
				WriteShort(0);
				WriteBool(false);
				WriteString("empty");
			}
			WriteInt(0);
			WriteInt(0);
			WriteBool(anEmitterInstanceDef->mInvertMask);
			WriteInt(0);
			WriteInt(0);
			WriteBool(anEmitterInstanceDef->mIsSuperEmitter);
			WriteShort(anEmitterInstanceDef->mFreeEmitterIndices.size());
			for (int aFreeEmitterIdx = 0; aFreeEmitterIdx < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); aFreeEmitterIdx++)
				WriteShort(anEmitterInstanceDef->mFreeEmitterIndices[aFreeEmitterIdx]);
			WriteInt(0);
			WriteFloat(0);
			WriteFloat(0);
		}

		WriteShort(aLayerDef->mDeflectorVector.size());
		for (int aDeflectorIdx = 0; aDeflectorIdx < (int)aLayerDef->mDeflectorVector.size(); aDeflectorIdx++)
		{
			PIDeflector* aDeflector = &aLayerDef->mDeflectorVector[aDeflectorIdx];
			WriteString(aDeflector->mName);
			WriteFloat(aDeflector->mBounce);
			WriteFloat(aDeflector->mHits);
			WriteFloat(aDeflector->mThickness);
			WriteBool(aDeflector->mVisible);
			WriteValue2D(&aDeflector->mPos);
			WriteShort(aDeflector->mPoints.size());
			for (int aPointIdx = 0; aPointIdx < (int)aDeflector->mPoints.size(); aPointIdx++)
			{
				WriteFloat(0);
				WriteFloat(0);
				WriteEPoint(&aDeflector->mPoints[aPointIdx]);
			}
			WriteValue(&aDeflector->mActive);
			WriteValue(&aDeflector->mAngle);
		}

		WriteShort(aLayerDef->mBlockerVector.size());
		for (int aBlockerIdx = 0; aBlockerIdx < (int)aLayerDef->mBlockerVector.size(); aBlockerIdx++)
		{
			PIBlocker* aBlocker = &aLayerDef->mBlockerVector[aBlockerIdx];
			WriteString(aBlocker->mName);
			WriteInt(0);
			WriteInt(0);
			WriteInt(0);
			WriteInt(0);
			WriteInt(0);
			WriteValue2D(&aBlocker->mPos);
			WriteShort(aBlocker->mPoints.size());
			for (int aPointIdx = 0; aPointIdx < (int)aBlocker->mPoints.size(); aPointIdx++)
			{
				WriteFloat(0);
				WriteFloat(0);
				WriteEPoint(&aBlocker->mPoints[aPointIdx]);
			}
			WriteValue(&aBlocker->mActive);
			WriteValue(&aBlocker->mAngle);
		}

		WriteValue2D(&aLayerDef->mOffset);
		WriteValue(&aLayerDef->mAngle);
		WriteString("");
		for (int i = 0; i < 32; i++)
			WriteByte(0);
		WriteShort(0);
		for (int i = 0; i < 36; i++)
			WriteByte(0);

		WriteShort(aLayerDef->mForceVector.size());
		for (int aForceIdx = 0; aForceIdx < (int)aLayerDef->mForceVector.size(); aForceIdx++)
		{
			PIForce* aForce = &aLayerDef->mForceVector[aForceIdx];
			WriteString(aForce->mName);
			WriteBool(aForce->mVisible);
			WriteValue2D(&aForce->mPos);
			WriteValue(&aForce->mActive);
			WriteValue(&aForce->mWidth);
			WriteValue(&aForce->mStrength);
			WriteValue(&aForce->mWidth);
			WriteValue(&aForce->mHeight);
			WriteValue(&aForce->mAngle);
			WriteValue(&aForce->mDirection);
		}
		for (int i = 0; i < 28; i++)
			WriteByte(0);
	}

	WriteInt(mBkgColor.mRed);
	WriteInt(mBkgColor.mGreen);
	WriteInt(mBkgColor.mBlue);
	WriteInt(0);
	WriteInt(0);
	WriteShort(mFramerate);
	WriteShort(0);
	WriteShort(0);
	WriteShort(0);
	WriteInt(mWidth);
	WriteInt(mHeight);
	WriteInt(0);
	WriteInt(0);
	WriteInt(0);
	WriteInt(0);
	WriteInt(0);
	WriteInt(mFirstFrameNum);
	WriteInt(mLastFrameNum);
	WriteString("");
	WriteByte(0);
	WriteShort(0);
	WriteShort(0);

	ResetAnim();
	if (mRandSeeds.size() > 0)
		mRand.SRand(mRandSeeds[0]);
	else
		mRand.SRand(0);
	mWantsSRand = false;
	if (saveInitialState)
	{
		Update();
		Buffer aStartupState;
		SaveState(aStartupState, true);
		WriteInt(aStartupState.GetDataLen());
		fwrite(aStartupState.GetDataPtr(), 1, aStartupState.GetDataLen(), mWriteFP);
	}
	else
		WriteInt(0);
	fclose(mWriteFP);
	return true;
}

FPoint PIEffect::GetEmitterPos(PIEmitterInstance* theEmitterInstance, bool doTransform)
{
	FPoint aPos = theEmitterInstance->mEmitterInstanceDef->mPosition.GetValueAt(mFrameNum);
	if (doTransform)
	{
		aPos = TransformFPoint(theEmitterInstance->mTransform, aPos);
		aPos = TransformFPoint(mEmitterTransform, aPos);
		aPos += theEmitterInstance->mOffset;
	}
	return aPos;
}

void PIEffect::WriteToCache()
{
	if (!gSexyCache.Connected())
		return;

	void* aPtr = gSexyCache.AllocSetData(GetAppFullPath(mSrcFileName), "PIEffect0", 4);
	if (aPtr)
	{
		gSexyCache.SetData(aPtr);
		gSexyCache.SetFileDeps(GetAppFullPath(mSrcFileName), "PIEffect0", GetAppFullPath(mSrcFileName));
		gSexyCache.FreeSetData(aPtr);
	}
}

bool PIEffect::CheckCache()
{
	return gSexyCache.CheckData(GetAppFullPath(mSrcFileName), "PIEffect0");
}

void PIEffect::DetermineGroupFlags()
{
	for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayer->mEmitterInstanceVector.size(); anEmitterIdx++)
		{
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
			PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];
			if (anEmitterInstanceDef->mIsSuperEmitter)
			{
				for (int aFreeEmitterIdx = 0; aFreeEmitterIdx < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); aFreeEmitterIdx++)
				{
					PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mFreeEmitterIndices[aFreeEmitterIdx]];
					for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
					{
						PIParticleDef* aParticleDef = &anEmitter->mParticleDefVector[aParticleDefIdx];
						anEmitterInstance->mParticleGroup.mHasColorSampling |= aParticleDef->mUpdateColorFromLayer | aParticleDef->mUpdateTransparencyFromLayer;
						anEmitterInstance->mParticleGroup.mHasVelocityEffectors |= aLayer->mLayerDef->mForceVector.size() > 0 || aLayer->mLayerDef->mDeflectorVector.size() > 0;
						anEmitterInstance->mParticleGroup.mHasAlignToMotion |= aParticleDef->mAngleAlignToMotion;
						anEmitterInstance->mParticleGroup.mHasIntense |= aParticleDef->mIntense;
						anEmitterInstance->mParticleGroup.mHasPreserveColor |= aParticleDef->mPreserveColor;
						anEmitterInstance->mParticleGroup.mHasSingleParticles |= aParticleDef->mSingleParticle;
						anEmitterInstance->mParticleGroup.mHasAttachToEmitters |= aParticleDef->mAttachToEmitter;
						PITexture* aTexture = mDef->mTextureVector[aParticleDef->mTextureIdx];
						anEmitterInstance->mParticleGroup.mHasImageCycle |= aParticleDef->mAnimSpeed != -1 && aTexture->mNumCels > 1;
					}
				}
			}
			else
			{
				PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
				for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
				{
					PIParticleDef* aParticleDef = &anEmitter->mParticleDefVector[aParticleDefIdx];
					anEmitterInstance->mParticleGroup.mHasColorSampling |= aParticleDef->mUpdateColorFromLayer | aParticleDef->mUpdateTransparencyFromLayer;
					anEmitterInstance->mParticleGroup.mHasVelocityEffectors |= aLayer->mLayerDef->mForceVector.size() > 0 || aLayer->mLayerDef->mDeflectorVector.size() > 0;
					anEmitterInstance->mParticleGroup.mHasAlignToMotion |= aParticleDef->mAngleAlignToMotion;
					anEmitterInstance->mParticleGroup.mHasIntense |= aParticleDef->mIntense;
					anEmitterInstance->mParticleGroup.mHasPreserveColor |= aParticleDef->mPreserveColor;
					anEmitterInstance->mParticleGroup.mHasSingleParticles |= aParticleDef->mSingleParticle;
					anEmitterInstance->mParticleGroup.mHasAttachToEmitters |= aParticleDef->mAttachToEmitter;
					PITexture* aTexture = mDef->mTextureVector[aParticleDef->mTextureIdx];
					anEmitterInstance->mParticleGroup.mHasImageCycle |= aParticleDef->mAnimSpeed != -1 && aTexture->mNumCels > 1;
				}
			}
		}
	}
}

void PIEffect::ResetAnim()
{
	mFrameNum = 0;
	for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayer->mEmitterInstanceVector.size(); anEmitterIdx++)
		{
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
			PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];

			PIFreeEmitterInstance* aChildEmitterInstance = (PIFreeEmitterInstance*)anEmitterInstance->mSuperEmitterGroup.mHead;
			while (aChildEmitterInstance != NULL)
			{
				PIFreeEmitterInstance* aNext = (PIFreeEmitterInstance*)aChildEmitterInstance->mNext;
				PIParticleInstance* aParticle = aChildEmitterInstance->mEmitter.mParticleGroup.mHead;
				while (aParticle != NULL)
				{
					PIParticleInstance* aNextParticle = aParticle->mNext;
					mParticlePool.Free(aParticle);
					aParticle = aNextParticle;
				}
				mFreeEmitterPool.Free(aChildEmitterInstance);
				aChildEmitterInstance = aNext;
			}
			anEmitterInstance->mSuperEmitterGroup.mHead = NULL;
			anEmitterInstance->mSuperEmitterGroup.mTail = NULL;
			anEmitterInstance->mSuperEmitterGroup.mCount = 0;

			PIParticleInstance* aParticle = anEmitterInstance->mParticleGroup.mHead;
			while (aParticle != NULL)
			{
				PIParticleInstance* aNext = aParticle->mNext;
				mParticlePool.Free(aParticle);
				aParticle = aNext;
			}
			anEmitterInstance->mParticleGroup.mHead = NULL;
			anEmitterInstance->mParticleGroup.mTail = NULL;
			anEmitterInstance->mParticleGroup.mCount = 0;

			for (int i = 0; i < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); i++)
				anEmitterInstance->mSuperEmitterParticleDefInstanceVector[i].Reset();

			PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
			for (int i = 0; i < (int)anEmitter->mParticleDefVector.size(); i++)
				anEmitterInstance->mParticleDefInstanceVector[i].Reset();

			anEmitterInstance->mWithinLifeFrame = true;
			anEmitterInstance->mWasActive = false;
		}
	}
	mCurNumEmitters = 0;
	mCurNumParticles = 0;
	mLastDrawnPixelCount = 0;
	mWantsSRand = true;
}

void PIEffect::CalcParticleTransformSimple(PILayer* theLayer, PIEmitterInstance* theEmitterInstance, PIEmitter* theEmitter, PIParticleDef* theParticleDef, PIParticleGroup* theParticleGroup, PIParticleInstance* theParticleInstance, float theScaleX, float theScaleY)
{
	float aSizeX = theScaleX;
	float aSizeY = theScaleY;
	SimpleMatrix aMatrix;
	FPoint aPos;
	PITextureChunk* aChunk = &theParticleDef->mTextureChunkVector[theParticleInstance->mImgIdx];
	theParticleInstance->mTextureChunk = aChunk;
	float aScaleX = std::max(aSizeX * theParticleInstance->mSrcSizeXMult, 1.5f);
	float aScaleY = std::max(aSizeY * theParticleInstance->mSrcSizeYMult, 1.5f);
	float aZoom = theParticleInstance->mZoom;
	aScaleY *= aChunk->mScaleYFactor;
	aScaleX *= aChunk->mScaleXFactor;
	SimpleMatrix& aTransform = theParticleInstance->mTransform;
	if (aZoom != 1.0f)
	{
		float aSin = sinf(theParticleInstance->mImgAngle) * aZoom;
		float aCos = cosf(theParticleInstance->mImgAngle) * aZoom;
		float aRefX = aChunk->mRefOfsX;
		float aRefY = aChunk->mRefOfsY;
		aTransform.a = aCos * aScaleX;
		aTransform.b = aSin * aScaleX;
		aTransform.c = -aSin * aScaleY;
		aTransform.d = aCos * aScaleY;
		aTransform.tx = (theParticleInstance->mPos.mX + aScaleX * aRefX) * aZoom;
		aTransform.ty = (theParticleInstance->mPos.mY + aScaleY * aRefY) * aZoom;
	}
	else
	{
		float aSin = sinf(theParticleInstance->mImgAngle);
		float aCos = cosf(theParticleInstance->mImgAngle);
		float aRefX = aChunk->mRefOfsX;
		float aRefY = aChunk->mRefOfsY;
		aTransform.a = aCos * aScaleX;
		aTransform.b = aSin * aScaleX;
		aTransform.c = -aSin * aScaleY;
		aTransform.d = aCos * aScaleY;
		aTransform.tx = theParticleInstance->mPos.mX + aScaleX * aRefX;
		aTransform.ty = theParticleInstance->mPos.mY + aScaleY * aRefY;
	}
	aPos = theParticleInstance->mEmittedPos;
	aTransform.Translate(aPos.mX + theLayer->mCurOffset.mX, aPos.mY + theLayer->mCurOffset.mY);
	if (theLayer->mCurAngle != 0)
		aTransform.RotateRad(theLayer->mCurAngle);
}

void PIEffect::Draw(Graphics* g)
{
	Color anOldColor = mColor;
	g->SetColor(mColor);
	mColor = g->GetFinalColor();
	gDrawBatcher.Setup(g);

	mDrawTransformSimple = mDrawTransform.m00 != 1 || mDrawTransform.m10 != 0 || mDrawTransform.m01 != 0 ||
		mDrawTransform.m11 != 1 || mDrawTransform.m02 != 0 || mDrawTransform.m12 != 0;
	mHasDrawTransform = mDrawTransform.m10 != 0 || mDrawTransform.m01 != 0;
	if (!mHasDrawTransform)
	{
		gDrawBatcher.mCurTransX += mDrawTransform.m02;
		gDrawBatcher.mCurTransY += mDrawTransform.m12;
	}

	mLastDrawnPixelCount = 0;
	for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
	{
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		if (aLayer->mVisible)
			DrawLayer(g, aLayer);
	}

	if (mDebug)
	{
		g->PushState();
		g->SetColor(Color::Black);
		g->FillRect(-4, -4, 8, 8);
		g->SetColor(Color::White);
		g->FillRect(-3, -3, 6, 6);
		g->PopState();
	}

	gDrawBatcher.FlushTriQueue();
	if (!mHasDrawTransform)
	{
		gDrawBatcher.mCurTransX -= mDrawTransform.m02;
		gDrawBatcher.mCurTransY -= mDrawTransform.m12;
	}
	mColor = anOldColor;
	mLastDrawnPixelCount = (int)(GetMatrixScale(mDrawTransform) * mLastDrawnPixelCount);
}

bool PIEffect::IsActive()
{
	for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
	{
		PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
		PILayer* aLayer = &mLayerVector[aLayerIdx];
		if (!aLayer->mVisible)
			continue;
		for (int anEmitterIdx = 0; anEmitterIdx < (int)aLayer->mEmitterInstanceVector.size(); anEmitterIdx++)
		{
			PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterIdx];
			PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterIdx];
			if (anEmitterInstance->mVisible)
			{
				if (anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE].GetNextKeyframeTime(mFrameNum) >= mFrameNum)
					return true;
				if (anEmitterInstance->mWithinLifeFrame)
					return true;
				if (anEmitterInstance->mSuperEmitterGroup.mHead != NULL)
					return true;
				if (anEmitterInstance->mParticleGroup.mHead != NULL)
					return true;
			}
		}
	}
	return false;
}

void PIEffect::Update()
{
	if (mError.length() != 0)
		return;
	mUpdateCnt++;
	if (mFrameTime == gSexyAppBase->mFrameTime * 2 && mUpdateCnt % 2 == 0)
		return;
	bool isFirstFrame = mFrameNum == 0;
	if (mWantsSRand)
	{
		if (mRandSeeds.size())
			mRand.SRand(mRandSeeds[Rand() % mRandSeeds.size()]);
		else
			mRand.SRand(Rand());
		mWantsSRand = false;
	}
	if (isFirstFrame && mStartupState.GetDataLen() != 0)
	{
		mStartupState.SeekFront();
		LoadState(mStartupState, true);
		mWantsSRand = false;
		return;
	}
	bool doOneFrame = true;
	while (mFrameNum < mFirstFrameNum || doOneFrame)
	{
		doOneFrame = false;
		mCurNumEmitters = 0;
		mCurNumParticles = 0;
		float anUpdateRate = 1000.0f / (mFrameTime * mAnimSpeed);
		int aPrevFrameI = (int)mFrameNum;
		if (isFirstFrame)
			mFrameNum += 0.0001f;
		else
			mFrameNum += mFramerate / anUpdateRate;
		mIsNewFrame = (int)mFrameNum != aPrevFrameI;
		for (int aLayerIdx = 0; aLayerIdx < (int)mDef->mLayerDefVector.size(); aLayerIdx++)
		{
			PILayerDef* aLayerDef = &mDef->mLayerDefVector[aLayerIdx];
			PILayer* aLayer = &mLayerVector[aLayerIdx];
			aLayer->mCurOffset = aLayerDef->mOffset.GetValueAt(mFrameNum) - aLayerDef->mOrigOffset;
			aLayer->mCurAngle = -DegToRad(aLayerDef->mAngle.GetValueAt(mFrameNum));
			if (!aLayer->mVisible)
				continue;
			for (int aDeflectorIdx = 0; aDeflectorIdx < (int)aLayerDef->mDeflectorVector.size(); aDeflectorIdx++)
			{
				PIDeflector* aDeflector = &aLayerDef->mDeflectorVector[aDeflectorIdx];
				SexyTransform2D aTransform;
				float aDeflectorAng = aDeflector->mAngle.GetValueAt(mFrameNum);
				if (aDeflectorAng != 0)
					aTransform.RotateDeg(aDeflectorAng);
				FPoint aDeflectorPos = aDeflector->mPos.GetValueAt(mFrameNum);
				aTransform.Translate(aDeflectorPos.mX, aDeflectorPos.mY);
				FPoint anOffset = aLayerDef->mOffset.GetValueAt(mFrameNum);
				aTransform.Translate(anOffset.mX, anOffset.mY);
				float anAngle = aLayerDef->mAngle.GetValueAt(mFrameNum);
				if (anAngle != 0)
					aTransform.RotateDeg(anAngle);
				aTransform = mDrawTransform * aTransform;
				for (int i = 0; i < (int)aDeflector->mPoints.size(); i++)
					aDeflector->mCurPoints[i] = TransformFPoint(aTransform, aDeflector->mPoints[i].GetValueAt(mFrameNum));
			}
			for (int aForceIdx = 0; aForceIdx < (int)aLayerDef->mForceVector.size(); aForceIdx++)
			{
				PIForce* aForce = &aLayerDef->mForceVector[aForceIdx];
				SexyTransform2D aTransform;
				aTransform.Scale(aForce->mWidth.GetValueAt(mFrameNum) / 2, aForce->mHeight.GetValueAt(mFrameNum) / 2);
				float aForceAngle = aForce->mAngle.GetValueAt(mFrameNum);
				if (aForceAngle != 0)
					aTransform.RotateDeg(aForceAngle);
				FPoint aForcePos = aForce->mPos.GetValueAt(mFrameNum);
				aTransform.Translate(aForcePos.mX, aForcePos.mY);
				FPoint anOffset = aLayerDef->mOffset.GetValueAt(mFrameNum);
				aTransform.Translate(anOffset.mX, anOffset.mY);
				float anAngle = aLayerDef->mAngle.GetValueAt(mFrameNum);
				if (anAngle != 0)
					aTransform.RotateDeg(anAngle);
				aTransform = mDrawTransform * aTransform;
				FPoint aPoints[5] = { FPoint(-1, -1), FPoint(1, -1), FPoint(1, 1), FPoint(-1, 1), FPoint(0, 0) };
				for (int aPtIdx = 0; aPtIdx < 5; aPtIdx++)
					aForce->mCurPoints[aPtIdx] = TransformFPoint(aTransform, aPoints[aPtIdx]);
			}
			for (int anEmitterInstanceIdx = 0; anEmitterInstanceIdx < (int)aLayer->mEmitterInstanceVector.size(); anEmitterInstanceIdx++)
			{
				PIEmitterInstanceDef* anEmitterInstanceDef = &aLayerDef->mEmitterInstanceDefVector[anEmitterInstanceIdx];
				PIEmitterInstance* anEmitterInstance = &aLayer->mEmitterInstanceVector[anEmitterInstanceIdx];
				int anEmitterCount = 0;
				int aParticleCount = 0;
				int anIterationsLeft = 1;
				anEmitterInstance->mTintColorI = anEmitterInstance->mTintColor.ToInt();
				anEmitterInstanceDef->mCurAngle = DegToRad(anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ANGLE].GetValueAt(mFrameNum));
				while (anEmitterInstance->mVisible && anIterationsLeft > 0)
				{
					anEmitterCount = 0;
					aParticleCount = 0;
					anIterationsLeft--;
					bool isActive = anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE].GetLastKeyframe(mFrameNum) > 0.99f;
					if (!isActive)
						anIterationsLeft = 0;
					else if (!anEmitterInstance->mWasActive)
						anIterationsLeft += anEmitterInstanceDef->mFramesToPreload * anUpdateRate / mFramerate;
					anEmitterInstance->mWasActive = isActive;
					float aFirstTime = anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE].GetNextKeyframeTime(0);
					float aLastTime = anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE].GetLastKeyframeTime(mLastFrameNum + 1.0f);
					float aLastValue = anEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_ACTIVE].GetLastKeyframe(mLastFrameNum + 1.0f);
					anEmitterInstance->mWithinLifeFrame = mFrameNum >= aFirstTime && (mFrameNum < aLastTime || aLastValue > 0.99f) && (mEmitAfterTimeline || mFrameNum < mLastFrameNum);
					if (isActive || anEmitterInstanceDef->mIsSuperEmitter && anEmitterInstance->mWithinLifeFrame)
						anEmitterCount++;
					if (anEmitterInstanceDef->mIsSuperEmitter)
					{
						for (int aFreeEmitterIdx = 0; aFreeEmitterIdx < (int)anEmitterInstanceDef->mFreeEmitterIndices.size(); aFreeEmitterIdx++)
						{
							PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mFreeEmitterIndices[aFreeEmitterIdx]];
							float anEmitterUpdateRate = 1000.0f / (mFrameTime * mAnimSpeed);
							float aWeightMult = (1.0f + (mFramerate - 100.0f) * 0.0005f) / anEmitterUpdateRate;
							float aSpinMult = DegToRad(1.0f / anEmitterUpdateRate);
							anEmitter->mCurWeight = aWeightMult * 100.0f * anEmitter->mValues[PIEmitter::VALUE_WEIGHT].GetValueAt(mFrameNum);
							anEmitter->mCurSpin = -(aSpinMult * anEmitter->mValues[PIEmitter::VALUE_SPIN].GetValueAt(mFrameNum));
							anEmitter->mCurMotionRand = anEmitter->mValues[PIEmitter::VALUE_MOTION_RAND].GetValueAt(mFrameNum);
							UpdateParticleDef(aLayer, anEmitter, anEmitterInstance, NULL, &anEmitterInstance->mSuperEmitterParticleDefInstanceVector[aFreeEmitterIdx], &anEmitterInstance->mSuperEmitterGroup, NULL);
						}
						UpdateParticleGroup(aLayer, anEmitterInstance, &anEmitterInstance->mSuperEmitterGroup);
						PIFreeEmitterInstance* aChildEmitterInstance = (PIFreeEmitterInstance*)anEmitterInstance->mSuperEmitterGroup.mHead;
						while (aChildEmitterInstance != NULL)
						{
							PIFreeEmitterInstance* aNext = (PIFreeEmitterInstance*)aChildEmitterInstance->mNext;
							PIEmitter* anEmitter = aChildEmitterInstance->mEmitterSrc;
							for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
								UpdateParticleDef(aLayer, anEmitter, anEmitterInstance, &anEmitter->mParticleDefVector[aParticleDefIdx], &aChildEmitterInstance->mEmitter.mParticleDefInstanceVector[aParticleDefIdx], &aChildEmitterInstance->mEmitter.mParticleGroup, aChildEmitterInstance);
							UpdateParticleGroup(aLayer, anEmitterInstance, &aChildEmitterInstance->mEmitter.mParticleGroup);
							aParticleCount += aChildEmitterInstance->mEmitter.mParticleGroup.mCount;
							anEmitterCount++;
							aChildEmitterInstance = aNext;
						}
					}
					else
					{
						PIEmitter* anEmitter = mDef->mEmitterVector[anEmitterInstanceDef->mEmitterDefIdx];
						float anEmitterUpdateRate = 1000.0f / (mFrameTime * mAnimSpeed);
						float aWeightMult = (1.0f + (mFramerate - 100.0f) * 0.0005f) / anEmitterUpdateRate;
						float aSpinMult = DegToRad(1.0f / anEmitterUpdateRate);
						anEmitter->mCurWeight = aWeightMult * 100.0f * anEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_WEIGHT].GetValueAt(mFrameNum);
						anEmitter->mCurSpin = -(aSpinMult * anEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_SPIN].GetValueAt(mFrameNum));
						anEmitter->mCurMotionRand = anEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_MOTION_RAND].GetValueAt(mFrameNum);
						for (int aParticleDefIdx = 0; aParticleDefIdx < (int)anEmitter->mParticleDefVector.size(); aParticleDefIdx++)
							UpdateParticleDef(aLayer, anEmitter, anEmitterInstance, &anEmitter->mParticleDefVector[aParticleDefIdx], &anEmitterInstance->mParticleDefInstanceVector[aParticleDefIdx], &anEmitterInstance->mParticleGroup, NULL);
						UpdateParticleGroup(aLayer, anEmitterInstance, &anEmitterInstance->mParticleGroup);
						aParticleCount += anEmitterInstance->mParticleGroup.mCount;
					}
				}
				mCurNumEmitters += anEmitterCount;
				mCurNumParticles += aParticleCount;
			}
		}
		isFirstFrame = false;
	}
}

void PIEffect::ReadValue2D(PIValue2D* theValue2D)
{
	int aKeyCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	std::vector<float> aTimes;
	std::vector<FPoint> aPoints;
	std::vector<FPoint> aControlPoints;
	bool hasCurve = false;
	if (mIsPPF && aKeyCount > 1)
		hasCurve = *(uchar*)GetData(this, &mBufTemp, 1) != 0;
	for (int aKeyIdx = 0; aKeyIdx < aKeyCount; aKeyIdx++)
	{
		ExpectCmd("CKey");
		float aTime = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aTimes.push_back(aTime);
		FPoint aPt;
		aPt.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		aPt.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		aPoints.push_back(aPt);
		if (!mIsPPF || hasCurve)
		{
			FPoint aControlPt1;
			aControlPt1.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aControlPt1.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			if (aKeyIdx > 0)
				aControlPoints.push_back(aPt + aControlPt1);
			FPoint aControlPt2;
			aControlPt2.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aControlPt2.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aControlPoints.push_back(aPt + aControlPt2);
		}
		if (!mIsPPF)
		{
			int aFlags1 = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			int aFlags2 = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			hasCurve |= (aFlags2 & 1) == 0;
		}
		PIValuePoint2D aValuePoint2D;
		aValuePoint2D.mValue = aPt;
		aValuePoint2D.mTime = aTime;
		theValue2D->mValuePoint2DVector.push_back(aValuePoint2D);
	}
	if (hasCurve && aKeyCount > 1)
		theValue2D->mBezier.Init(&aPoints[0], &aControlPoints[0], &aTimes[0], aKeyCount);
}

void PIEffect::ReadValue(PIValue* theValue)
{
	std::vector<float> aTimes;
	std::vector<FPoint> aPoints;
	std::vector<FPoint> aControlPoints;
	uchar aFlags = mIsPPF ? *(uchar*)GetData(this, &mBufTemp, 1) : 0;
	int aDataCount = aFlags & 7;
	if (!mIsPPF || aDataCount == 7)
		aDataCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	bool hasCurve = false;
	if (aDataCount > 1)
		hasCurve |= (aFlags & 8) != 0;
	theValue->mValuePointVector.resize(aDataCount);
	for (int aDataIdx = 0; aDataIdx < aDataCount; aDataIdx++)
	{
		bool okay = true;
		std::string aCmd;
		if (!mIsPPF)
		{
			aCmd = ReadStringS();
			okay = (aCmd == "CDataKey") || (aCmd == "CDataOverLifeKey");
		}
		if (okay)
		{
			float aTime;
			if ((aFlags & 0x10) != 0 && aDataIdx == 0)
				aTime = 0;
			else if (aCmd == "CDataKey")
				aTime = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
			else
				aTime = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			aTimes.push_back(aTime);
			float aValue;
			if (aDataIdx != 0 || (aFlags & 0x60) == 0)
				aValue = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			else if ((aFlags & 0x60) == 0x20)
				aValue = 0;
			else if ((aFlags & 0x60) == 0x40)
				aValue = 1;
			else
				aValue = 2;
			FPoint aPt;
			aPt.mX = aTime;
			aPt.mY = aValue;
			aPoints.push_back(aPt);
			if (!mIsPPF || hasCurve)
			{
				FPoint aControlPt1;
				aControlPt1.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				aControlPt1.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				if (aDataIdx > 0)
					aControlPoints.push_back(aPt + aControlPt1);
				FPoint aControlPt2;
				aControlPt2.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				aControlPt2.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
				aControlPoints.push_back(aPt + aControlPt2);
			}
			if (!mIsPPF)
			{
				int aFlags1 = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
				int aFlags2 = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
				hasCurve |= (aFlags2 & 1) == 0;
			}
			PIValuePoint& aValuePoint = theValue->mValuePointVector[aDataIdx];
			aValuePoint.mValue = aPt.mY;
			aValuePoint.mTime = aTime;
		}
		else
			Fail("CDataKey or CDataOverLifeKey expected");
	}
	if (!hasCurve && theValue->mValuePointVector.size() == 2 && theValue->mValuePointVector[0].mValue == theValue->mValuePointVector[1].mValue)
		theValue->mValuePointVector.pop_back();
	if (aDataCount > 1 && hasCurve)
		theValue->mBezier.Init(&aPoints[0], &aControlPoints[0], &aTimes[0], aDataCount);
}

FPoint PIEffect::GetGeomPos(PIEmitterInstance* theEmitterInstance, PIParticleInstance* theParticleInstance, float* theTravelAngle, bool* isMaskedOut)
{
	FPoint aPos;
	PIEmitterInstanceDef* anEmitterInstanceDef = theEmitterInstance->mEmitterInstanceDef;
	switch (anEmitterInstanceDef->mEmitterGeom)
	{
	case PIEmitterInstanceDef::GEOM_LINE:
		if (anEmitterInstanceDef->mPoints.size() >= 2)
		{
			int aTotalLengthSq = 0;
			for (int i = 0; i < (int)anEmitterInstanceDef->mPoints.size() - 1; i++)
			{
				FPoint aPt1 = anEmitterInstanceDef->mPoints[i].GetValueAt(mFrameNum);
				FPoint aPt2 = anEmitterInstanceDef->mPoints[i + 1].GetValueAt(mFrameNum);
				FPoint aPtDiff = aPt2 - aPt1;
				float aLenSq = aPtDiff.mX * aPtDiff.mX + aPtDiff.mY * aPtDiff.mY;
				aTotalLengthSq += aLenSq;
			}
			float aWantLenSq;
			if (anEmitterInstanceDef->mEmitAtPointsNum)
			{
				int aPointIdx = theParticleInstance->mNum % anEmitterInstanceDef->mEmitAtPointsNum;
				aWantLenSq = (float)(aPointIdx * aTotalLengthSq) / (float)(anEmitterInstanceDef->mEmitAtPointsNum - 1);
			}
			else
				aWantLenSq = GetRandFloatU() * aTotalLengthSq;
			int aStartIdx = 0;
			float aPct = 0;
			aTotalLengthSq = 0;
			for (int i = 0; i < (int)anEmitterInstanceDef->mPoints.size() - 1; i++)
			{
				FPoint aPt1 = anEmitterInstanceDef->mPoints[i].GetValueAt(mFrameNum);
				FPoint aPt2 = anEmitterInstanceDef->mPoints[i + 1].GetValueAt(mFrameNum);
				FPoint aPtDiff = aPt2 - aPt1;
				float aLenSq = aPtDiff.mX * aPtDiff.mX + aPtDiff.mY * aPtDiff.mY;
				if (aWantLenSq >= aTotalLengthSq && aWantLenSq <= aTotalLengthSq + aLenSq)
				{
					aPct = (aWantLenSq - aTotalLengthSq) / aLenSq;
					aStartIdx = i;
					break;
				}
				aTotalLengthSq += aLenSq;
			}
			FPoint aPt1 = anEmitterInstanceDef->mPoints[aStartIdx].GetValueAt(mFrameNum);
			FPoint aPt2 = anEmitterInstanceDef->mPoints[aStartIdx + 1].GetValueAt(mFrameNum);
			FPoint aPtDiff = aPt2 - aPt1;
			aPos = aPt1 * (1.0f - aPct) + aPt2 * aPct;
			float aSign = anEmitterInstanceDef->mEmitIn ? (anEmitterInstanceDef->mEmitOut ? GetRandSign() : -1) : 1;
			if (theTravelAngle)
			{
				float anAngleChange = atan2f(aPtDiff.mY, aPtDiff.mX) + 3.14159f / 2 + aSign * 3.14159f / 2;
				*theTravelAngle += anAngleChange;
			}
		}
		break;
	case PIEmitterInstanceDef::GEOM_ECLIPSE:
	{
		float aXRad = theEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum);
		float aYRad = theEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_YRADIUS].GetValueAt(mFrameNum);
		float anAng;
		if (anEmitterInstanceDef->mEmitAtPointsNum)
		{
			int aPointIdx = theParticleInstance->mNum % anEmitterInstanceDef->mEmitAtPointsNum;
			anAng = (aPointIdx * 3.14159f * 2) / anEmitterInstanceDef->mEmitAtPointsNum;
			if (anAng > 3.14159f)
				anAng -= 3.14159f * 2;
		}
		else
			anAng = GetRandFloat() * 3.14159f;
		if (aXRad > aYRad)
		{
			float aFavorSidesFactor = 1.0f + (aXRad / aYRad - 1.0f) * 0.3f;
			if (anAng < -3.14159f / 2)
				anAng = 3.14159f + pow((anAng + 3.14159f) / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
			else if (anAng < 0)
				anAng = -pow(-anAng / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
			else if (anAng < 3.14159f / 2)
				anAng = pow(anAng / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
			else
				anAng = 3.14159f - pow((3.14159f - anAng) / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
		}
		else if (aYRad > aXRad)
		{
			float aFavorSidesFactor = 1.0f + (aYRad / aXRad - 1.0f) * 0.3f;
			if (anAng < -3.14159f / 2)
				anAng = -3.14159f / 2 - pow((-3.14159f / 2 - anAng) / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
			else if (anAng < 0)
				anAng = -3.14159f / 2 + pow((anAng + 3.14159f / 2) / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
			else if (anAng < 3.14159f / 2)
				anAng = 3.14159f / 2 - pow((3.14159f / 2 - anAng) / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
			else
				anAng = 3.14159f / 2 + pow((anAng - 3.14159f / 2) / (3.14159f / 2), aFavorSidesFactor) * (3.14159f / 2);
		}
		aPos = FPoint(cos(anAng) * aXRad, sin(anAng) * aYRad);
		if (theTravelAngle)
		{
			float aSign = anEmitterInstanceDef->mEmitIn ? (anEmitterInstanceDef->mEmitOut ? GetRandSign() : -1) : 1;
			float anAngleChange = anAng + aSign * (3.14159f / 2);
			*theTravelAngle += anAngleChange;
		}
		break;
	}
	case PIEmitterInstanceDef::GEOM_AREA:
	{
		float aW = theEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum);
		float aH = theEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_YRADIUS].GetValueAt(mFrameNum);
		if (anEmitterInstanceDef->mEmitAtPointsNum)
		{
			float aPointIdxX = theParticleInstance->mNum % anEmitterInstanceDef->mEmitAtPointsNum;
			float aPointIdxY = theParticleInstance->mNum / anEmitterInstanceDef->mEmitAtPointsNum % anEmitterInstanceDef->mEmitAtPointsNum2;
			if (anEmitterInstanceDef->mEmitAtPointsNum > 1)
				aPos.mX = (aPointIdxX / (anEmitterInstanceDef->mEmitAtPointsNum - 1) - 0.5) * aW;
			if (anEmitterInstanceDef->mEmitAtPointsNum2 > 1)
				aPos.mY = (aPointIdxY / (anEmitterInstanceDef->mEmitAtPointsNum2 - 1) - 0.5) * aH;
		}
		else
			aPos = FPoint(aW / 2 * GetRandFloat(), aH / 2 * GetRandFloat());
		if ((Image*)theEmitterInstance->mMaskImage != NULL && isMaskedOut)
		{
			float aXPct = aPos.mX / aW + 0.5f;
			float aYPct = aPos.mY / aH + 0.5f;
			int anImgW = theEmitterInstance->mMaskImage->mWidth;
			int anImgH = theEmitterInstance->mMaskImage->mHeight;
			int aCheckX = std::min((int)(aXPct * anImgW), anImgW - 1);
			int aCheckY = std::min((int)(aYPct * anImgH), anImgH - 1);
			uint32* aBits = theEmitterInstance->mMaskImage->Cast<MemoryImage>()->GetBits();
			if (((aBits[aCheckX + aCheckY * anImgW] & 0x80000000) == 0) != anEmitterInstanceDef->mInvertMask)
				*isMaskedOut = true;
		}
		break;
	}
	case PIEmitterInstanceDef::GEOM_CIRCLE:
	{
		float aRad = theEmitterInstance->mEmitterInstanceDef->mValues[PIEmitterInstanceDef::VALUE_XRADIUS].GetValueAt(mFrameNum);
		float anAng;
		if (anEmitterInstanceDef->mEmitAtPointsNum)
		{
			int aPointIdx = theParticleInstance->mNum % anEmitterInstanceDef->mEmitAtPointsNum;
			anAng = (aPointIdx * 3.14159f * 2) / anEmitterInstanceDef->mEmitAtPointsNum;
		}
		else
			anAng = GetRandFloat() * 3.14159f;
		aPos = FPoint(cos(anAng) * aRad, sin(anAng) * aRad);
		if (theTravelAngle)
		{
			float aSign = anEmitterInstanceDef->mEmitIn ? (anEmitterInstanceDef->mEmitOut ? GetRandSign() : -1) : 1;
			float anAngleChange = anAng + aSign * (3.14159f / 2);
			*theTravelAngle += anAngleChange;
		}
		break;
	}
	}
	aPos += GetEmitterPos(theEmitterInstance, false);
	aPos += theEmitterInstance->mOffset;
	aPos = TransformFPoint(theEmitterInstance->mTransform, aPos);
	aPos = TransformFPoint(mEmitterTransform, aPos);
	return aPos;
}

/////////////// Values ///////////////

void PIValue::QuantizeCurve()
{
	float aMinTime = mValuePointVector.front().mTime;
	float aMaxTime = mValuePointVector.back().mTime;
	mQuantTable.clear();
	mQuantTable.resize(PI_QUANT_SIZE);
	bool first = true;
	int aLastGX = 0;
	float aLastY;
	float aCurT = aMinTime;
	float aTIncr = (aMaxTime - aMinTime) / PI_QUANT_SIZE / 2;
	int aPointIdx = 0;
	for (;;)
	{
		FPoint aFoundPoint = mBezier.Evaluate(aCurT);
		int aGX = (int)((aFoundPoint.mX - aMinTime) / (aMaxTime - aMinTime) * (PI_QUANT_SIZE - 1) + 0.5);
		bool done = false;
		while (aFoundPoint.mX >= mValuePointVector[aPointIdx + 1].mTime)
		{
			aPointIdx++;
			if (aPointIdx >= (int)mValuePointVector.size() - 1)
			{
				done = true;
				break;
			}
		}
		if (done)
			break;

		if (aFoundPoint.mX >= mValuePointVector[aPointIdx].mTime)
		{
			if (!first && aGX > aLastGX + 1)
			{
				for (int aCurGX = aLastGX; aCurGX <= aGX; aCurGX++)
				{
					float aDist = (float)(aCurGX - aLastGX) / (aGX - aLastGX);
					float aVal = aDist * aFoundPoint.mY + (1.0f - aDist) * aLastY;
					mQuantTable[aCurGX] = aVal;
				}
			}
			else
			{
				float aVal = aFoundPoint.mY;
				mQuantTable[aGX] = aVal;
			}
			aLastGX = aGX;
			aLastY = aFoundPoint.mY;
		}
		first = false;
		aCurT += aTIncr;
	}

	for (int i = 0; i < (int)mValuePointVector.size(); i++)
		mQuantTable[(int)((mValuePointVector[i].mTime - aMinTime) / (aMaxTime - aMinTime) * (PI_QUANT_SIZE - 1) + 0.5)] = mValuePointVector[i].mValue;
}

float PIValue::GetValueAt(float theTime, float theDefault)
{
	if (theTime == mLastTime)
		return mLastValue;
	float aPrevTime = mLastTime;
	mLastTime = theTime;
	if (mValuePointVector.size() == 1)
		return mLastValue = mValuePointVector[0].mValue;

	if (mBezier.IsInitialized())
	{
		float aMinTime = mValuePointVector.front().mTime;
		float aMaxTime = mValuePointVector.back().mTime;
		if (aMaxTime <= 1.001f)
		{
			if (mQuantTable.size() == 0)
				QuantizeCurve();
			float aQPos = (theTime - aMinTime) / (aMaxTime - aMinTime) * (PI_QUANT_SIZE - 1) + 0.5f;
			if (aQPos <= 0)
				return mLastValue = mValuePointVector.front().mValue;
			if (aQPos >= PI_QUANT_SIZE - 1)
				return mLastValue = mValuePointVector.back().mValue;
			int aLeft = (int)aQPos;
			float aFrac = aQPos - aLeft;
			return mLastValue = mQuantTable[aLeft] * (1.0f - aFrac) + mQuantTable[aLeft + 1] * aFrac;
		}

		float aMaxError = std::min(0.1f, (aMaxTime - aMinTime) * 0.001f);
		if (theTime <= aMinTime)
			return mLastValue = mValuePointVector.front().mValue;
		if (theTime >= aMaxTime)
			return mLastValue = mValuePointVector.back().mValue;

		float aL = aMinTime;
		float aR = aMaxTime;
		FPoint aPt;
		float aTryT = 0;
		bool isBigChange = (theTime - aPrevTime) / (aMaxTime - aMinTime) > 0.05f;
		float anErrorFactor[4] = { 0.1f, 0.1f, 0.1f, 0.5f };
		float aFactors[3] = { 1.0f, 0.75f, 1.25f };
		for (int aTryCount = 0; aTryCount < 1000; aTryCount++)
		{
			float aWantError = aMaxError;
			if (aTryCount < 4 && !isBigChange)
				aWantError *= anErrorFactor[aTryCount];
			if (aTryCount < 3 && mLastCurveTDelta != 0 && !isBigChange)
				aTryT = mLastCurveT + mLastCurveTDelta * aFactors[aTryCount];
			else
				aTryT = aL + (aR - aL) * 0.5f;
			if (aTryT >= aL && aTryT <= aR)
			{
				aPt = mBezier.Evaluate(aTryT);
				float aDiff = aPt.mX - theTime;
				if (fabsf(aDiff) <= aWantError)
					break;
				if (aDiff < 0)
					aL = aTryT;
				else
					aR = aTryT;
			}
		}
		mLastCurveTDelta = (mLastCurveTDelta - mLastCurveT + aTryT) * 0.5f;
		mLastCurveT = aTryT;
		return mLastValue = aPt.mY;
	}

	for (int i = 1; i < (int)mValuePointVector.size(); i++)
	{
		PIValuePoint* aP1 = &mValuePointVector[i - 1];
		PIValuePoint* aP2 = &mValuePointVector[i];
		if ((theTime >= aP1->mTime && theTime <= aP2->mTime) || i == (int)mValuePointVector.size() - 1)
		{
			float aDiff = aP2->mValue - aP1->mValue;
			return mLastValue = aP1->mValue + aDiff * std::min(1.0f, (theTime - aP1->mTime) / (aP2->mTime - aP1->mTime));
		}
	}
	return mLastValue = theDefault;
}

float PIValue::GetLastKeyframe(float theTime)
{
	for (int i = (int)mValuePointVector.size() - 1; i >= 0; i--)
	{
		PIValuePoint* aPt = &mValuePointVector[i];
		if (theTime >= aPt->mTime)
			return aPt->mValue;
	}
	return 0;
}

float PIValue::GetLastKeyframeTime(float theTime)
{
	for (int i = (int)mValuePointVector.size() - 1; i >= 0; i--)
	{
		PIValuePoint* aPt = &mValuePointVector[i];
		if (theTime >= aPt->mTime)
			return aPt->mTime;
	}
	return 0;
}

float PIValue::GetNextKeyframeTime(float theTime)
{
	for (int i = 0; i < (int)mValuePointVector.size(); i++)
	{
		PIValuePoint* aPt = &mValuePointVector[i];
		if (aPt->mTime >= theTime)
			return aPt->mTime;
	}
	return 0;
}

int PIValue::GetNextKeyframeIdx(float theTime)
{
	for (int i = 0; i < (int)mValuePointVector.size(); i++)
	{
		PIValuePoint* aPt = &mValuePointVector[i];
		if (aPt->mTime >= theTime)
			return i;
	}
	return -1;
}

int PIInterpolator::GetKeyframeNum(int theIdx)
{
	if (mInterpolatorPointVector.size() == 0)
		return 0;
	return mInterpolatorPointVector[theIdx % mInterpolatorPointVector.size()].mValue;
}

float PIInterpolator::GetKeyframeTime(int theIdx)
{
	if (mInterpolatorPointVector.size() == 0)
		return 0;
	return mInterpolatorPointVector[theIdx % mInterpolatorPointVector.size()].mTime;
}

int PIInterpolator::GetValueAt(float theTime)
{
	if (mInterpolatorPointVector.size() == 1)
		return mInterpolatorPointVector[0].mValue;
	float aScaledTime = mInterpolatorPointVector.front().mTime + theTime * (mInterpolatorPointVector.back().mTime - mInterpolatorPointVector.front().mTime);
	for (int i = 1; i < (int)mInterpolatorPointVector.size(); i++)
	{
		PIInterpolatorPoint* aP1 = &mInterpolatorPointVector[i - 1];
		PIInterpolatorPoint* aP2 = &mInterpolatorPointVector[i];
		if (aScaledTime >= aP1->mTime && aScaledTime <= aP2->mTime)
			return InterpColor(aP1->mValue, aP2->mValue, std::min(1.0f, (aScaledTime - aP1->mTime) / (aP2->mTime - aP1->mTime)));
		if (i == (int)mInterpolatorPointVector.size() - 1)
			return aP2->mValue;
	}
	return 0;
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PIEffect);

void PIEffect::StaticClassInit()
{
	StaticGetClass()->SetInfoClass(InfoClass::StaticGetClass());
}

void PIEffect::ReadEmitterType(PIEmitter* theEmitter)
{
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	theEmitter->mName = ReadString();
	theEmitter->mKeepInOrder = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	theEmitter->mOldestInFront = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
	int aParticleCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
	for (int aParticleIdx = 0; aParticleIdx < aParticleCount; aParticleIdx++)
	{
		sParticleDefCount++;
		PIParticleDef aParticle;
		ExpectCmd("CEmParticleType");
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mIntense = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mDrawMode = aParticle.mIntense;
		aParticle.mSingleParticle = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mPreserveColor = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		if (aParticle.mPreserveColor && !mGlobalAllowPreserveColor)
			aParticle.mPreserveColor = false;
		aParticle.mAttachToEmitter = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mAttachVal = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		aParticle.mFlipHorz = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mFlipVert = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mAnimStartOnRandomFrame = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mRepeatColor = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mRepeatAlpha = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mLinkTransparencyToColor = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mName = ReadString();
		aParticle.mAngleAlignToMotion = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mAngleRandomAlign = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mAngleKeepAlignedToMotion = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mAngleValue = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mAngleAlignOffset = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mAnimSpeed = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mRandomGradientColor = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mTextureIdx = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		int aColorCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		for (int aColorIdx = 0; aColorIdx < aColorCount; aColorIdx++)
		{
			ExpectCmd("CColorPoint");
			uchar aRed = *(uchar*)GetData(this, &mBufTemp, 1);
			uchar aGreen = *(uchar*)GetData(this, &mBufTemp, 1);
			uchar aBlue = *(uchar*)GetData(this, &mBufTemp, 1);
			ulong aColor = 0xFF000000 | ((ulong)aRed << 16) | ((ulong)aGreen << 8) | aBlue;
			float aPct = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			PIInterpolatorPoint aPoint;
			aPoint.mValue = aColor;
			aPoint.mTime = aPct;
			aParticle.mColor.mInterpolatorPointVector.push_back(aPoint);
		}
		int anAlphaCount = EndianShort(*(short*)GetData(this, &mBufTemp, 2));
		for (int anAlphaIdx = 0; anAlphaIdx < anAlphaCount; anAlphaIdx++)
		{
			ExpectCmd("CAlphaPoint");
			uchar anAlpha = *(uchar*)GetData(this, &mBufTemp, 1);
			float aPct = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
			PIInterpolatorPoint aPoint;
			aPoint.mValue = anAlpha;
			aPoint.mTime = aPct;
			aParticle.mAlpha.mInterpolatorPointVector.push_back(aPoint);
		}
		for (int aValIdx = 0; aValIdx < PIParticleDef::VALUE_EMISSION_ANGLE; aValIdx++)
			ReadValue(&aParticle.mValues[aValIdx]);
		aParticle.mRefPointOfs.mX = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		aParticle.mRefPointOfs.mY = EndianFloat(*(float*)GetData(this, &mBufTemp, 4));
		if (!mIsPPF)
		{
			Image* anImage = (Image*)mDef->mTextureVector[aParticle.mTextureIdx]->mImageVector[0];
			aParticle.mRefPointOfs.mX /= anImage->mWidth;
			aParticle.mRefPointOfs.mY /= anImage->mHeight;
		}
		aParticle.mTextureChunkVector = mDef->mTextureVector[aParticle.mTextureIdx]->mTextureChunkVector;
		for (int aChunkIdx = 0; aChunkIdx < (int)aParticle.mTextureChunkVector.size(); aChunkIdx++)
		{
			PITextureChunk* aChunk = &aParticle.mTextureChunkVector[aChunkIdx];
			float aScale = aChunk->mScaleRef;
			aChunk->mRefOfsX = -aParticle.mRefPointOfs.mX * aScale;
			aChunk->mRefOfsY = -aParticle.mRefPointOfs.mY * aScale;
			if (aParticle.mFlipHorz)
				aChunk->mScaleXFactor = -aChunk->mScaleXFactor;
			if (aParticle.mFlipVert)
				aChunk->mScaleYFactor = -aChunk->mScaleYFactor;
		}
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mLockAspect = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		ReadValue(&aParticle.mValues[PIParticleDef::VALUE_SIZE_Y]);
		ReadValue(&aParticle.mValues[PIParticleDef::VALUE_SIZE_Y_VARIATION]);
		ReadValue(&aParticle.mValues[PIParticleDef::VALUE_SIZE_Y_OVER_LIFE]);
		aParticle.mAngleRange = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mAngleOffset = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mGetColorFromLayer = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mUpdateColorFromLayer = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mUseEmitterAngleAndRange = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		ReadValue(&aParticle.mValues[PIParticleDef::VALUE_EMISSION_ANGLE]);
		ReadValue(&aParticle.mValues[PIParticleDef::VALUE_EMISSION_RANGE]);
		EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		PIValue aValue;
		ReadValue(&aValue);
		aParticle.mUseKeyColorsOnly = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mUpdateTransparencyFromLayer = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mUseNextColorKey = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;
		aParticle.mNumberOfEachColor = EndianInt(*(int*)GetData(this, &mBufTemp, 4));
		aParticle.mGetTransparencyFromLayer = mIsPPF ? *(char*)GetData(this, &mBufTemp, 1) != 0 : *(int*)GetData(this, &mBufTemp, 4) != 0;

		PILifeValueTable aLifeValueTable;
		for (int aLifeValueIdx = 0; aLifeValueIdx < PILifeValueTable::NUM_LIFEVALUES; aLifeValueIdx++)
		{
			std::vector<PIValuePoint> aValuePointVector;
			PIValue* aLifeValue = NULL;
			PIInterpolator* anInterpolator = NULL;
			switch (aLifeValueIdx)
			{
			case PILifeValueTable::LIFEVALUE_SIZE_X: aLifeValue = &aParticle.mValues[PIParticleDef::VALUE_SIZE_X_OVER_LIFE]; break;
			case PILifeValueTable::LIFEVALUE_SIZE_Y: aLifeValue = &aParticle.mValues[PIParticleDef::VALUE_SIZE_Y_OVER_LIFE]; break;
			case PILifeValueTable::LIFEVALUE_VELOCITY: aLifeValue = &aParticle.mValues[PIParticleDef::VALUE_VELOCITY_OVER_LIFE]; break;
			case PILifeValueTable::LIFEVALUE_WEIGHT: aLifeValue = &aParticle.mValues[PIParticleDef::VALUE_WEIGHT_OVER_LIFE]; break;
			case PILifeValueTable::LIFEVALUE_SPIN: aLifeValue = &aParticle.mValues[PIParticleDef::VALUE_SPIN_OVER_LIFE]; break;
			case PILifeValueTable::LIFEVALUE_MOTION_RAND: aLifeValue = &aParticle.mValues[PIParticleDef::VALUE_MOTION_RAND_OVER_LIFE]; break;
			case PILifeValueTable::LIFEVALUE_COLOR: anInterpolator = &aParticle.mColor; break;
			case PILifeValueTable::LIFEVALUE_ALPHA: anInterpolator = &aParticle.mAlpha; break;
			}
			for (int aSampleIdx = 0; aSampleIdx <= LIFEVALUE_SAMPLE_SIZE; aSampleIdx++)
			{
				float aPct = aSampleIdx / (float)LIFEVALUE_SAMPLE_SIZE;
				if (aLifeValueIdx == PILifeValueTable::LIFEVALUE_COLOR)
					aPct *= aParticle.mRepeatColor + 1;
				else if (aLifeValueIdx == PILifeValueTable::LIFEVALUE_ALPHA)
					aPct *= aParticle.mRepeatAlpha + 1;
				if (aPct > 1.0001f)
					aPct -= (int)aPct;
				float aVal = 0;
				int aColor = 0;
				if (aLifeValue != NULL)
					aVal = aLifeValue->GetValueAt(aPct);
				else
					aColor = anInterpolator->GetValueAt(aPct);
				PILifeValueSample* aSample = &aLifeValueTable.mLifeValuesSampleTable[aSampleIdx];
				switch (aLifeValueIdx)
				{
				case PILifeValueTable::LIFEVALUE_SIZE_X: aSample->mSizeX = aVal; break;
				case PILifeValueTable::LIFEVALUE_SIZE_Y: aSample->mSizeY = aVal; break;
				case PILifeValueTable::LIFEVALUE_VELOCITY: aSample->mVelocity = aVal; break;
				case PILifeValueTable::LIFEVALUE_WEIGHT: aSample->mWeight = aVal - 1.0f; break;
				case PILifeValueTable::LIFEVALUE_SPIN: aSample->mSpin = aVal - 1.0f; break;
				case PILifeValueTable::LIFEVALUE_MOTION_RAND: aSample->mMotionRand = aVal; break;
				case PILifeValueTable::LIFEVALUE_COLOR: aSample->mColor = aColor & 0xFFFFFF; break;
				case PILifeValueTable::LIFEVALUE_ALPHA: aSample->mColor |= aColor << 24; break;
				}
			}
			if (aValuePointVector.size() == 1)
			{
				PIValuePoint aPoint;
				aPoint.mTime = 1.0f;
				aPoint.mValue = aValuePointVector.front().mValue;
				aValuePointVector.push_back(aPoint);
			}
		}
		MD5Context aContext;
		uchar aDigest[16];
		MD5Init(&aContext);
		MD5Update(&aContext, (uchar*)&aLifeValueTable, sizeof(PILifeValueTable));
		MD5Final(aDigest, &aContext);
		std::string aKey(aDigest, aDigest + 16);
		PILifeValueTableMap::iterator anItr = PIParticleDef::mPILifeValueTableMap.find(aKey);
		if (anItr == PIParticleDef::mPILifeValueTableMap.end())
		{
			std::pair<PILifeValueTableMap::iterator, bool> aResult = PIParticleDef::mPILifeValueTableMap.insert(PILifeValueTableMap::value_type(aKey, aLifeValueTable));
			aParticle.mLifeValueTable = &aResult.first->second;
		}
		else
			aParticle.mLifeValueTable = &anItr->second;
		aParticle.mCalcParticleTransformWantsBaseRotTrans = aParticle.mAttachToEmitter || aParticle.mSingleParticle;

		if (theEmitter->mOldestInFront)
			theEmitter->mParticleDefVector.insert(theEmitter->mParticleDefVector.begin(), aParticle);
		else
			theEmitter->mParticleDefVector.push_back(aParticle);
	}
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	for (int aValIdx = 0; aValIdx < PIEmitter::NUM_VALUES; aValIdx++)
		ReadValue(&theEmitter->mValues[aValIdx]);
	theEmitter->mIsSuperEmitter = theEmitter->mValues[0].mValuePointVector.size() != 0;
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
	EndianInt(*(int*)GetData(this, &mBufTemp, 4));
}

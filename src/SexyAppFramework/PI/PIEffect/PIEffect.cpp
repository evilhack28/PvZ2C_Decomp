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

uint InterpColor(uint theColor1, uint theColor2, float thePct);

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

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

void PIEffect::LoadParticleDefInstance(const Buffer& theBuffer, PIParticleDefInstance* theParticleDefInstance)
{
	theParticleDefInstance->mNumberAcc = theBuffer.ReadFloat();
	theParticleDefInstance->mCurNumberVariation = theBuffer.ReadFloat();
	theParticleDefInstance->mParticlesEmitted = theBuffer.ReadInt();
	theParticleDefInstance->mTicks = theBuffer.ReadInt();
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
		gDrawBatcher.mCurTransX = mDrawTransform.m02 + gDrawBatcher.mCurTransX;
		gDrawBatcher.mCurTransY = mDrawTransform.m12 + gDrawBatcher.mCurTransY;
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

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(PIEffect);

void PIEffect::StaticClassInit()
{
	StaticGetClass()->SetInfoClass(InfoClass::StaticGetClass());
}

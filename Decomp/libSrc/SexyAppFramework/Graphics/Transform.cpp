//
//  Transform.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/SexyMatrix.h"
#include "SexyAppFramework/SexyMath.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

Transform::Transform() : mMatrix(false)
{
	Reset();
}

void Transform::Reset()
{
	mNeedCalcMatrix = true;
	mComplex = false;
	mTransX1 = mTransY1 = 0;
	mTransX2 = mTransY2 = 0;
	mScaleX = mScaleY = 1;
	mRot = 0;
	mHaveRot = false;
	mHaveScale = false;
}

/////////////// Transforms ///////////////

void Transform::Translate(float tx, float ty)
{
	if (!mComplex)
	{
		mNeedCalcMatrix = true;
		if (mHaveRot || mHaveScale)
		{
			mTransX2 += tx;
			mTransY2 += ty;
		}
		else
		{
			mTransX1 += tx;
			mTransY1 += ty;
		}
	}
	else
		mMatrix.Translate(tx, ty);
}

void Transform::RotateRad(float rot)
{
	if (!mComplex)
	{
		if (mHaveScale)
		{
			MakeComplex();
			mMatrix.RotateRad(rot);
		}
		else
		{
			mNeedCalcMatrix = true;
			mHaveRot = true;
			mRot += rot;
		}
	}
	else
		mMatrix.RotateRad(rot);
}

void Transform::RotateDeg(float rot)
{
	RotateRad(rot * (SEXYMATH_PI * (1.0f / 180.0f)));
}

/////////////// Matrix ///////////////

void Transform::Scale(float sx, float sy)
{
	if (!mComplex)
	{
		if (mHaveRot || mTransX1 != 0 || mTransY1 != 0 || (sx < 0 && sx * mScaleX != -1) || sy < 0 || ((mTransX2 != 0 || mTransY2 != 0) && sx != sy))
		{
			MakeComplex();
			mMatrix.Scale(sx, sy);
			return;
		}
		mNeedCalcMatrix = true;
		mHaveScale = true;
		mScaleX *= sx;
		mScaleY *= sy;
		mTransX2 *= sx;
		mTransY2 *= sy;
	}
	else
		mMatrix.Scale(sx, sy);
}

void Transform::MakeComplex()
{
	if (!mComplex)
	{
		mComplex = true;
		CalcMatrix();
	}
}

void Transform::CalcMatrix() const
{
	if (mNeedCalcMatrix)
	{
		mNeedCalcMatrix = false;

		mMatrix.LoadIdentity();
		mMatrix.m02 = mTransX1;
		mMatrix.m12 = mTransY1;
		mMatrix.m22 = 1;

		if (mHaveScale)
		{
			mMatrix.m00 = mScaleX;
			mMatrix.m11 = mScaleY;
		}
		else if (mHaveRot)
			mMatrix.RotateRad(mRot);

		if (mTransX2 != 0 || mTransY2 != 0)
			mMatrix.Translate(mTransX2, mTransY2);
	}
}

const SexyTransform2D& Transform::GetMatrix() const
{
	CalcMatrix();
	return mMatrix;
}

void Transform::SetMatrix(const SexyTransform2D& mat)
{
	mMatrix = mat;
	mNeedCalcMatrix = false;
	mComplex = true;
}

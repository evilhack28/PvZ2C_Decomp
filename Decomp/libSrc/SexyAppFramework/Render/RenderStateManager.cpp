//
//  RenderStateManager.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "RenderStateManager.h"

using namespace Sexy;

/////////////// State ///////////////

void RenderStateManager::ApplyContextDefaults()
{
	for (State* s = mContextDefDummyHead.mContextDefNext; s != &mContextDefDummyHead; s = s->mContextDefNext)
	{
		s->mValue = s->mContextDefaultValue;
		s->SetDirty();
	}
}

bool RenderStateManager::WouldCommitState()
{
	if (!mWouldCommitStateDirty)
		return mWouldCommitStateResult;

	mWouldCommitStateDirty = false;
	State* s = mDirtyDummyHead.mDirtyNext;
	while (s != &mDirtyDummyHead)
	{
		bool aUnchanged = s->mValue == s->mLastCommittedValue;
		if (!aUnchanged && s->mCommitFunc != NULL)
		{
			mWouldCommitStateResult = true;
			return true;
		}
		s = s->mDirtyNext;
	}
	mWouldCommitStateResult = false;
	return false;
}

bool RenderStateManager::CommitState()
{
	bool result = true;
	while (mDirtyDummyHead.mDirtyNext != &mDirtyDummyHead)
	{
		State* s = mDirtyDummyHead.mDirtyNext;
		if (s->mValue == s->mLastCommittedValue)
		{
			s->ClearDirty();
			continue;
		}
		if (s->mCommitFunc != NULL)
			result &= s->mCommitFunc(s);
		else
			s->ClearDirty();
		s->mLastCommittedValue = s->mValue;
	}
	return result;
}

void RenderStateManager::Flush()
{
}

/////////////// Context ///////////////

void RenderStateManager::SetContext(Context* inContext)
{
	if (inContext == NULL)
		inContext = &mDefaultContext;
	if (inContext != mCurrentContext)
	{
		if (mCurrentContext->mParentContext == inContext)
		{
			mCurrentContext->Unacquire(true);
			mCurrentContext = inContext;
		}
		else if (inContext->mParentContext == mCurrentContext)
		{
			mCurrentContext = inContext;
			mCurrentContext->Reacquire(true);
		}
		else
		{
			mCurrentContext->Unacquire();
			mCurrentContext = inContext;
			mCurrentContext->Reacquire();
		}
	}
}

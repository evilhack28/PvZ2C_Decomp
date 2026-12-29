//
//  State.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/RenderStateManager.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

void RenderStateManager::State::Init(const StateValue& inDefaultValue, const std::string& inName, const char* inValueEnumName)
{
	mLastCommittedValue = inDefaultValue;
	mContextDefaultValue = mLastCommittedValue;
	mHardwareDefaultValue = mContextDefaultValue;
	mValue = mHardwareDefaultValue;
	mCommitFunc = mManager->GetCommitFunc(this);
	mName = inName;
}

void RenderStateManager::State::Init(const StateValue& inHardwareDefaultValue, const StateValue& inContextDefaultValue, const std::string& inName, const char* inValueEnumName)
{
	mLastCommittedValue = inHardwareDefaultValue;
	mHardwareDefaultValue = mLastCommittedValue;
	mValue = mHardwareDefaultValue;
	mContextDefaultValue = inContextDefaultValue;
	mCommitFunc = mManager->GetCommitFunc(this);
	mName = inName;
	State* aHead = &mManager->mContextDefDummyHead;
	mContextDefPrev = aHead;
	mContextDefNext = mManager->mContextDefDummyHead.mContextDefNext;
	mContextDefNext->mContextDefPrev = this;
	aHead->mContextDefNext = this;
}

void RenderStateManager::State::Reset()
{
	mLastCommittedValue = mHardwareDefaultValue;
}

/////////////// Dirty ///////////////

void RenderStateManager::State::SetDirty()
{
	if (IsDirty())
		return;

	State* aHead = &mManager->mDirtyDummyHead;
	mDirtyPrev = aHead;
	mDirtyNext = mManager->mDirtyDummyHead.mDirtyNext;
	mDirtyNext->mDirtyPrev = this;
	aHead->mDirtyNext = this;
	mManager->mWouldCommitStateDirty = true;
}

void RenderStateManager::State::ClearDirty(bool inActAsCommit)
{
	if (!IsDirty())
		return;

	if (inActAsCommit)
		mLastCommittedValue = mValue;
	mDirtyPrev->mDirtyNext = mDirtyNext;
	mDirtyNext->mDirtyPrev = mDirtyPrev;
	mDirtyNext = this;
	mDirtyPrev = this;
	mManager->mWouldCommitStateDirty = true;
}

/////////////// Value ///////////////

void RenderStateManager::State::SetValue(const StateValue& inValue)
{
	if (inValue == mValue)
		return;

	mManager->Flush();
	if (mManager->mCurrentContext != NULL)
	{
		mManager->mCurrentContext->SplitChildren();
		mManager->mCurrentContext->mJournal.push_back(Context::JournalEntry(this, mValue, inValue));
	}
	mValue = inValue;
	SetDirty();
}

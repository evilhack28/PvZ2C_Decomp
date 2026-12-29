//
//  Context.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/RenderStateManager.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

RenderStateManager::Context::Context()
: mJournal(&msJournalEntryPool)
, mJournalFloor(0)
, mFloorStack(&msFloorPool)
, mParentContext(NULL)
, mChildContexts(&msChildPool)
{
	mJournal.reserve(128);
}

RenderStateManager::Context::Context(const Context& inContext)
: mJournal(&msJournalEntryPool)
, mJournalFloor(0)
, mFloorStack(&msFloorPool)
, mParentContext((Context*)&inContext)
, mChildContexts(&msChildPool)
{
	mJournal.reserve(128);
	mParentContext->mChildContexts.push_back(this);
}

RenderStateManager::Context::~Context()
{
	SplitChildren();
	if (mParentContext)
	{
		int aChildCount = mParentContext->mChildContexts.size();
		for (int iChild = 0; iChild < aChildCount; iChild++)
		{
			if (mParentContext->mChildContexts[iChild] == this)
			{
				mParentContext->mChildContexts.erase(mParentContext->mChildContexts.begin() + iChild);
				break;
			}
		}
	}
}

/////////////// Journal ///////////////

void RenderStateManager::Context::RevertState()
{
	SplitChildren();

	bool flushed = false;
	ulong popCount = mJournal.size() - mJournalFloor;
	while (popCount--)
	{
		const JournalEntry& entry = mJournal.back();
		if (!flushed)
		{
			entry.mState->mManager->Flush();
			flushed = true;
		}
		entry.mState->mValue = entry.mOldValue;
		entry.mState->SetDirty();
		mJournal.pop_back();
	}
}

void RenderStateManager::Context::PushState()
{
	SplitChildren();

	mFloorStack.push_back(mJournalFloor);
	mJournalFloor = mJournal.size();
}

void RenderStateManager::Context::PopState()
{
	SplitChildren();

	RevertState();
	mJournalFloor = mFloorStack.back();
	mFloorStack.pop_back();
}

void RenderStateManager::Context::Unacquire(bool inIgnoreParent)
{
	bool flushed = false;
	int count = mJournal.size();
	for (int i = count - 1; i >= 0; i--)
	{
		const JournalEntry& entry = mJournal[i];
		if (!flushed)
		{
			entry.mState->mManager->Flush();
			flushed = true;
		}
		entry.mState->mValue = entry.mOldValue;
		entry.mState->SetDirty();
	}
	if (mParentContext && !inIgnoreParent)
		mParentContext->Unacquire();
}

void RenderStateManager::Context::Reacquire(bool inIgnoreParent)
{
	if (mParentContext && !inIgnoreParent)
		mParentContext->Reacquire();

	bool flushed = false;
	int count = mJournal.size();
	for (int i = 0; i < count; i++)
	{
		const JournalEntry& entry = mJournal[i];
		if (!flushed)
		{
			entry.mState->mManager->Flush();
			flushed = true;
		}
		entry.mState->mValue = entry.mNewValue;
		entry.mState->SetDirty();
	}
}

/////////////// Children ///////////////

void RenderStateManager::Context::SplitChildren()
{
	if (mChildContexts.empty())
		return;

	ulong aJournalSize = mJournal.size();
	int aChildCount = mChildContexts.size();
	for (int iChild = 0; iChild < aChildCount; iChild++)
	{
		Context* aChild = mChildContexts[iChild];
		if (aJournalSize > 0)
		{
			ulong aTempJournalSize = aChild->mJournal.size();
			std::vector<JournalEntry> aTempJournal;
			if (aTempJournalSize > 0)
			{
				aTempJournal.resize(aTempJournalSize);
				memcpy(&aTempJournal[0], &aChild->mJournal[0], sizeof(JournalEntry) * aTempJournalSize);
			}
			aChild->mJournal.resize(aTempJournalSize + aJournalSize);
			memcpy(&aChild->mJournal[0], &mJournal[0], sizeof(JournalEntry) * aJournalSize);
			if (aTempJournalSize > 0)
				memcpy(&aChild->mJournal[aJournalSize], &aTempJournal[0], sizeof(JournalEntry) * aTempJournalSize);
			aChild->mJournalFloor += aJournalSize;
			for (int iStack = 0; iStack < aChild->mFloorStack.size(); iStack++)
				aChild->mFloorStack[iStack] += aJournalSize;
		}
		aChild->mParentContext = mParentContext;
		if (mParentContext)
			mParentContext->mChildContexts.push_back(aChild);
	}
	mChildContexts.clear();
}

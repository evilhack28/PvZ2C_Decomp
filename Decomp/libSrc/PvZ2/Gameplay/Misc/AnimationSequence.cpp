//
//  AnimationSequence.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-24.
//

#include "SexyAppFramework/Common.h"

#include "Effect_PopAnim.h"

/////////////// Accessors ///////////////

int AnimationSequence::GetEntryCount() const
{
	return m_animationEntries.size();
}

const AnimationSequenceEntry& AnimationSequence::GetEntry(int i_idx)
{
	return m_animationEntries[i_idx];
}

/////////////// Entries ///////////////

void AnimationSequence::Clear()
{
	m_animationEntries.clear();
}

void AnimationSequence::AddSingleAnimation(const std::string& i_animLabel, AnimSelectionMethod i_selectMethod)
{
	AnimationSequenceEntry entry(i_animLabel, i_selectMethod, 0);
	m_animationEntries.push_back(entry);
}

void AnimationSequence::AddLoopingAnimation(const std::string& i_animLabel, pvztime_t i_duration, AnimSelectionMethod i_selectMethod)
{
	AnimationSequenceEntry entry(i_animLabel, i_selectMethod, i_duration);
	m_animationEntries.push_back(entry);
}

void AnimationSequence::AddDelay(pvztime_t i_duration)
{
	AnimationSequenceEntry entry("", SELECT_EXACT, i_duration);
	m_animationEntries.push_back(entry);
}

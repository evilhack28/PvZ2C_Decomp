//
//  Effect_PopAnim.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-29.
//

#include "SexyAppFramework/Common.h"

#include "Effect_PopAnim.h"
#include "GameEventMgr.h"
#include "PopAnim.h"
#include "PopAnimRig.h"
#include "ResourceHelpers.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

Effect_PopAnim::Effect_PopAnim()
{
	m_skewTransform.LoadIdentity();
}

Effect_PopAnim::~Effect_PopAnim()
{
	if (m_rig)
		m_rig->Destroy();
	m_rig.ClearId();
}

void Effect_PopAnim::onInitialized()
{
	m_animSequenceCurrentIndex = -1;
	m_xScale = 1.0f;
	m_yScale = 1.0f;
	m_xFocusFraction = 0;
	m_yFocusFraction = 0;
	m_orientation = 0;
	m_translation = SexyVector2(0, 0);
	m_skewTransform = SexyTransform2D(true);
	m_updateAnim = true;
}

void Effect_PopAnim::CreatePopAnimRig(const std::string& i_popAnim, const std::string& i_animRigClass)
{
	RtWeakPtr<PopAnim> popAnim = GetPAMByName(i_popAnim);
	PopAnim* pam = popAnim;
	if (m_rig.IsValid())
	{
		m_rig->Destroy();
		m_rig.ClearId();
	}
	m_rig = PopAnimRig::CreateRig(pam, RtClass::StaticGetClassNamed(i_animRigClass.c_str()))->GetPtr();
	setRigTransform();
	gMessageRouter->Post(Message::NotifyPopAnimCreated, this);
}

void Effect_PopAnim::CreatePopAnimRig(PopAnim* i_popAnim, RtClass* i_popAnimRigClass)
{
	if (!i_popAnimRigClass)
		i_popAnimRigClass = PopAnimRig::StaticGetClass();
	m_rig = PopAnimRig::CreateRig(i_popAnim, i_popAnimRigClass)->GetPtr();
	setRigTransform();
	gMessageRouter->Post(Message::NotifyPopAnimCreated, this);
}

/////////////// Color ///////////////

void Effect_PopAnim::SetColor(const Color& i_color)
{
	m_rig->SetPAMColor(i_color);
}

void Effect_PopAnim::SetMultiplicativeOverlayColor(const Color& i_newColor)
{
	m_rig->SetMultiplicativeOverlayColor(i_newColor);
}

void Effect_PopAnim::ClearMultiplicativeOverlayColor()
{
	m_rig->ClearMultiplicativeOverlayColor();
}

void Effect_PopAnim::SetShaderOverrideColor(const Color& i_newColor)
{
	m_rig->SetShaderOverrideColor(i_newColor);
}

void Effect_PopAnim::ClearShaderOverrideColor()
{
	m_rig->ClearShaderOverrideColor();
}

/////////////// Transform ///////////////

void Effect_PopAnim::onOriginChanged()
{
	setRigTransform();
}

void Effect_PopAnim::setRigTransform()
{
	if (m_rig)
	{
		SexyTransform2D rigTransform(true);
		SexyTransform2D transform(true);
		rigTransform.Scale(m_xScale, m_yScale);
		if (m_xFocusFraction != 0 || m_yFocusFraction != 0)
		{
			const PopAnim* pam = m_rig->GetPAM();
			SexyVector2 dimensions(pam->mAnimRect.mWidth, pam->mAnimRect.mHeight);
			dimensions.x = dimensions.x * pam->mDrawScale * m_xScale;
			dimensions.y = dimensions.y * pam->mDrawScale * m_yScale;
			rigTransform.Translate(-(dimensions.x * m_xFocusFraction), -(dimensions.y * m_yFocusFraction));
		}
		if (m_orientation != 0)
			rigTransform.RotateRad(m_orientation);
		SexyMatrix3::Multiply(&transform, &m_skewTransform, &rigTransform);
		const SexyVector2& origin = GetScreenSpaceOrigin();
		transform.Translate(origin.x, origin.y);
		transform.Translate(m_translation.x, m_translation.y);
		m_rig->SetRenderTransform(transform);
	}
}

void Effect_PopAnim::SetCentered(bool i_centered)
{
	m_yFocusFraction = m_xFocusFraction = i_centered ? 0.5f : 0.0f;
	setRigTransform();
}

void Effect_PopAnim::SetCenteredOnArtLocationInFractionOfArtDimensions(float i_xFractionCenter, float i_yFractionCenter)
{
	m_xFocusFraction = i_xFractionCenter;
	m_yFocusFraction = i_yFractionCenter;
	setRigTransform();
}

void Effect_PopAnim::SetScale(float i_scale)
{
	m_xScale = i_scale;
	m_yScale = i_scale;
	setRigTransform();
}

void Effect_PopAnim::SetScale(float i_x, float i_y)
{
	m_xScale = i_x;
	m_yScale = i_y;
	setRigTransform();
}

void Effect_PopAnim::SetOrientation(float i_radians)
{
	m_orientation = i_radians;
	setRigTransform();
}

void Effect_PopAnim::SetOrientation(const SexyVector2& i_facing)
{
	if (fabsf(i_facing.x) < 0.0001f && fabsf(i_facing.y) < 0.0001f)
		return;

	SexyVector2 facing = i_facing.Normalize();
	float radians = atan2(-facing.y, facing.x);
	if (radians < 0)
		radians += SEXYMATH_2PI;
	SetOrientation(radians);
}

void Effect_PopAnim::SetSkewTransform(SexyTransform2D i_transform)
{
	m_skewTransform = i_transform;
	setRigTransform();
}

void Effect_PopAnim::SetTranslation(SexyVector2 i_translation)
{
	m_translation = i_translation;
	setRigTransform();
}

SexyVector2 Effect_PopAnim::GetDimensions()
{
	Rect drawingRect;
	m_rig->CalcRigDrawingRect(drawingRect);
	return SexyVector2(drawingRect.mWidth, drawingRect.mHeight);
}

/////////////// Animation ///////////////

void Effect_PopAnim::PlaySingleAnimation(const std::string& i_animLabel, AnimSelectionMethod i_selectMethod)
{
	clearAnimSequence();
	m_animSequence.AddSingleAnimation(i_animLabel, i_selectMethod);
	startAnimSequence();
}

void Effect_PopAnim::PlayLoopingAnimation(const std::string& i_animLabel, pvztime_t i_duration, AnimSelectionMethod i_selectMethod)
{
	clearAnimSequence();
	m_animSequence.AddLoopingAnimation(i_animLabel, i_duration, i_selectMethod);
	startAnimSequence();
}

void Effect_PopAnim::PlaySingleAndLoopingAnimation(const std::string& i_animLabel, const std::string& i_animLabel2, pvztime_t i_duration, AnimSelectionMethod i_selectMethod)
{
	clearAnimSequence();
	m_animSequence.AddSingleAnimation(i_animLabel, i_selectMethod);
	m_animSequence.AddLoopingAnimation(i_animLabel2, i_duration, i_selectMethod);
	startAnimSequence();
}

void Effect_PopAnim::PlayAnimationSequence(const AnimationSequence& i_animSequence)
{
	clearAnimSequence();
	m_animSequence = i_animSequence;
	startAnimSequence();
}

void Effect_PopAnim::clearAnimSequence()
{
	m_animSequence.Clear();
	m_animSequenceCurrentIndex = -1;
	m_animSequenceCurrentIndexStartTime = PVZ_EOT();
}

void Effect_PopAnim::startAnimSequence()
{
	m_animSequenceCurrentIndex = -1;
	advanceAnimSequence();
}

void Effect_PopAnim::advanceAnimSequence()
{
	++m_animSequenceCurrentIndex;
	if (m_animSequenceCurrentIndex < m_animSequence.GetEntryCount())
	{
		const AnimationSequenceEntry& entry = m_animSequence.GetEntry(m_animSequenceCurrentIndex);
		if (entry.LoopingDuration > 0)
		{
			if (entry.AnimationLabel.length())
				m_rig->PlayAndContinue(entry.AnimationLabel, entry.SelectionMethod);
		}
		else
		{
			m_rig->PlayAndStop(entry.AnimationLabel, entry.SelectionMethod, PopAnimRig::AnimStoppedReflectionDelegate(GetPtr(), "onAnimStopped"));
		}
		m_animSequenceCurrentIndexStartTime = PVZ_T();
	}
	else
	{
		triggerCompletion();
	}
}

void Effect_PopAnim::onAnimStopped(const std::string& i_animLabel)
{
	advanceAnimSequence();
}

void Effect_PopAnim::SetPopAnimDelegates()
{
	m_rig->SetPopAnimCommandDelegate(Sexy::MakeDelegate(*this, &Effect_PopAnim::RecAnimCommand));
}

void Effect_PopAnim::RecAnimCommand(const std::string& i_animLabel, pvztime_t i_timeStamp, const std::string& i_animCommand, const std::string& i_animCommandParam)
{
	OnAnimCommand(i_animCommand, i_animCommandParam);
}

/////////////// Update ///////////////

void Effect_PopAnim::onUpdate()
{
	if (m_animSequenceCurrentIndex >= 0 && m_animSequenceCurrentIndex < m_animSequence.GetEntryCount())
	{
		pvztime_t duration = m_animSequence.GetEntry(m_animSequenceCurrentIndex).LoopingDuration;
		if (duration > 0 && duration < PVZ_EOT() && duration < PVZ_T() - m_animSequenceCurrentIndexStartTime)
			advanceAnimSequence();
	}

	if (m_updateAnim)
		m_rig->UpdateAnim(PVZ_T(), PVZ_Dt());
}

void Effect_PopAnim::onDraw(Graphics* i_g)
{
	m_rig->Draw(i_g);
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(Effect_PopAnim);

void Effect_PopAnim::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(AnimationSequenceEntry);
		REFLECTION_CLASSBUILDER_FIELD(std::string, AnimationLabel);
		REFLECTION_CLASSBUILDER_FIELD(int32, SelectionMethod);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, LoopingDuration);
	REFLECTION_CLASSBUILDER_END(AnimationSequenceEntry);

	REFLECTION_CLASSBUILDER_BEGIN(AnimationSequence);
		REFLECTION_CLASSBUILDER_FIELD(std::vector<AnimationSequenceEntry>, m_animationEntries);
	REFLECTION_CLASSBUILDER_END(AnimationSequence);

	REFLECTION_CLASSBUILDER_BEGIN(Effect_PopAnim);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(StandaloneEffect);

		REFLECTION_CLASSBUILDER_FIELD(RtWeakPtr<PopAnimRig>, m_rig);
		REFLECTION_CLASSBUILDER_FIELD(AnimationSequence, m_animSequence);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_animSequenceCurrentIndex);
		REFLECTION_CLASSBUILDER_FIELD(pvztime_t, m_animSequenceCurrentIndexStartTime);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_translation);
	REFLECTION_CLASSBUILDER_END(Effect_PopAnim);
}

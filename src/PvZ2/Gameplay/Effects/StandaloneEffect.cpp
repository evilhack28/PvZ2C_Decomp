//
//  StandaloneEffect.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "StandaloneEffect.h"
#include "BoardEntity.h"
#include "Effect_PopAnim.h"
#include "Graphics.h"
#include "RealObject.h"
#include "RenderQueue.h"
#include "ScaledApp.h"
#include "ReflectionBuilder.h"

/////////////// Lifecycle ///////////////

StandaloneEffect::StandaloneEffect()
{
	m_standaloneEffectFlags = EFFECTFLAG_None;
	m_renderLayer = 0;
	m_renderLayerOverride = -1;
	m_attachmentRenderLayerOffset = 0;
	m_shouldDraw = true;
	m_ignoreZ = false;
	m_uiUse = false;
}

/////////////// Accessors ///////////////

void StandaloneEffect::SetCompletionCallback(OnStandaloneEffectCompleted i_onCompletion)
{
	m_onCompletion = i_onCompletion;
}

void StandaloneEffect::CancelCompletion()
{
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_CANCELCOMPLETION, true);
}

void StandaloneEffect::SetKeepAlive(bool i_keepAlive)
{
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_KEEPALIVE, i_keepAlive);
}

void StandaloneEffect::SetIsScreenSpaceEffect(bool i_isScreenSpaceEffect)
{
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_SCREENSPACE, i_isScreenSpaceEffect);
}

bool StandaloneEffect::IsScreenSpaceEffect() const
{
	return TestFlag(m_standaloneEffectFlags, EFFECTFLAG_SCREENSPACE);
}

void StandaloneEffect::SetManuallyDrawn(bool i_isManuallyDrawn)
{
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_MANUALDRAW, i_isManuallyDrawn);
}

bool StandaloneEffect::IsManuallyDrawn() const
{
	return TestFlag(m_standaloneEffectFlags, EFFECTFLAG_MANUALDRAW);
}

void StandaloneEffect::SetVisibility(bool i_show)
{
	m_shouldDraw = i_show;
}

void StandaloneEffect::ClearClipRect()
{
	m_clipRect = Rect();
}

void StandaloneEffect::SetClipRect(const Sexy::Rect& i_rect)
{
	m_clipRect = i_rect;
}

pvztime_t StandaloneEffect::getT()
{
	return PVZ_T();
}

pvztime_t StandaloneEffect::getDt()
{
	return PVZ_Dt();
}

/////////////// Position ///////////////

void StandaloneEffect::SetScreenSpaceOrigin(const SexyVector2& i_origin, int i_renderLayer)
{
	m_screenSpaceOrigin = i_origin;
	m_renderLayer = i_renderLayer;
	onOriginChanged();
}

void StandaloneEffect::SetBoardSpaceOrigin(const SexyVector3& i_origin, int i_renderLayerOverride)
{
	SexyVector2 origin(S(i_origin.x), S(i_origin.y - i_origin.z));
	if (i_renderLayerOverride == -1)
		i_renderLayerOverride = BoardEntity::CalcRenderOrderFromPosition(i_origin);
	SetScreenSpaceOrigin(origin, i_renderLayerOverride);
}

const SexyVector2 StandaloneEffect::GetBoardSpaceOrigin() const
{
	return SexyVector2(INV_S(m_screenSpaceOrigin.x), INV_S(m_screenSpaceOrigin.y));
}

/////////////// Attachment ///////////////

void StandaloneEffect::SetAttached(RealObject* i_targetEntity, const SexyVector3& i_boardSpaceOffset, int i_renderLayerOffset)
{
	SetAttached(i_targetEntity, SexyVector2(S(i_boardSpaceOffset.x), S(i_boardSpaceOffset.y - i_boardSpaceOffset.z)), i_renderLayerOffset);
}

void StandaloneEffect::SetAttached(RealObject* i_targetEntity, const SexyVector2& i_screenSpaceOffset, int i_renderLayerOffset)
{
	m_attachmentTarget = i_targetEntity->GetPtr();
	m_attachmentScreenSpaceOffset = i_screenSpaceOffset;
	m_attachmentRenderLayerOffset = i_renderLayerOffset;
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_ATTACHED, true);
}

SexyVector2 StandaloneEffect::GetAttachmentOffset()
{
	return SexyVector2(INV_S(m_attachmentScreenSpaceOffset.x), INV_S(m_attachmentScreenSpaceOffset.y));
}

void StandaloneEffect::SetAttachmentOffset(const SexyVector3& i_boardSpaceOffset)
{
	m_attachmentScreenSpaceOffset = SexyVector2(S(i_boardSpaceOffset.x), S(i_boardSpaceOffset.y - i_boardSpaceOffset.z));
}

void StandaloneEffect::ClearAttachedTo()
{
	m_attachmentTarget.ClearId();
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_ATTACHED, false);
}

void StandaloneEffect::SetDestroyWhenUnattached(bool i_x)
{
	SetFlag(m_standaloneEffectFlags, EFFECTFLAG_DESTROYWHENUNATTACHED, i_x);
}

RealObject* StandaloneEffect::GetAttachedTo() const
{
	if (TestFlag(m_standaloneEffectFlags, EFFECTFLAG_ATTACHED))
		return m_attachmentTarget;
	return NULL;
}

void StandaloneEffect::FollowAttachment()
{
	RealObject* target = m_attachmentTarget;
	if (!target)
	{
		SetFlag(m_standaloneEffectFlags, EFFECTFLAG_ATTACHED, false);
		return;
	}

	SexyVector2 origin = target->GetPosition2D();
	if (m_ignoreZ)
	{
		const SexyVector3& position = target->GetPosition();
		origin = SexyVector2(position.x, position.y);
	}
	if (!m_uiUse)
		origin = origin * S(1.0f);
	SetScreenSpaceOrigin(origin + m_attachmentScreenSpaceOffset, target->GetRenderOrder() + m_attachmentRenderLayerOffset);
}

void StandaloneEffect::syncAttachedClipRect()
{
	if (m_attachmentTarget.IsValid())
	{
		bool needsClipRect;
		Rect clipRect = m_attachmentTarget->GetDrawClipRect(needsClipRect);
		if (needsClipRect)
			SetClipRect(clipRect);
	}
}

/////////////// Update ///////////////

void StandaloneEffect::Update()
{
	if (TestFlag(m_standaloneEffectFlags, EFFECTFLAG_ATTACHED))
	{
		FollowAttachment();
		if (TestFlag(m_standaloneEffectFlags, EFFECTFLAG_ATTACHED_SYNC_CLIPRECT))
			syncAttachedClipRect();
	}

	onUpdate();

	if (!m_attachmentTarget.IsValid() && TestFlag(m_standaloneEffectFlags, EFFECTFLAG_DESTROYWHENUNATTACHED))
		Destroy();
}

void StandaloneEffect::triggerCompletion()
{
	if (m_onCompletion)
	{
		SetFlag(m_standaloneEffectFlags, EFFECTFLAG_INTRIGGERCOMPLETIONCALL, true);
		if (m_onCompletion.TryGetDelegate())
			m_onCompletion.GetDelegate()(this);
		SetFlag(m_standaloneEffectFlags, EFFECTFLAG_INTRIGGERCOMPLETIONCALL, false);
	}

	if (TestFlag(m_standaloneEffectFlags, EFFECTFLAG_CANCELCOMPLETION))
		SetFlag(m_standaloneEffectFlags, EFFECTFLAG_CANCELCOMPLETION, false);
	else if (!TestFlag(m_standaloneEffectFlags, EFFECTFLAG_KEEPALIVE))
		Destroy();
}

/////////////// Drawing ///////////////

void StandaloneEffect::AddToRenderQueue(RenderQueue* i_queue)
{
	if (!IsManuallyDrawn())
		i_queue->Add(GetRenderLayer(), Sexy::MakeDelegate(*this, &StandaloneEffect::Draw));
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(StandaloneEffect);

void StandaloneEffect::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(StandaloneEffect);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(GameObject);

		REFLECTION_CLASSBUILDER_FIELD(int32, m_standaloneEffectFlags);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_screenSpaceOrigin);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_renderLayerOverride);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_renderLayer);
		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtWeakPtr<RealObject>, m_attachmentTarget);
		REFLECTION_CLASSBUILDER_FIELD(SexyVector2, m_attachmentScreenSpaceOffset);
		REFLECTION_CLASSBUILDER_FIELD(int32, m_attachmentRenderLayerOffset);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_shouldDraw);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_ignoreZ);
		REFLECTION_CLASSBUILDER_FIELD(bool, m_uiUse);
		REFLECTION_CLASSBUILDER_FIELD_UNSAFE(RtReflectionDelegateBase, m_onCompletion);
	REFLECTION_CLASSBUILDER_END(StandaloneEffect);
}

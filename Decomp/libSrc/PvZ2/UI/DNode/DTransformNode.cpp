//
//  DTransformNode.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-23.
//

#include "SexyAppFramework/Common.h"

#include "DNode/DNode.h"
#include "DNode/DAction.h"
#include "DNode/DTimer.h"
#include "PvZ/ScaledApp.h"
#include "PvZ/LawnApp.h"
#include "DNode/DString.h"

static float UIScaleNum(float i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScaleNum(i_num);
}

static float UIScreenScaleNum(float i_num)
{
	return ((ScaledApp*)gSexyApp)->UIScreenScaleNum(i_num);
}

/////////////// Lifecycle ///////////////

DTransformNode::DTransformNode() : m_componentContainer(this)
{
	m_scale.setOne();
	m_pActionMgr = DTimerManager::getInstane()->getActionManager();
}

DTransformNode::~DTransformNode()
{
	for (auto child : m_children)
	{
		child->m_parent = NULL;
	}
	stopAllActions();
}

void DTransformNode::cleanup()
{
	stopAllActions();
	for (auto child : m_children)
	{
		child->cleanup();
	}
}

/////////////// Children ///////////////

void DTransformNode::addChild(DTransformNode* child, int tag, int zOrder)
{
	if (child && !child->m_parent)
	{
		child->m_touchDispatcher = m_touchDispatcher;
		child->m_parent = this;
		child->setTag(tag);
		child->setZOrder(zOrder);
		m_children.pushBack(child);
		if (isCascadeColorEnabled())
		{
			child->___setCascadeColor(m_displayColor.mRed / 255.0f, m_displayColor.mGreen / 255.0f, m_displayColor.mBlue / 255.0f);
		}
		if (isCascadeOpacityEnabled())
		{
			child->___setCascadeOpacity(m_displayColor.mAlpha / 255.0f);
		}
		child->onActive();
	}
}

void DTransformNode::addChild(DTransformNode* child, int zOrder)
{
	addChild(child, child->getTag(), zOrder);
}

void DTransformNode::addChild(DTransformNode* child)
{
	addChild(child, child->getTag(), child->getZOrder());
}

DTransformNode* DTransformNode::getChildByTag(int tag)
{
	auto iter = std::find_if(m_children.begin(), m_children.end(), [tag](DTransformNode* child) { return child->getTag() == tag; });
	if (iter != m_children.end())
	{
		return *iter;
	}
	return NULL;
}

std::vector<DTransformNode*> DTransformNode::getChildrenByTag(int tag)
{
	std::vector<DTransformNode*> children;
	for (auto child : m_children)
	{
		if (child->getTag() == tag)
		{
			children.push_back(child);
		}
	}
	return children;
}

std::vector<DTransformNode*> DTransformNode::getChildrenByName(const std::string& name)
{
	size_t hash = std::hash<std::string>()(name);
	std::vector<DTransformNode*> children;
	for (auto child : m_children)
	{
		if (child->m_hashOfName == hash && child->m_name.compare(name) == 0)
		{
			children.push_back(child);
		}
	}
	return children;
}

void DTransformNode::removeFromParent(bool cleanup)
{
	if (m_parent)
	{
		m_parent->removeChild(this, cleanup);
	}
}

void DTransformNode::removeAllChildren(bool cleanup)
{
	for (auto child : m_children)
	{
		if (child)
		{
			child->m_parent = NULL;
			if (cleanup)
			{
				child->cleanup();
			}
		}
	}
	m_children.clear();
}

void DTransformNode::removeChild(DTransformNode* child, bool cleanup)
{
	if (child)
	{
		auto iter = std::find(m_children.begin(), m_children.end(), child);
		_detachChild(iter, cleanup);
	}
}

void DTransformNode::removeChildByTag(int tag, bool cleanup)
{
	auto iter = std::find_if(m_children.begin(), m_children.end(), [tag](DTransformNode* child) { return child->getTag() == tag; });
	_detachChild(iter, cleanup);
}

void DTransformNode::_detachChild(DArray<DTransformNode*>::iterator& iter, bool cleanup)
{
	if (iter != m_children.end())
	{
		DTransformNode* child = *iter;
		if (cleanup)
		{
			child->cleanup();
		}
		child->m_parent = NULL;
		m_children.erase(iter);
	}
}

DTransformNode& DTransformNode::setZOrder(int z)
{
	if (m_parent)
	{
		m_parent->m_bReorderChildDirty = true;
	}
	setOrderOfArrival(g_orderOfArrival++);
	m_zOrder = z;
	return *this;
}

/////////////// Actions ///////////////

bool DTransformNode::isActionRunning()
{
	return getActionNumber() != 0;
}

size_t DTransformNode::getActionNumber()
{
	return m_pActionMgr->getActionNumber(this);
}

void DTransformNode::runAction(DAction* action)
{
	m_pActionMgr->addAction(action, this);
}

void DTransformNode::stopAllActions()
{
	m_pActionMgr->removeAllActionFromTarget(this);
}

/////////////// Color ///////////////

DTransformNode& DTransformNode::setCascadeColorEnabled(bool isEnable)
{
	if (m_cascadeColorEnabled != isEnable)
	{
		m_cascadeColorEnabled = isEnable;
		if (isEnable)
		{
			_setCascadeColor(m_displayColor.mRed / 255.0f, m_displayColor.mGreen / 255.0f, m_displayColor.mBlue / 255.0f);
		}
	}
	return *this;
}

DTransformNode& DTransformNode::setCascadeOpacityEnabled(bool isEnable)
{
	if (m_cascadeOpacityEnabled != isEnable)
	{
		m_cascadeOpacityEnabled = isEnable;
		if (isEnable)
		{
			_setCascadeOpacity(m_displayColor.mAlpha / 255.0f);
		}
	}
	return *this;
}

DTransformNode& DTransformNode::setColor(const Color& color)
{
	DColor::setColor(color);
	if (m_cascadeColorEnabled)
	{
		_setCascadeColor(m_displayColor.mRed / 255.0f, m_displayColor.mGreen / 255.0f, m_displayColor.mBlue / 255.0f);
	}
	if (m_cascadeOpacityEnabled)
	{
		_setCascadeOpacity(m_displayColor.mAlpha / 255.0f);
	}
	return *this;
}

DTransformNode& DTransformNode::setColor(int r, int g, int b, int a)
{
	DColor::setColor(r, g, b, a);
	if (m_cascadeColorEnabled)
	{
		_setCascadeColor(m_displayColor.mRed / 255.0f, m_displayColor.mGreen / 255.0f, m_displayColor.mBlue / 255.0f);
	}
	if (m_cascadeOpacityEnabled)
	{
		_setCascadeOpacity(m_displayColor.mAlpha / 255.0f);
	}
	return *this;
}

DTransformNode& DTransformNode::setRGB(int r, int g, int b)
{
	DColor::setRGB(r, g, b);
	if (m_cascadeColorEnabled)
	{
		_setCascadeColor(m_displayColor.mRed / 255.0f, m_displayColor.mGreen / 255.0f, m_displayColor.mBlue / 255.0f);
	}
	return *this;
}

DTransformNode& DTransformNode::setAlpha(int a)
{
	DColor::setAlpha(a);
	if (m_cascadeOpacityEnabled)
	{
		_setCascadeOpacity(m_displayColor.mAlpha / 255.0f);
	}
	return *this;
}

void DTransformNode::_setCascadeColor(float r, float g, float b)
{
	for (auto child : m_children)
	{
		child->___setCascadeColor(r, g, b);
	}
}

void DTransformNode::_setCascadeOpacity(float a)
{
	for (auto child : m_children)
	{
		child->___setCascadeOpacity(a);
	}
}

/////////////// Accessors ///////////////

DTransformNode& DTransformNode::setVisible(bool visible)
{
	m_bIsVisible = visible;
	return *this;
}

bool DTransformNode::isVisible() const
{
	return m_bIsVisible;
}

const DVec2& DTransformNode::getPosition() const
{
	return m_pos;
}

float DTransformNode::getPositionX() const
{
	return m_pos.x;
}

float DTransformNode::getPositionY() const
{
	return m_pos.y;
}

float DTransformNode::getScaleX() const
{
	return m_scale.x;
}

float DTransformNode::getScaleY() const
{
	return m_scale.y;
}

const DVec2& DTransformNode::getScaleXY() const
{
	return m_scale;
}

float DTransformNode::getScale() const
{
	return m_scale.x;
}

float DTransformNode::getRotation() const
{
	return m_rotate;
}

const FRect& DTransformNode::getContextRect() const
{
	return m_contextRect;
}

const DVec2& DTransformNode::getAnchorPoint() const
{
	return m_anchorPoint;
}

const DVec2& DTransformNode::getAnchorPointSize() const
{
	return m_anchorPointSize;
}

/////////////// Components ///////////////

DComponent* DTransformNode::getComponent(const std::string& name)
{
	return m_componentContainer.get(name);
}

bool DTransformNode::addComponent(DComponent* component)
{
	return m_componentContainer.add(component);
}

bool DTransformNode::removeComponent(const std::string& name)
{
	return m_componentContainer.remove(name);
}

bool DTransformNode::removeComponent(DComponent* component)
{
	return m_componentContainer.remove(component);
}

void DTransformNode::removeAllComponents()
{
	m_componentContainer.removeAll();
}

void DTransformNode::setRenderEffect(RenderEffectDefinition* effect)
{
	m_renderEffect = effect;
}

/////////////// Transform ///////////////

DTransformNode& DTransformNode::setPosition(const DVec2& pos)
{
	m_pos = pos;
	m_bTransformDirty = true;
	return *this;
}

DTransformNode& DTransformNode::setPositionX(float x)
{
	m_bTransformDirty = true;
	m_pos.x = x;
	return *this;
}

DTransformNode& DTransformNode::setPositionY(float y)
{
	m_bTransformDirty = true;
	m_pos.y = y;
	return *this;
}

DTransformNode& DTransformNode::setScale(float s)
{
	m_bTransformDirty = true;
	m_scale.y = s;
	m_scale.x = s;
	return *this;
}

DTransformNode& DTransformNode::setScaleX(float sx)
{
	m_bTransformDirty = true;
	m_scale.x = sx;
	return *this;
}

DTransformNode& DTransformNode::setScaleY(float sy)
{
	m_bTransformDirty = true;
	m_scale.y = sy;
	return *this;
}

DTransformNode& DTransformNode::setRotation(float angle)
{
	m_bTransformDirty = true;
	m_rotate = angle;
	return *this;
}

DTransformNode& DTransformNode::setPosition(float x, float y)
{
	m_bTransformDirty = true;
	m_pos.set(x, y);
	return *this;
}

DTransformNode& DTransformNode::setScale(float sx, float sy)
{
	m_bTransformDirty = true;
	m_scale.set(sx, sy);
	return *this;
}

void DTransformNode::setTouchDispatcher(DTouchEventDispatcher* touchDispatcher)
{
	m_touchDispatcher = touchDispatcher;
}

DTouchEventDispatcher* DTransformNode::getTouchDispatcher()
{
	return m_touchDispatcher;
}

const std::string& DTransformNode::getName() const
{
	return m_name;
}

void DTransformNode::draw(const DMatrix& i_arg0, Graphics* i_arg1)
{
}

void DTransformNode::onActive()
{
}

DTransformNode& DTransformNode::setName(const std::string& name)
{
	m_name = name;
	m_hashOfName = std::hash<std::string>()(name);
	return *this;
}

DTransformNode& DTransformNode::setAnchorPoint(const DVec2& anchor)
{
	if (m_anchorPoint != anchor)
	{
		m_anchorPoint = anchor;
		m_anchorPointSize.x = anchor.x * m_contextRect.mWidth;
		m_anchorPointSize.y = anchor.y * m_contextRect.mHeight;
		m_bTransformDirty = true;
	}
	return *this;
}

DTransformNode& DTransformNode::setAnchorPoint(float x, float y)
{
	if (m_anchorPoint != DVec2(x, y))
	{
		m_anchorPoint.set(x, y);
		m_anchorPointSize.x = m_contextRect.mWidth * x;
		m_anchorPointSize.y = m_contextRect.mHeight * y;
		m_bTransformDirty = true;
	}
	return *this;
}

DTransformNode& DTransformNode::setContextRect(float x, float y, float width, float height)
{
	m_bTransformDirty = true;
	m_contextRect.mX = x;
	m_contextRect.mY = y;
	m_contextRect.mWidth = width;
	m_contextRect.mHeight = height;
	m_anchorPointSize.x = width * m_anchorPoint.x;
	m_anchorPointSize.y = height * m_anchorPoint.y;
	return *this;
}

DTransformNode& DTransformNode::setContentSize(const DVec2& size)
{
	m_bTransformDirty = true;
	m_contextRect.mWidth = size.x;
	m_contextRect.mHeight = size.y;
	m_anchorPointSize.x = m_anchorPoint.x * size.x;
	m_anchorPointSize.y = m_anchorPoint.y * size.y;
	return *this;
}

DVec2 DTransformNode::getContentSize() const
{
	return DVec2(m_contextRect.mWidth, m_contextRect.mHeight);
}

DTransformNode& DTransformNode::scaleToSize(float width, float height)
{
	return setScale(width / m_contextRect.mWidth, height / m_contextRect.mHeight);
}

DTransformNode& DTransformNode::scaleToHeight(float height)
{
	return setScale(height / m_contextRect.mHeight);
}

DTransformNode& DTransformNode::scaleToWidth(float width)
{
	return setScale(width / m_contextRect.mWidth);
}

DTransformNode& DTransformNode::resetRotationPoint()
{
	m_bTransformDirty = true;
	m_rotatePoint.setZero();
	return *this;
}

DTransformNode& DTransformNode::ignoreAnchorPointForPosition(bool isIgnoreAnchorPoint)
{
	if (m_ignoreAnchorPointForPosition != isIgnoreAnchorPoint)
	{
		m_ignoreAnchorPointForPosition = isIgnoreAnchorPoint;
		m_bTransformDirty = true;
	}
	return *this;
}

const DVec2 DTransformNode::getRotationPoint() const
{
	return m_rotatePoint + m_pos;
}

DVec2 DTransformNode::getAlign(const DVec2& alignPoint)
{
	return DVec2(m_contextRect.mWidth * alignPoint.x, m_contextRect.mHeight * alignPoint.y);
}

DVec2 DTransformNode::getAlign(float x, float y)
{
	return getAlign(DVec2(x, y));
}

DMatrix DTransformNode::getNodeToWorldTransform()
{
	return getNodeToParentTransform(NULL);
}

void DTransformNode::visit(Graphics* i_g)
{
	DMatrix matrix;
	visit(matrix, i_g, m_bNeedTransform);
	if (m_bIsVisible)
	{
		m_bNeedTransform = false;
	}
}

const DMatrix& DTransformNode::getNodeTransform()
{
	if (!m_bTransformDirty)
	{
		return m_transform;
	}
		DMatrix& transform = m_transform;
	float x = m_pos.x;
	float y = m_pos.y;
	if (m_ignoreAnchorPointForPosition)
	{
		x += m_anchorPointSize.x;
		y += m_anchorPointSize.y;
	}
	DVec2 anchor(m_anchorPointSize.x * m_scale.x, m_anchorPointSize.y * m_scale.y);
	if (!m_anchorPointSize.isZero())
	{
		x -= anchor.x;
		y -= anchor.y;
	}
	anchor += m_rotatePoint;
	transform.SetMatrix(UIScaleNum(x + anchor.x), UIScaleNum(y + anchor.y), MATH_DEG_TO_RAD(m_rotate));
	transform.Translate2(UIScaleNum(-anchor.x), UIScaleNum(-anchor.y));
	if (m_scale.x != 1.0f || m_scale.y != 1.0f)
	{
		transform.Scale2(m_scale.x, m_scale.y);
	}
	m_bTransformDirty = false;
	return m_transform;
}

DMatrix DTransformNode::getNodeToParentTransform(DTransformNode* ancestor)
{
	DMatrix transform(getNodeTransform());
	for (DTransformNode* parent = m_parent; parent != NULL && parent != ancestor; parent = parent->getParent())
	{
		transform = parent->getNodeTransform() * transform;
	}
	return transform;
}

DMatrix DTransformNode::getWorldToNodeTransform()
{
	DMatrix transform = getNodeToWorldTransform();
	transform.Invert();
	return transform;
}

DVec2 DTransformNode::convertTouchToNodeSpace(const Sexy::Touch& touch)
{
	return convertToNodeSpace(DVec2(UIScreenScaleNum((float)touch.location.mX), UIScreenScaleNum((float)touch.location.mY)));
}

DVec2 DTransformNode::convertToNodeSpace(const DVec2& worldPoint)
{
	DMatrix transform = getWorldToNodeTransform();
	transform.Translate2(UIScaleNum(worldPoint.x), UIScaleNum(worldPoint.y));
	return DVec2(UIScreenScaleNum(transform.tx), UIScreenScaleNum(transform.ty));
}

DVec2 DTransformNode::convertToWorldSpace(const DVec2& nodePoint)
{
	DMatrix transform = getNodeToWorldTransform();
	transform.Translate2(UIScaleNum(nodePoint.x), UIScaleNum(nodePoint.y));
	return DVec2(UIScreenScaleNum(transform.tx), UIScreenScaleNum(transform.ty));
}

DTransformNode& DTransformNode::setRotationPoint(const DVec2& pos)
{
	m_bTransformDirty = true;
	m_rotatePoint = pos - m_pos;
	return *this;
}

DTransformNode& DTransformNode::setRotationPoint(float x, float y)
{
	m_bTransformDirty = true;
	m_rotatePoint = DVec2(x, y) - m_pos;
	return *this;
}

void DTransformNode::sortAllChildren()
{
	if (m_bReorderChildDirty)
	{
		std::sort(std::begin(m_children), std::end(m_children), [](DTransformNode* a, DTransformNode* b) { return a->getZOrder() < b->getZOrder(); });
		m_bReorderChildDirty = false;
	}
}

bool DTransformNode::isCascadeColorEnabled() const
{
	return m_cascadeColorEnabled;
}

bool DTransformNode::isCascadeOpacityEnabled() const
{
	return m_cascadeOpacityEnabled;
}

bool DTransformNode::isIgnoreAnchorPointForPosition() const
{
	return m_ignoreAnchorPointForPosition;
}

bool DTransformNode::isNoCast() const
{
	return m_noCast;
}

DTransformNode& DTransformNode::setNoCast(bool i_noCast)
{
	m_noCast = i_noCast;
	return *this;
}

void DTransformNode::stopAction(DAction* action)
{
	m_pActionMgr->removeAction(action);
}

void DTransformNode::visit(const DMatrix& parentMatrix, Graphics* i_g, bool isDirty)
{
	if (m_bIsVisible)
	{
		if (isDirty || m_bTransformDirty)
		{
			m_modelViewTransform = parentMatrix * getNodeTransform();
			m_bTransformParentDirtyCall = true;
		}
		else
		{
			m_bTransformParentDirtyCall = false;
		}
		sortAllChildren();
		m_componentContainer.visit();

		int i = 0;
		for (; i < m_children.size(); i++)
		{
			DTransformNode* child = m_children.at(i);
			if (!child || child->getZOrder() >= 0)
			{
				break;
			}
			child->visit(m_modelViewTransform, i_g, m_bTransformParentDirtyCall);
		}

		if (m_renderEffect)
		{
			GraphicsAutoState autoState(i_g);
			RenderEffect* effect = i_g->Get3D()->GetEffect(m_renderEffect);
			effect->SetCurrentTechnique("Default", true);
			for (RenderEffectAutoState effectState(i_g, effect); effectState; ++effectState)
			{
				draw(m_modelViewTransform, i_g);
			}
		}
		else
		{
			draw(m_modelViewTransform, i_g);
		}

		for (; i < m_children.size(); i++)
		{
			DTransformNode* child = m_children.at(i);
			if (child)
			{
				child->visit(m_modelViewTransform, i_g, m_bTransformParentDirtyCall);
			}
		}
	}
}

void DTransformNode::setRenderEffect(const std::string& effectName)
{
	DString name(effectName);
	name = name.makeUpper();
	name = "EFFECT_" + name.replace("/", "_");
	RtWeakPtr<RenderEffectDefinition> effect = gLawnApp->mResourceManager->GetResourceForStringIdT<RenderEffectDefinition>(name, true);
	if (effect.IsValid())
	{
		setRenderEffect(effect);
	}
	else
	{
		setRenderEffect(NULL);
	}
}

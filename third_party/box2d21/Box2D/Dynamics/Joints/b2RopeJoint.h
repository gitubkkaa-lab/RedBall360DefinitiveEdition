// Box2DFlash 2.1a's b2RopeJoint (Box2D 2.2's, backported): a maximum distance between two points of two bodies.
// Added for Red Ball 4 (Tournament Edition), whose bridges and ropes use it.
#ifndef B2_ROPE_JOINT_H
#define B2_ROPE_JOINT_H

#include <Box2D/Dynamics/Joints/b2Joint.h>

namespace b21 {

struct b2RopeJointDef : public b2JointDef
{
	b2RopeJointDef()
	{
		type = e_ropeJoint;
		localAnchorA.Set(-1.0f, 0.0f);
		localAnchorB.Set(1.0f, 0.0f);
		maxLength = 0.0f;
	}

	void Initialize(b2Body* bodyA, b2Body* bodyB, const b2Vec2& anchorA, const b2Vec2& anchorB, float32 maxLength);

	b2Vec2 localAnchorA;
	b2Vec2 localAnchorB;
	float32 maxLength;
};

class b2RopeJoint : public b2Joint
{
public:
	b2Vec2 GetAnchorA() const;
	b2Vec2 GetAnchorB() const;
	b2Vec2 GetReactionForce(float32 inv_dt) const;
	float32 GetReactionTorque(float32 inv_dt) const;
	float32 GetMaxLength() const { return m_maxLength; }

protected:
	friend class b2Joint;
	b2RopeJoint(const b2RopeJointDef* data);

	void InitVelocityConstraints(const b2TimeStep& step);
	void SolveVelocityConstraints(const b2TimeStep& step);
	bool SolvePositionConstraints(float32 baumgarte);

	b2Vec2 m_localAnchor1;
	b2Vec2 m_localAnchor2;
	float32 m_maxLength;
	float32 m_length;
	b2Vec2 m_u;
	float32 m_mass;
	float32 m_impulse;
	b2LimitState m_state;
};

} // namespace b21

#endif

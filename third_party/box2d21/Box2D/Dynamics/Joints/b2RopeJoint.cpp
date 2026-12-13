// Box2DFlash 2.1a's b2RopeJoint, in C++ (see b2RopeJoint.h).
#include <Box2D/Dynamics/Joints/b2RopeJoint.h>
#include <Box2D/Dynamics/b2Body.h>
#include <Box2D/Dynamics/b2TimeStep.h>

namespace b21 {

void b2RopeJointDef::Initialize(b2Body* b1, b2Body* b2, const b2Vec2& anchor1, const b2Vec2& anchor2, float32 maxLen)
{
	bodyA = b1;
	bodyB = b2;
	localAnchorA = bodyA->GetLocalPoint(anchor1);
	localAnchorB = bodyB->GetLocalPoint(anchor2);
	maxLength = maxLen;
}

b2RopeJoint::b2RopeJoint(const b2RopeJointDef* def)
: b2Joint(def)
{
	m_localAnchor1 = def->localAnchorA;
	m_localAnchor2 = def->localAnchorB;
	m_maxLength = def->maxLength;
	m_mass = 0.0f;
	m_impulse = 0.0f;
	m_length = 0.0f;
	m_u.SetZero();
	m_state = e_inactiveLimit;
}

void b2RopeJoint::InitVelocityConstraints(const b2TimeStep& step)
{
	b2Body* b1 = m_bodyA;
	b2Body* b2 = m_bodyB;
	b2Vec2 r1 = b2Mul(b1->GetTransform().R, m_localAnchor1 - b1->GetLocalCenter());
	b2Vec2 r2 = b2Mul(b2->GetTransform().R, m_localAnchor2 - b2->GetLocalCenter());
	m_u = b2->m_sweep.c + r2 - b1->m_sweep.c - r1;
	m_length = m_u.Length();
	float32 C = m_length - m_maxLength;
	m_state = C > 0.0f ? e_atUpperLimit : e_inactiveLimit;
	if (m_length > b2_linearSlop)
	{
		m_u *= 1.0f / m_length;
	}
	else
	{
		m_u.SetZero();
		m_mass = 0.0f;
		m_impulse = 0.0f;
		return;
	}
	float32 cr1 = b2Cross(r1, m_u);
	float32 cr2 = b2Cross(r2, m_u);
	float32 invMass = b1->m_invMass + b1->m_invI * cr1 * cr1 + b2->m_invMass + b2->m_invI * cr2 * cr2;
	m_mass = invMass != 0.0f ? 1.0f / invMass : 0.0f;
	if (step.warmStarting)
	{
		m_impulse *= step.dtRatio;
		b2Vec2 P = m_impulse * m_u;
		b1->m_linearVelocity -= b1->m_invMass * P;
		b1->m_angularVelocity -= b1->m_invI * b2Cross(r1, P);
		b2->m_linearVelocity += b2->m_invMass * P;
		b2->m_angularVelocity += b2->m_invI * b2Cross(r2, P);
	}
	// (Box2DFlash keeps the impulse when not warm starting)
}

void b2RopeJoint::SolveVelocityConstraints(const b2TimeStep& step)
{
	b2Body* b1 = m_bodyA;
	b2Body* b2 = m_bodyB;
	b2Vec2 r1 = b2Mul(b1->GetTransform().R, m_localAnchor1 - b1->GetLocalCenter());
	b2Vec2 r2 = b2Mul(b2->GetTransform().R, m_localAnchor2 - b2->GetLocalCenter());
	b2Vec2 v1 = b1->m_linearVelocity + b2Cross(b1->m_angularVelocity, r1);
	b2Vec2 v2 = b2->m_linearVelocity + b2Cross(b2->m_angularVelocity, r2);
	float32 C = m_length - m_maxLength;
	float32 Cdot = b2Dot(m_u, v2 - v1);
	// predictive constraint
	if (C < 0.0f)
	{
		Cdot += step.inv_dt * C;
	}
	float32 impulse = -m_mass * Cdot;
	float32 oldImpulse = m_impulse;
	m_impulse = b2Min(0.0f, m_impulse + impulse);
	impulse = m_impulse - oldImpulse;
	b2Vec2 P = impulse * m_u;
	b1->m_linearVelocity -= b1->m_invMass * P;
	b1->m_angularVelocity -= b1->m_invI * b2Cross(r1, P);
	b2->m_linearVelocity += b2->m_invMass * P;
	b2->m_angularVelocity += b2->m_invI * b2Cross(r2, P);
}

bool b2RopeJoint::SolvePositionConstraints(float32 baumgarte)
{
	B2_NOT_USED(baumgarte);
	b2Body* b1 = m_bodyA;
	b2Body* b2 = m_bodyB;
	b2Vec2 r1 = b2Mul(b1->GetTransform().R, m_localAnchor1 - b1->GetLocalCenter());
	b2Vec2 r2 = b2Mul(b2->GetTransform().R, m_localAnchor2 - b2->GetLocalCenter());
	b2Vec2 u = b2->m_sweep.c + r2 - b1->m_sweep.c - r1;
	float32 length = u.Length();
	if (length == 0.0f) length = 1.0f;
	u *= 1.0f / length;
	float32 C = length - m_maxLength;
	C = b2Clamp(C, 0.0f, b2_maxLinearCorrection);
	float32 impulse = -m_mass * C;
	m_u = u;
	b2Vec2 P = impulse * u;
	b1->m_sweep.c -= b1->m_invMass * P;
	b1->m_sweep.a -= b1->m_invI * b2Cross(r1, P);
	b2->m_sweep.c += b2->m_invMass * P;
	b2->m_sweep.a += b2->m_invI * b2Cross(r2, P);
	b1->SynchronizeTransform();
	b2->SynchronizeTransform();
	return length - m_maxLength < b2_linearSlop;
}

b2Vec2 b2RopeJoint::GetAnchorA() const { return m_bodyA->GetWorldPoint(m_localAnchor1); }
b2Vec2 b2RopeJoint::GetAnchorB() const { return m_bodyB->GetWorldPoint(m_localAnchor2); }
b2Vec2 b2RopeJoint::GetReactionForce(float32 inv_dt) const { return (inv_dt * m_impulse) * m_u; }
float32 b2RopeJoint::GetReactionTorque(float32 inv_dt) const { B2_NOT_USED(inv_dt); return 0.0f; }

} // namespace b21

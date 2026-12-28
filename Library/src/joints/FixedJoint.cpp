/*    
    This file is a part of Stonefish.

    Stonefish is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Stonefish is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

//
//  FixedJoint.cpp
//  Stonefish
//
//  Created by Patryk Cieslak on 2/4/13.
//  Copyright (c) 2013-2026 Patryk Cieslak. All rights reserved.
//

#include "joints/FixedJoint.h"

#include <algorithm>
#include "BulletDynamics/Featherstone/btMultiBodyFixedConstraint.h"
#include "core/SimulationApp.h"
#include "core/SimulationManager.h"
#include "entities/SolidEntity.h"
#include "entities/FeatherstoneEntity.h"
#include "utils/DebugUtil.hpp"

namespace sf
{

//Opening of a jaw by more than its servo gives way, after which it does not hold any more [rad]
constexpr Scalar JAW_PLAY(0.05);

FixedJoint::FixedJoint(std::string_view uniqueName, SolidEntity* solid) 
    : Joint(uniqueName, false), attached_(false)
{
    btRigidBody* body = solid->GetRigidBody();
    
    std::unique_ptr<btGeneric6DofConstraint> fixed = std::make_unique<btGeneric6DofConstraint>(*body, Transform::getIdentity(), true);
    fixed->setAngularLowerLimit(Vector3(0,0,0));
    fixed->setAngularUpperLimit(Vector3(0,0,0));
    fixed->setLinearLowerLimit(Vector3(0,0,0));
    fixed->setLinearUpperLimit(Vector3(0,0,0));
    constraint_ = std::move(fixed);

    jSolidA_ = nullptr;
    jSolidB_ = solid;

    cInfo("Fixed joint created between the world and '%s'.", jSolidB_->GetName().c_str());
}

FixedJoint::FixedJoint(std::string_view uniqueName, SolidEntity* solidA, SolidEntity* solidB) 
    : Joint(uniqueName, false), attached_(false)
{
    btRigidBody* bodyA = solidA->GetRigidBody();
    btRigidBody* bodyB = solidB->GetRigidBody();
    Transform frameInA = solidA->GetCgTransform().inverse() * solidB->GetCgTransform();
    Transform frameInB = Transform::getIdentity(); 
    
    std::unique_ptr<btFixedConstraint> fixed = std::make_unique<btFixedConstraint>(*bodyA, *bodyB, frameInA, frameInB);
    constraint_ = std::move(fixed);
    
    jSolidA_ = solidA;
    jSolidB_ = solidB;

    cInfo("Fixed joint created between '%s' and '%s'.", jSolidA_->GetName().c_str(), jSolidB_->GetName().c_str());
}

FixedJoint::FixedJoint(std::string_view uniqueName, SolidEntity* solid, FeatherstoneEntity* fe, int linkId) 
    : Joint(uniqueName, false), attached_(false)
{
    Transform linkTransform = fe->GetLinkTransform(linkId+1);
    Transform solidTransform = solid->GetCgTransform();

    // Pivot point and frame have to be aligned with body B, otherwise the constraint explodes !!!
    Vector3 pivotInA = linkTransform.inverse() * solidTransform.getOrigin();
    Matrix3 frameInA = linkTransform.getBasis().inverse() * solidTransform.getBasis();
    Vector3 pivotInB = V0();
    Matrix3 frameInB = Matrix3::getIdentity();

    std::unique_ptr<btMultiBodyFixedConstraint> fixed = std::make_unique<btMultiBodyFixedConstraint>(
        fe->GetMultiBody(), linkId, solid->GetRigidBody(), pivotInA, pivotInB, frameInA, frameInB
    );
    fixed->setMaxAppliedImpulse(BT_LARGE_FLOAT);
    mbConstraint_ = std::move(fixed);
    
    jSolidA_ = fe->GetLink(linkId+1).solid.get();
    jSolidB_ = solid;

    cInfo("Fixed joint created between '%s' and '%s'.", jSolidA_->GetName().c_str(), jSolidB_->GetName().c_str());
}

FixedJoint::FixedJoint(std::string_view uniqueName, FeatherstoneEntity* feA, FeatherstoneEntity* feB, int linkIdA, int linkIdB)
    : Joint(uniqueName, false), attached_(false)
{
    Transform linkATransform = feA->GetLinkTransform(linkIdA+1);
    Transform linkBTransform = feB->GetLinkTransform(linkIdB+1);
    
    Vector3 pivotInA = linkATransform.inverse() * linkBTransform.getOrigin();
    Matrix3 frameInA = linkATransform.getBasis().inverse() * linkBTransform.getBasis();	
    Vector3 pivotInB = V0();
    Matrix3 frameInB = Matrix3::getIdentity();
    
    std::unique_ptr<btMultiBodyFixedConstraint> fixed = std::make_unique<btMultiBodyFixedConstraint>(
        feA->GetMultiBody(), linkIdA, feB->GetMultiBody(), linkIdB, pivotInA, pivotInB, frameInA, frameInB
    );
    fixed->setMaxAppliedImpulse(BT_LARGE_FLOAT);
    mbConstraint_ = std::move(fixed);
    
    jSolidA_ = feA->GetLink(linkIdA+1).solid.get();
    jSolidB_ = feB->GetLink(linkIdB+1).solid.get();

    cInfo("Fixed joint created between '%s' and '%s'.", jSolidA_->GetName().c_str(), jSolidB_->GetName().c_str());
}

JointType FixedJoint::GetType() const
{
    return JointType::FIXED;
}

void FixedJoint::UpdateDefinition()
{
    if(constraint_ != nullptr)
    {
        if(jSolidA_ == nullptr)
        {
            std::unique_ptr<btGeneric6DofConstraint> fixed = std::make_unique<btGeneric6DofConstraint>(*jSolidB_->GetRigidBody(), Transform::getIdentity(), true);
            fixed->setAngularLowerLimit(Vector3(0,0,0));
            fixed->setAngularUpperLimit(Vector3(0,0,0));
            fixed->setLinearLowerLimit(Vector3(0,0,0));
            fixed->setLinearUpperLimit(Vector3(0,0,0));
            constraint_ = std::move(fixed);
        }
        else
        {
            Transform frameInA = jSolidA_->GetCgTransform().inverse() * jSolidB_->GetCgTransform();
            // Frame in B is always identity
            constraint_ = std::make_unique<btFixedConstraint>(*jSolidA_->GetRigidBody(), *jSolidB_->GetRigidBody(), frameInA, Transform::getIdentity());
        }        
    }
    else if(mbConstraint_ != nullptr)
    {
        Transform linkATransform = jSolidA_->GetCgTransform();
        Transform linkBTransform = jSolidB_->GetCgTransform();
        
        Vector3 pivotInA = linkATransform.inverse() * linkBTransform.getOrigin();
        Matrix3 frameInA = linkATransform.getBasis().inverse() * linkBTransform.getBasis();	
        
        btMultiBodyFixedConstraint* fix = static_cast<btMultiBodyFixedConstraint*>(mbConstraint_.get());
        fix->setPivotInA(pivotInA);
        fix->setFrameInA(frameInA);
        // Pivot and frame in B are always identity
    }
}

void FixedJoint::SetRelease(FeatherstoneEntity* fe, size_t jointId, Scalar angle)
{
    release_ = Release{{fe, jointId}, angle};
}

void FixedJoint::SetSpring(const Vector3& axis, Scalar stiffness, Scalar compression)
{
    spring_ = Spring{axis.normalized(), stiffness, compression};
}

void FixedJoint::AddJaw(FeatherstoneEntity* fe, size_t jointId)
{
    jaws_.push_back(Jaw{{fe, jointId}, Scalar(0)});
}

void FixedJoint::AddToSimulation(SimulationManager* sm)
{
    if(attached_)
        return;
    Joint::AddToSimulation(sm);
    jSolidB_->SetCarrier(jSolidA_, sm);
    attached_ = true;
    push_.reset();
}

void FixedJoint::RemoveFromSimulation(SimulationManager* sm)
{
    if(!attached_)
        return;
    Joint::RemoveFromSimulation(sm);
    jSolidB_->SetCarrier(nullptr, sm);
    attached_ = false;
}

void FixedJoint::Update(SimulationManager* sm)
{
    if(!jaws_.empty())
        UpdateGrip(sm);
    if(attached_ && release_)
    {
        Scalar position = release_->joint.GetPosition();
        if(release_->angle > Scalar(0) ? position > release_->angle : position < release_->angle)
            LetGo(sm);
    }
    if(push_)
        PushApart();
}

void FixedJoint::LetGo(SimulationManager* sm)
{
    RemoveFromSimulation(sm);
    if(spring_ && jSolidA_ != nullptr)
    {
        Transform toA = jSolidA_->GetCgTransform().inverse();
        push_ = Push{toA * jSolidB_->GetCgTransform().getOrigin(),
                     toA.getBasis() * jSolidB_->GetOTransform().getBasis() * spring_->axis};
    }
}

void FixedJoint::PushApart()
{
    Transform frameA = jSolidA_->GetCgTransform();
    Vector3 positionB = jSolidB_->GetCgTransform().getOrigin();
    Scalar extension = push_->axis.dot(frameA.inverse() * positionB - push_->start);
    if(extension >= spring_->compression)
    {
        push_.reset();
        return;
    }
    Vector3 force = frameA.getBasis() * push_->axis * (spring_->stiffness * (spring_->compression - extension));
    jSolidB_->ApplyCentralForce(force);
    jSolidA_->ApplyCentralForce(-force);
    jSolidA_->ApplyTorque((positionB - frameA.getOrigin()).cross(-force));
}

void FixedJoint::UpdateGrip(SimulationManager* sm)
{
    if(attached_)
    {
        for(const Jaw& jaw : jaws_)
            if(btFabs(jaw.joint.GetPosition()) < btFabs(jaw.heldAt) - JAW_PLAY)
            {
                LetGo(sm);
                return;
            }
    }
    else if(IsTouchedByAllJaws(sm))
    {
        for(Jaw& jaw : jaws_)
            jaw.heldAt = jaw.joint.GetPosition();
        UpdateDefinition();
        AddToSimulation(sm);
    }
}

bool FixedJoint::IsTouchedByAllJaws(SimulationManager* sm) const
{
    for(const Jaw& jaw : jaws_)
        if(btFabs(jaw.joint.GetPosition()) < JAW_PLAY) //Open
            return false;

    std::vector<bool> touches(jaws_.size(), false);
    btDispatcher* dispatcher = sm->GetDynamicsWorld()->getDispatcher();
    for(int i=0; i<dispatcher->getNumManifolds(); ++i)
    {
        btPersistentManifold* manifold = dispatcher->getManifoldByIndexInternal(i);
        if(manifold->getNumContacts() == 0)
            continue;
        const void* first = manifold->getBody0()->getUserPointer();
        const void* second = manifold->getBody1()->getUserPointer();
        if(first != jSolidB_ && second != jSolidB_)
            continue;
        const void* other = first == jSolidB_ ? second : first;
        for(size_t k=0; k<jaws_.size(); ++k)
        {
            const RobotJoint& joint = jaws_[k].joint;
            if(other == joint.fe->GetLink(joint.fe->GetJoint(joint.id).child).solid.get())
                touches[k] = true;
        }
    }
    return std::all_of(touches.begin(), touches.end(), [](bool touch) { return touch; });
}

Scalar FixedJoint::RobotJoint::GetPosition() const
{
    Scalar position;
    btMultibodyLink::eFeatherstoneJointType type;
    fe->GetJointPosition(id, position, type);
    return position;
}

std::vector<Renderable> FixedJoint::Render()
{
    std::vector<Renderable> items(0);
    return items;
}

}

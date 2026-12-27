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
//  FixedJoint.h
//  Stonefish
//
//  Created by Patryk Cieslak on 2/4/13.
//  Copyright (c) 2013-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include <optional>
#include <vector>
#include "joints/Joint.h"

namespace sf
{
    class SolidEntity;
    class FeatherstoneEntity;
    
    //! A class representing a fixed joint.
    class FixedJoint : public Joint
    {
    public:
        //! A constructor to create fixed joint between solid and world.
        /*!
         \param uniqueName a name for the joint
         \param solid a pointer to the solid body
         */
        FixedJoint(std::string_view uniqueName, SolidEntity* solid);

        //! A constructor to create fixed joint between two solid bodies.
        /*!
         \param uniqueName a name for the joint
         \param solidA a pointer to the first solid body
         \param solidB a pointer to the second solid body
         */
        FixedJoint(std::string_view uniqueName, SolidEntity* solidA, SolidEntity* solidB);
        
        //! A constructor to create fixed joint between a solid body and a link of a multibody.
        /*!
         \param uniqueName a name for the joint
         \param solid a pointer to the solid body
         \param fe a pointer to the multibody
         \param linkId an index of the link of the multibody
         */
        FixedJoint(std::string_view uniqueName, SolidEntity* solid, FeatherstoneEntity* fe, int linkId);
        
        //! A constructor to create fixed joint between two multibodies.
        /*!
         \param uniqueName a name for the joint
         \param feA a pointer to the first multibody
         \param feB a pointer to the second multibody
         \param linkIdA an index of the link of the first multibody
         \param linkIdB an index of the link of the second multibody
         */
        FixedJoint(std::string_view uniqueName, FeatherstoneEntity* feA, FeatherstoneEntity* feB, int linkIdA, int linkIdB);

        //! A method updating the definition of the joint based on current position of bodies.
        void UpdateDefinition();

        //! A method that makes the joint let go by itself when a joint of a multibody, e.g., driven by a servo, passes an angle.
        /*!
         \param fe a pointer to the multibody
         \param jointId an index of the joint of the multibody
         \param angle the angle, positive or negative, beyond which this joint does not hold [rad]
         */
        void SetRelease(FeatherstoneEntity* fe, size_t jointId, Scalar angle);

        //! A method that puts a compressed spring between the bodies, which pushes them apart when the joint is released.
        /*!
         \param axis the direction in which the second body is pushed, in its origin frame
         \param stiffness the stiffness of the spring [N/m]
         \param compression the distance by which the spring is compressed, after which it does not push any more [m]
         */
        void SetSpring(const Vector3& axis, Scalar stiffness, Scalar compression);

        //! A method that adds a jaw of a gripper. The joint holds the second body from when all jaws touch it until one of them opens.
        /*!
         \param fe a pointer to the multibody
         \param jointId an index of the joint that moves the jaw, which is open at zero
         */
        void AddJaw(FeatherstoneEntity* fe, size_t jointId);

        //! A method called at the beginning of each simulation step.
        /*!
         \param sm a pointer to the simulation manager
         */
        void Update(SimulationManager* sm);

        //! A method adding the joint to the simulation.
        /*!
         \param sm a pointer to the simulation manager
         */
        void AddToSimulation(SimulationManager* sm);

        //! A method removing the joint from the simulation.
        /*!
         \param sm a pointer to the simulation manager
         */
        void RemoveFromSimulation(SimulationManager* sm);

        //! A method implementing the rendering of the joint.
        std::vector<Renderable> Render();
        
        //! A method returning the type of the joint.
        JointType GetType() const;

    private:
        struct RobotJoint
        {
            FeatherstoneEntity* fe;
            size_t id;

            Scalar GetPosition() const;
        };

        struct Release
        {
            RobotJoint joint;
            Scalar angle;
        };

        struct Spring
        {
            Vector3 axis; //In the origin frame of the second body
            Scalar stiffness;
            Scalar compression;
        };

        struct Push
        {
            Vector3 start; //Of the second body, in the frame of the first one
            Vector3 axis; //In the frame of the first body
        };

        struct Jaw
        {
            RobotJoint joint;
            Scalar heldAt; //Position of the joint when the body was gripped
        };

        void LetGo(SimulationManager* sm);
        void PushApart();
        void UpdateGrip(SimulationManager* sm);
        bool IsTouchedByAllJaws(SimulationManager* sm) const;

        bool attached_;
        std::optional<Release> release_;
        std::optional<Spring> spring_;
        std::optional<Push> push_; //While the spring relaxes
        std::vector<Jaw> jaws_;
    };
}

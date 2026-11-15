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
//  Ocean.h
//  Stonefish
//
//  Created by Patryk Cieslak on 19/10/17.
//  Copyright (c) 2017-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include <SDL2/SDL_mutex.h>
#include "core/MaterialManager.h"
#include "entities/ForcefieldEntity.h"
#include "graphics/OpenGLOcean.h"
#include "actuators/Actuator.h"

namespace sf
{
    //! A structure holding the settings of the hydrodynamics computation.
    struct HydrodynamicsSettings
    {
        bool dampingForces;
        bool reallisticBuoyancy;
    };
    
    class VelocityField;
    
    //! A class implementing an ocean.
    class Ocean : public ForcefieldEntity
    {
    public:
        //! A constructor.
        /*!
         \param uniqueName a name for the ocean
         \param waves the state of the ocean (waves enabled when >0)
         \param l a pointer to the liquid that is filling the ocean (normally water)
         */
        Ocean(std::string_view uniqueName, Scalar waves, Fluid l);

        //! A method to set the environmental conditions.
        /*!
         \param waterTemp the temperature of the water at the surface [degC]
        */
        void SetConditions(Scalar waterTemp);

        //! A method used to add a velocity field to the ocean.
        /*!
         \param field a pointer to a velocity field object
         */
        void AddVelocityField(std::unique_ptr<VelocityField> field);
        
        //! A method running the hydrodynamics computation.
        /*!
         \param world a pointer to the dynamics world
         \param co a pointer to the collision object
         \param recompute a flag deciding if hydrodynamic forces need to be recomputed
         */
        void ApplyFluidForces(btDynamicsWorld* world, btCollisionObject* co, bool recompute);
        
        //! A method returning the water velocity.
        /*!
         \param point the point in the ocean where the velocity should be measured [m]
         \return fluid velocity at specified point [m/s]
         */
        Vector3 GetFluidVelocity(const Vector3& point) const;
        glm::vec3 GetFluidVelocity(const glm::vec3& point) const;
        
        //! A method checking if a point is inside fluid
        /*!
         \param point the position of a point to be checked [m]
         \return is the point inside fluid?
         */
        bool IsInsideFluid(const Vector3& point);
        
        //! A method returning the hydrostatic pressure of the fluid at the specified point.
        /*!
         \param point the position of the measurement point [m]
         \return the hydrostatic pressure [Pa]
         */
        Scalar GetPressure(const Vector3& point);
        
        //! A method returning the depth of the ocean at the specified point.
        /*!
         \param point the position of the measurement point [m]
         \return the distance from the point to the surfacer of fluid [m]
         */
        Scalar GetDepth(const Vector3& point);
        GLfloat GetDepth(const glm::vec3& point);
        
        //! A method to enable all defined velocity fields.
        void EnableVelocityFields();
        
        //! A method to disable all defined velocity fields.
        void DisableVelocityFields();

        //! A method updating the velocity field data in the OpenGL ocean.
        void UpdateVelocityFieldsData();
        
        //! A method that removes all defined velocity fields.
        void ClearVelocityFields();

        //! A method used to setup the properties of the water.
        /*!
         \param jerlov the type of water according to Jerlov (I-9C) <0,1>
         */
        void SetWaterType(Scalar jerlov);

        //! A method used to define the optical properties of the water directly (e.g. fitted to images of the real water),
        //! overriding the ones defined by the type of water (visual effect).
        /*!
         \param absorption the absorption coefficients for the red, green and blue light [m^-1] (negative components are not changed)
         \param scattering the scattering coefficients for the red, green and blue light [m^-1] (negative components are not changed)
         */
        void SetWaterOptics(const Vector3& absorption, const Vector3& scattering);

        //! A method returning the optical properties of the water.
        /*!
         \param absorption the output of the absorption coefficients for the red, green and blue light [m^-1]
         \param scattering the output of the scattering coefficients for the red, green and blue light [m^-1]
         */
        void GetWaterOptics(Vector3& absorption, Vector3& scattering) const;

        //! A method to set the amplitude of capillary ripples covering the water surface (visual effect, including caustics).
        /*!
         \param rmsSlope the root mean square slope of the surface [rad] (0 means perfectly flat surface)
         */
        void SetRipples(Scalar rmsSlope);

        //! A method to set the bottom under the water, which reflects light up (visual effect, e.g. the floor of a pool).
        /*!
         \param depth the depth of the bottom below the surface [m]
         \param albedo the diffuse reflectance of the bottom (0 means no bottom)
         */
        void SetBottom(Scalar depth, Scalar albedo);

        //! A method to enable rendering of suspended particles (underwater snow).
        void SetParticles(bool enabled);

        //! A method informing if the particles are enabled.
        bool HasParticles() const;

        //! A method to enable rendering of caustics (focusing of the sun light by the surface ripples).
        void SetCaustics(bool enabled);

        //! A method informing if the caustics are enabled.
        bool HasCaustics() const;

        //! A method returning the type of the water.
        Scalar GetWaterType() const;
          
        //! A method informing if the ocean waves are simulated.
        bool HasWaves() const;
        
        //! A method returning a pointer to the fluid filling the ocean.
        Fluid GetLiquid() const;
        
        //! A method returning a pointer to the OpenGL object implementing the ocean.
        OpenGLOcean* GetOpenGlOcean();

        //! A method giving direct access to the defined velocity fields.
        /*!
         \param index an id of the current
         \return pointer to the current object
         */
        VelocityField* GetVelocityField(size_t index);

        //! A method returning the type of the force field.
        ForcefieldType GetForcefieldType();
        
        //! A method initializing the rendering of the ocean.
        /*!
         \param hydrodynamics a pointer to a mutex
         */
        void InitGraphics(SDL_mutex* hydrodynamics);
        
        //! A method implementing the rendering of the force field.
        std::vector<Renderable> Render();

        //! A method implementing the rendering of the ocean force field.
        std::vector<Renderable> Render(const std::vector<std::unique_ptr<Actuator, ActuatorDeleter>>& act);
        
    private:
        Fluid liquid_;
        std::vector<std::unique_ptr<VelocityField>> velocityFields_;
        std::unique_ptr<OpenGLOcean> glOcean_;
        OceanCurrentsUBO glOceanCurrentsUBOData_;
        Scalar depth_;
        Scalar waterType_;
        Scalar salinity_;
        Scalar oceanState_;
        bool velocityFieldsEnabled_;
        Renderable wavesDebug_;
    };
}

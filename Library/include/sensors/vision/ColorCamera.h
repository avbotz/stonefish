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
//  ColorCamera.h
//  Stonefish
//
//  Created by Patryk Cieslak on 4/5/18.
//  Copyright (c) 2018-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include <functional>
#include <array>
#include "sensors/vision/Camera.h"
#include "graphics/OpenGLDataStructs.h"

namespace sf
{
    class OpenGLRealCamera;
    
    //! A class representing a color camera.
    class ColorCamera : public Camera
    {
    public:
        //! A constructor.
        /*!
         \param uniqueName a name for the sensor
         \param resolutionX the horizontal resolution [pix]
         \param resolutionY the vertical resolution[pix]
         \param hFOVDeg the horizontal field of view [deg]
         \param frequency the sampling frequency of the sensor [Hz] (-1 if updated every simulation step)
         \param near the minimum drawing distance [m]
         \param far the maximum drawing distance [m]
         */
        ColorCamera(std::string_view uniqueName, unsigned int resolutionX, unsigned int resolutionY, Scalar hFOVDeg, Scalar frequency = Scalar(-1),
           Scalar near = Scalar(STD_NEAR_PLANE_DISTANCE), Scalar far = Scalar(STD_FAR_PLANE_DISTANCE)); //Rendering options
                
        //! A method performing internal sensor state update.
        /*!
         \param dt the step time of the simulation [s]
         */
        void InternalUpdate(Scalar dt) override;
        
        //! A method used to setup the OpenGL camera transformation.
        /*!
         \param eye the position of the camera eye [m]
         \param dir a unit vector parallel to the optical axis of the camera
         \param up a unit vector pointing up (from center of image to the top edge of the image)
         */
        void SetupCamera(const Vector3& eye, const Vector3& dir, const Vector3& up) override;
        
        //! A method used to inform about new data.
        /*!
         \param index the id of the OpenGL camera uploading the data
         */
        void NewDataReady(void* data, unsigned int index = 0) override;
        
        //! A method used to set a callback function called when new data is available.
        /*!
         \param callback a function to be called
         */
        void InstallNewDataHandler(std::function<void(ColorCamera*)> callback);
        
        //! A method used to set the exposure compensation factor.
        /*!
         \param comp the exposure compensation value [EV]
         */
        void SetExposureCompensation(Scalar comp);
        
        //! A method returning the exposure compensation factor [EV].
        Scalar GetExposureCompensation() const;

        //! A method used to set the distortion of the lens (plumb bob model, as used by camera calibration tools).
        /*!
         \param k1 the first radial distortion coefficient
         \param k2 the second radial distortion coefficient
         \param p1 the first tangential distortion coefficient
         \param p2 the second tangential distortion coefficient
         \param k3 the third radial distortion coefficient
         */
        void SetDistortion(Scalar k1, Scalar k2, Scalar p1, Scalar p2, Scalar k3 = Scalar(0));

        //! A method returning the distortion coefficients of the lens (k1, k2, p1, p2, k3).
        std::array<Scalar, 5> GetDistortion() const;

        //! A method used to set the relative loss of light in the corners of the image (vignetting).
        /*!
         \param v the fraction of light lost in the corners <0,1>
         */
        void SetVignetting(Scalar v);

        //! A method used to set the noise of the image sensor.
        /*!
         \param readNoise the standard deviation of the noise independent of the signal, as a fraction of the full signal
         \param shotNoise the standard deviation of the noise at full signal, as a fraction of the full signal (it grows with the square root of the signal)
         */
        void SetNoise(Scalar readNoise, Scalar shotNoise);

        //! A method used to set fixed white balance gains.
        /*!
         \param gains the gains of the red, green and blue channels
         */
        void SetWhiteBalance(const Vector3& gains);

        //! A method used to enable automatic white balance, which drives the mean color of the image towards gray, like in consumer cameras.
        /*!
         \param limit the maximum gain of the red and blue channels, relative to the green one (and the inverse of the minimum)
         \param timeConstant the time constant of the adaptation [s]
         */
        void SetAutoWhiteBalance(Scalar limit, Scalar timeConstant);

        //! A method used to set the exposure time, which defines the blur caused by the motion of the camera.
        /*!
         \param t the exposure time [s] (0 to disable the motion blur)
         */
        void SetExposureTime(Scalar t);

        //! A method returning the exposure time [s].
        Scalar GetExposureTime() const;

        //! A method updating the transform and the velocity of the camera.
        void UpdateTransform() override;
    
        //! A method returning the pointer to the image data.
        /*!
         \param index the id of the OpenGL camera for which the data pointer is requested
         \return pointer to the image data buffer
         */
        void* GetImageDataPointer(unsigned int index = 0);
        
        //! A method returning the type of the vision sensor.
        VisionSensorType GetVisionSensorType() const override;
        
        //! A method returning a pointer to the underlaying OpenGLView object.
        OpenGLView* GetOpenGlView() const override;

        //! A method returning the construction info for the sensor.
        static ConstructInfo GetConstructInfo();

        //! A method constructing the sensor based on info structure.
        /*!
         \param info a construction info structure
        */
        static std::unique_ptr<ColorCamera> Construct(std::string_view uniqueName, Scalar frequency, ConstructInfo& info);

    private:
        void InitGraphics(bool& seesParticles);
        
        OpenGLRealCamera* glCamera_;
        glm::vec2 depthRange_;
        Scalar exposureComp_;
        void ApplySensorModel();
        std::array<Scalar, 5> distortion_;
        Scalar vignetting_;
        Scalar readNoise_;
        Scalar shotNoise_;
        bool wbAuto_;
        Vector3 wbGains_;
        Scalar wbLimit_;
        Scalar wbTimeConstant_;
        Scalar exposureTime_;
        GLubyte* imageData_;
        std::function<void(ColorCamera*)> newDataCallback_;
    };
}

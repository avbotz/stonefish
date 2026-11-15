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
//  OpenGLRealCamera.h
//  Stonefish
//
//  Created by Patryk Cieslak on 12/12/12.
//  Copyright (c) 2012-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include "graphics/OpenGLCamera.h"
#include <random>

namespace sf
{
    class ColorCamera;
 
    //! A class implementing a real camera in OpenGL.
    class OpenGLRealCamera : public OpenGLCamera
    {
    public:
        //! A constructor.
        /*!
         \param eyePosition the position of the camera eye in world space [m]
         \param direction a unit vector parallel to the camera optical axis
         \param cameraUp a unit vector pointing to the top edge of the image
         \param originX the x coordinate of the view origin in the program window [px]
         \param originY the y coordinate of the view origin in the program window [px]
         \param width the width of the view [px]
         \param height the height of the view [px]
         \param horizontalFovDeg the horizontal field of view of the camera [deg]
         \param range the minimum and maximum rendering distance of the camera [m]
         \param continuousUpdate a flag indicating if this camera has to be always updated
         */
        OpenGLRealCamera(glm::vec3 eyePosition, glm::vec3 direction, glm::vec3 cameraUp,
                         GLint originX, GLint originY, GLint width, GLint height,
                         GLfloat horizontalFovDeg, glm::vec2 range, bool continuousUpdate);
        
        //! A destructor.
        ~OpenGLRealCamera();
        
        //! A method to render the low dynamic range (final) image to the screen.
        /*!
         \param destinationFBO the id of the framebuffer used as the destination for rendering
         \param updated a flag indicating if view content was updated
         */
        void DrawLDR(GLuint destinationFBO, bool updated) override;
        
        //! A method that sets up the camera.
        void SetupCamera();
        
        //! A method used to set up the camera.
        /*!
         \param eye the position of the camera [m]
         \param dir a unit vector parallel to the camera optical axis
         \param up a unit vector pointing to the top edge of the image
         */
        void SetupCamera(glm::vec3 eye, glm::vec3 dir, glm::vec3 up);
        
        //! A method that updates camera world transform.
        void UpdateTransform();
        
        //! A method that flags the camera as needing update.
        void Update();
        
        //! A method returning the view matrix.
        glm::mat4 GetViewMatrix() const override;
        
        //! A method returning the eye position.
        glm::vec3 GetEyePosition() const override;
        
        //! A method returning a unit vector parallel to the optical axis of the camera.
        glm::vec3 GetLookingDirection() const override;
        
        //! A method returning a unit vector pointing to the top edge of the image.
        glm::vec3 GetUpDirection() const override;
        
        //! A method returning the type of the view.
        ViewType GetType() const override;
        
        //! A method to set a pointer to a camera sensor.
        /*!
         \param cam a pointer to a camera sensor
         */
        void SetCamera(ColorCamera* cam);
         
        //! A method that informs if the camera needs update.
        bool NeedsUpdate() override;

        //! A method to set the distortion of the lens (plumb bob model). The scene is rendered with a field of view
        //! covering the whole distorted image, which is then resampled.
        /*!
         \param k1 the first radial distortion coefficient
         \param k2 the second radial distortion coefficient
         \param p1 the first tangential distortion coefficient
         \param p2 the second tangential distortion coefficient
         \param k3 the third radial distortion coefficient
         */
        void SetDistortion(GLfloat k1, GLfloat k2, GLfloat p1, GLfloat p2, GLfloat k3);

        //! A method informing if the lens has distortion.
        bool HasDistortion() const;

        //! A method returning the parameters needed to resample an image rendered with this camera's projection
        //! according to the distortion of its lens.
        /*!
         \param tanHalfFov tangents of the half of the horizontal and vertical field of view of the sensor
         \param renderScale ratio of the tangents of the half field of view of the rendered image and of the sensor
         \param radial radial distortion coefficients (k1, k2, k3)
         \param tangential tangential distortion coefficients (p1, p2)
         */
        void GetDistortion(glm::vec2& tanHalfFov, GLfloat& renderScale, glm::vec3& radial, glm::vec2& tangential) const;

        //! A method to set the relative loss of light in the corners of the image (vignetting).
        void SetVignetting(GLfloat v);

        //! A method to set the noise of the image sensor.
        /*!
         \param readNoise the standard deviation of the noise independent of the signal, as a fraction of the full signal
         \param shotNoise the standard deviation of the noise at full signal, as a fraction of the full signal (it grows with the square root of the signal)
         */
        void SetNoise(GLfloat readNoise, GLfloat shotNoise);

        //! A method to set fixed white balance gains.
        /*!
         \param gains the gains of the red, green and blue channels
         */
        void SetWhiteBalance(glm::vec3 gains);

        //! A method to enable automatic white balance, which drives the mean color of the image towards gray.
        /*!
         \param limit the maximum gain of the red and blue channels, relative to the green one (and the inverse of the minimum)
         \param timeConstant the time constant of the adaptation [s]
         */
        void SetAutoWhiteBalance(GLfloat limit, GLfloat timeConstant);

        //! A method returning the current white balance gains.
        glm::vec3 GetWhiteBalance() const;

        //! A method to set the exposure time, used to render the blur caused by the motion of the camera.
        /*!
         \param t the exposure time [s] (0 to disable the motion blur)
         */
        void SetExposureTime(GLfloat t);

        //! A method to set the velocity of the camera, in its view space (x right, y up, z backwards).
        /*!
         \param linear the linear velocity of the camera [m s^-1]
         \param angular the angular velocity of the camera [rad s^-1]
         */
        void SetVelocity(glm::vec3 linear, glm::vec3 angular);
        
    private:
        ColorCamera* camera_;
        GLuint cameraFBO_;
        GLuint cameraColorTex_[2];
        GLuint cameraPBO_;
        
        glm::mat4 cameraTransform_;
        glm::vec3 eye_;
        glm::vec3 dir_;
        glm::vec3 up_;
        glm::vec3 tempEye_;
        glm::vec3 tempDir_;
        glm::vec3 tempUp_;
        bool needsUpdate_;
        bool newData_;

        void DrawMotionBlur();
        void UpdateProjection();
        void UpdateAutoWhiteBalance(const GLubyte* image);

        //Lens and image sensor
        GLfloat sensorFovx_; //Horizontal field of view of the sensor (the rendered one is different when the lens has distortion)
        glm::vec3 radialDistortion_;
        glm::vec2 tangentialDistortion_;
        GLfloat renderScale_;
        GLfloat vignetting_;
        glm::vec2 noise_;
        std::mt19937 noiseRng_;
        bool wbAuto_;
        GLfloat wbLimit_;
        GLfloat wbTimeConstant_;
        glm::vec3 wbGains_; //Gains with the green one equal to 1
        double wbTime_; //Capture time of the last image used by the automatic white balance
        GLfloat exposureTime_;
        glm::vec3 linearVelocity_;
        glm::vec3 angularVelocity_;
        glm::vec3 tempLinearVelocity_;
        glm::vec3 tempAngularVelocity_;
    };
}


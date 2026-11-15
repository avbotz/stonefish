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
//  SegmentationCamera.h
//  Stonefish
//
//  Created by Patryk Cieslak on 14/03/25.
//  Copyright (c) 2025-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include <functional>
#include "sensors/vision/Camera.h"
#include "graphics/OpenGLDataStructs.h"

namespace sf
{
    class OpenGLSegmentationCamera;
    
    //! A structure describing the bounding box of an object in a segmentation image.
    struct SegmentationBox
    {
        unsigned short id; //Pixel value of the object: an index of SimulationManager::GetSegmentationLabels()
        unsigned int xMin; //Leftmost column [pix]
        unsigned int yMin; //Top row [pix]
        unsigned int xMax; //Rightmost column [pix]
        unsigned int yMax; //Bottom row [pix]
        unsigned int pixels; //Number of visible pixels of the object
    };

    //! A class representing an optical flow camera.
    class SegmentationCamera : public Camera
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
        SegmentationCamera(std::string_view uniqueName, unsigned int resolutionX, unsigned int resolutionY, Scalar hFOVDeg, Scalar frequency = Scalar(-1), 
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
        void InstallNewDataHandler(std::function<void(SegmentationCamera*)> callback);

        //! A method pairing the camera with another camera, so that it segments that camera's images.
        /*!
         The segmentation is then rendered in the same frames as the other camera, from its viewpoint and with its projection,
         whenever it is due according to the rate of this camera. Both report the same capture time for these frames.
         \param cam a pointer to a camera with the same resolution, which is not a segmentation camera
         \return true if the cameras were paired
         */
        bool PairWith(Camera* cam);

        //! A method returning the pointer to the image data.
        /*!
         \param index the id of the OpenGL camera for which the data pointer is requested
         \return pointer to the image data buffer
         */
        void* GetImageDataPointer(unsigned int index = 0);

        //! A method returning a pointer to the visualisation image data.
        GLubyte* GetDisplayDataPointer();

        //! A method computing the bounding boxes of the visible parts of the objects in the current image, e.g. to annotate
        //! the image of a paired camera. It can only be called from the new data handler, when the image data is available.
        /*!
         \param minPixels the minimum number of visible pixels of an object to be included
         \return a list of bounding boxes, ordered by the pixel value of the objects (the background and ocean particles are skipped)
         */
        std::vector<SegmentationBox> ComputeBoundingBoxes(unsigned int minPixels = 1) const;
        
        //! A method returning the type of the vision sensor.
        VisionSensorType GetVisionSensorType() const override;

        //! The pixel value of ocean particles (marine snow), which belong to no object.
        /*!
         Other pixel values index SimulationManager::GetSegmentationLabels(), with 0 being the background.
         */
        static constexpr unsigned short OCEAN_PARTICLES_ID = 65534;

        //! A method returning a pointer to the underlaying OpenGLView object.
        OpenGLView* GetOpenGlView() const override;

        //! A method returning the construction info for the sensor.
        static ConstructInfo GetConstructInfo();

        //! A method constructing the sensor based on info structure.
        /*!
         \param info a construction info structure
        */
        static std::unique_ptr<SegmentationCamera> Construct(std::string_view uniqueName, Scalar frequency, ConstructInfo& info);
        
    private:
        void InitGraphics(bool& seesParticles);
        
        OpenGLSegmentationCamera* glCamera_;
        GLushort* segmentationData_;
        std::vector<GLubyte> displayData_;
        glm::vec2 depthRange_;
        std::function<void(SegmentationCamera*)> newDataCallback_;
    };
}

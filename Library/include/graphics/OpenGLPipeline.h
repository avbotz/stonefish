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
//  OpenGLPipeline.h
//  Stonefish
//
//  Created by Patryk Cieslak on 30/03/2014.
//  Copyright (c) 2014-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include <SDL2/SDL_thread.h>
#include <deque>
#include <chrono>
#include "StonefishCommon.h"
#include "graphics/OpenGLDataStructs.h"

namespace sf
{
    class SimulationManager;
    class OpenGLContent;
    class OpenGLCamera;

    //! A class implementing the OpenGL rendering pipeline.
    class OpenGLPipeline
    {
    public:
        //! A constructor.
        /*!
         \param s a structure containing the render settings
         \param h a structure containing the helper rendering options
         */
        OpenGLPipeline(RenderSettings s, HelperSettings h);
        
        //! A destructor.
        ~OpenGLPipeline();
        
        //! A method that constitutes the main rendering pipeline.
        /*!
         \param sim a pointer to the simulation manager
         \param onlyIfUpdated a flag to skip the frame when no view needs to be rendered
         \return false if the frame was skipped
         */
        bool Render(SimulationManager* sim, bool onlyIfUpdated = false);
        
        //! A method to add renderable objects to the rendering queue.
        /*!
         \param r a renderable object
         */
        void AddToDrawingQueue(const Renderable& r);
		
		//! A method to add multiple renderable objects to the rendering queue.
		/*!
		 \param r a vector of renderable objects
		 */
        void AddToDrawingQueue(const std::vector<Renderable>& r);

        //! A method to add multiple renderable objects to the selected objects rendering queue.
		/*!
		 \param r a vector of renderable objects
		 */
        void AddToSelectedDrawingQueue(const std::vector<Renderable>& r);
		
        //! A method that draws all normal objects. Where they are shaded (drawing modes FULL and UNDERWATER), or only their
        //! depth is drawn (FLAT), the objects with transparent looks are left out, to be drawn with DrawTransparentObjects().
        void DrawObjects();

        //! A method that draws the objects with transparent looks, blended with what was drawn before, from the farthest
        //! to the closest one to the eye of the current view. They are tested against the depth buffer but not written to it.
        void DrawTransparentObjects();
		
		//! A method that draws all lights.
		void DrawLights();
        
        //! A method that blits the screen FBO to the main framebuffer.
        void DrawDisplay();
        
        //! A method that clears the drawing queue.
        void PurgeDrawingQueue();

        //! A method that clears the drawing queue for selected objects.
        void PurgeSelectedDrawingQueue();

        //! A method that informs if the drawing queue is empty.
        bool IsDrawingQueueEmpty();
        
        //! A method to get mutex of the drawing queue for thread safeness.
        SDL_mutex* GetDrawingQueueMutex();
        
        //! A method returning a copy of the render settings.
        RenderSettings GetRenderSettings() const;
        
        //! A method returning a reference to the helper object settings.
        HelperSettings& GetHelperSettings();

        //! A method returning the screen texture, used for generating GUI background.
        GLuint GetScreenTexture();
        
        //! A method returning a pointer to the OpenGL content manager.
        OpenGLContent* GetContent();

        //! A method informing the pipeline that the window is minimized, so that its view need not be rendered.
        void SetWindowMinimized(bool minimized);

        //! A method to enable lock-stepped rendering of the sensor views: each of their frames shows the state of the simulation
        //! at the step in which it was due, as handed over by the simulation with SetDueViews(), and no frame is skipped.
        /*!
         \param enabled a flag specifying if the lock-stepped rendering should be used
         */
        void SetLockStep(bool enabled);

        //! A method informing if the lock-stepped rendering of the sensor views is enabled.
        bool IsLockStep() const;

        //! A method returning the sensor views that are due, in lock-stepped rendering. It marks them as not due any more.
        //! Called by the simulation thread, right after the sensors were updated.
        std::vector<unsigned int> CollectDueViews();

        //! A method handing over the sensor views to render with the current content of the drawing queue.
        //! Called by the simulation thread, with the drawing queue mutex locked.
        /*!
         \param views a list of indices of the views that are due
         */
        void SetDueViews(const std::vector<unsigned int>& views);

        //! A method informing if the views handed over with SetDueViews() were not rendered yet (drawing queue mutex locked).
        bool IsFramePending() const;

        //! A method returning the condition signalled when the views handed over with SetDueViews() were rendered.
        SDL_cond* GetFrameRenderedCondition();
        
    private:
        void DrawScene(OpenGLCamera* camera, bool underwater);
        void PerformDrawingQueueCopy(SimulationManager* sim, std::vector<unsigned int>& dueViews);
        void DrawRenderable(const Renderable& r);
        void DrawHelpers();
        
        RenderSettings rSettings_;
        HelperSettings hSettings_;
        std::vector<Renderable> drawingQueue_;
        std::vector<Renderable> drawingQueueCopy_;
        size_t firstTransparent_; //Objects with transparent looks are at the end of the copy of the drawing queue
        std::vector<Renderable> selectedDrawingQueue_;
        std::vector<Renderable> selectedDrawingQueueCopy_;
        SDL_mutex* drawingQueueMutex_;
        SDL_cond* frameRendered_;
        bool lockStep_;
        bool framePending_; //Views handed over by the simulation are not rendered yet
        std::vector<unsigned int> dueViews_; //Views to render with the content of the drawing queue (lock-stepped rendering)
        std::deque<unsigned int> viewsQueue_;
        GLuint screenFBO_;
        GLuint screenTex_;
        std::unique_ptr<OpenGLContent> content_;
        Scalar lastSimTime_;
        Scalar causticsDt_;
        std::chrono::steady_clock::time_point lastWindowFrame_;
        std::chrono::steady_clock::time_point lastSensorFrame_;
        std::chrono::steady_clock::time_point lastFastFrame_;
        unsigned int framesSinceFast_; //Calls to Render() since the fastest camera was rendered
        bool windowMinimized_;
        std::vector<std::chrono::steady_clock::time_point> viewQueued_; //When each view became due
        std::vector<std::chrono::steady_clock::time_point> viewRendered_; //When each view was last rendered
        std::vector<double> viewPeriod_; //Average time between renders of each sensor view [s]
    };
}

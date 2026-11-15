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
//  OpenGLRealCamera.cpp
//  Stonefish
//
//  Created by Patryk Cieslak on 12/12/12.
//  Copyright (c) 2012-2026 Patryk Cieslak. All rights reserved.
//

#include "graphics/OpenGLRealCamera.h"

#include "core/SimulationManager.h"
#include "core/GraphicalSimulationApp.h"
#include "sensors/vision/ColorCamera.h"
#include "graphics/OpenGLState.h"
#include "graphics/GLSLShader.h"
#include "graphics/OpenGLPipeline.h"
#include "graphics/OpenGLContent.h"

namespace sf
{

OpenGLRealCamera::OpenGLRealCamera(glm::vec3 eyePosition, glm::vec3 direction, glm::vec3 cameraUp,
                                   GLint x, GLint y, GLint width, GLint height,
                                   GLfloat horizontalFovDeg, glm::vec2 range, bool continuousUpdate) 
                                   : OpenGLCamera(x, y, width, height, range)
{
    needsUpdate_ = false;
    newData_ = false;
    continuous_ = continuousUpdate;
    camera_ = nullptr;
    cameraFBO_ = 0;
    
    //Lens and image sensor
    radialDistortion_ = glm::vec3(0.f);
    tangentialDistortion_ = glm::vec2(0.f);
    renderScale_ = 1.f;
    vignetting_ = 0.f;
    noise_ = glm::vec2(0.f);
    noiseRng_.seed(SimulationManager::GenerateRandomSeed());
    wbAuto_ = false;
    wbLimit_ = 2.f;
    wbTimeConstant_ = 1.f;
    wbGains_ = glm::vec3(1.f);
    wbTime_ = -1.0;
    exposureTime_ = 0.f;
    linearVelocity_ = angularVelocity_ = tempLinearVelocity_ = tempAngularVelocity_ = glm::vec3(0.f);
    
    //Setup view
    SetupCamera(eyePosition, direction, cameraUp);
    //Setup projection
    sensorFovx_ = horizontalFovDeg/180.f * M_PI;
    UpdateProjection();

    UpdateTransform();
}

void OpenGLRealCamera::UpdateProjection()
{
    //With lens distortion the scene is rendered with the field of view that covers the whole distorted image
    GLfloat tanX = tanf(sensorFovx_/2.f);
    GLfloat tanY = (GLfloat)viewportHeight_/(GLfloat)viewportWidth_ * tanX;
    renderScale_ = 1.f;
    if(HasDistortion())
    {
        //Positions in the ideal image of the points seen along the border of the distorted one
        GLfloat scale = 0.f;
        constexpr int n = 32;
        for(int i=0; i<4*n; ++i)
        {
            GLfloat t = (GLfloat)(i % n)/(GLfloat)n * 2.f - 1.f;
            glm::vec2 xd;
            switch(i/n)
            {
                case 0: xd = glm::vec2(t * tanX, -tanY); break;
                case 1: xd = glm::vec2(tanX, t * tanY); break;
                case 2: xd = glm::vec2(-t * tanX, tanY); break;
                default: xd = glm::vec2(-tanX, -t * tanY); break;
            }
            glm::vec2 x = xd;
            for(int h=0; h<8; ++h) //Same iteration as in the shaders
            {
                GLfloat r2 = glm::dot(x, x);
                GLfloat radial = 1.f + r2 * (radialDistortion_.x + r2 * (radialDistortion_.y + r2 * radialDistortion_.z));
                glm::vec2 tangential(2.f * tangentialDistortion_.x * x.x * x.y + tangentialDistortion_.y * (r2 + 2.f * x.x * x.x),
                                     tangentialDistortion_.x * (r2 + 2.f * x.y * x.y) + 2.f * tangentialDistortion_.y * x.x * x.y);
                x = (xd - tangential)/std::max(radial, 1e-3f);
            }
            scale = std::max(scale, std::max(fabsf(x.x)/tanX, fabsf(x.y)/tanY));
        }
        renderScale_ = glm::clamp(scale, 0.25f, 4.f);
    }
    fovx_ = 2.f * atanf(renderScale_ * tanX);
    GLfloat fovy = 2.f * atanf(renderScale_ * tanY);
    projection_ = glm::perspectiveFov(fovy, (GLfloat)viewportWidth_, (GLfloat)viewportHeight_, near_, far_);
}

void OpenGLRealCamera::SetDistortion(GLfloat k1, GLfloat k2, GLfloat p1, GLfloat p2, GLfloat k3)
{
    radialDistortion_ = glm::vec3(k1, k2, k3);
    tangentialDistortion_ = glm::vec2(p1, p2);
    UpdateProjection();
}

bool OpenGLRealCamera::HasDistortion() const
{
    return radialDistortion_ != glm::vec3(0.f) || tangentialDistortion_ != glm::vec2(0.f);
}

void OpenGLRealCamera::GetDistortion(glm::vec2& tanHalfFov, GLfloat& renderScale, glm::vec3& radial, glm::vec2& tangential) const
{
    tanHalfFov.x = tanf(sensorFovx_/2.f);
    tanHalfFov.y = (GLfloat)viewportHeight_/(GLfloat)viewportWidth_ * tanHalfFov.x;
    renderScale = renderScale_;
    radial = radialDistortion_;
    tangential = tangentialDistortion_;
}

void OpenGLRealCamera::SetVignetting(GLfloat v)
{
    vignetting_ = glm::clamp(v, 0.f, 1.f);
}

void OpenGLRealCamera::SetNoise(GLfloat readNoise, GLfloat shotNoise)
{
    noise_ = glm::vec2(std::max(readNoise, 0.f), std::max(shotNoise, 0.f));
}

void OpenGLRealCamera::SetWhiteBalance(glm::vec3 gains)
{
    wbAuto_ = false;
    wbGains_ = glm::max(gains, glm::vec3(1e-3f));
    wbGains_ /= wbGains_.g;
}

void OpenGLRealCamera::SetAutoWhiteBalance(GLfloat limit, GLfloat timeConstant)
{
    wbAuto_ = true;
    wbLimit_ = std::max(limit, 1.f);
    wbTimeConstant_ = std::max(timeConstant, 0.f);
}

glm::vec3 OpenGLRealCamera::GetWhiteBalance() const
{
    return wbGains_;
}

void OpenGLRealCamera::SetExposureTime(GLfloat t)
{
    exposureTime_ = std::max(t, 0.f);
}

void OpenGLRealCamera::SetVelocity(glm::vec3 linear, glm::vec3 angular)
{
    tempLinearVelocity_ = linear;
    tempAngularVelocity_ = angular;
}

void OpenGLRealCamera::UpdateAutoWhiteBalance(const GLubyte* image)
{
    //The mean color of the image, in linear space, without the pixels that are too dark or saturated
    static GLfloat toLinear[256];
    static bool tableReady = false;
    if(!tableReady)
    {
        for(int i=0; i<256; ++i)
        {
            GLfloat c = (GLfloat)i/255.f;
            toLinear[i] = c <= 0.04045f ? c/12.92f : powf((c + 0.055f)/1.055f, 2.4f);
        }
        tableReady = true;
    }
    
    glm::dvec3 sum(0.0);
    size_t count = 0;
    constexpr int step = 8;
    for(GLint y = step/2; y < viewportHeight_; y += step)
    {
        const GLubyte* row = image + (size_t)y * (size_t)viewportWidth_ * 3;
        for(GLint x = step/2; x < viewportWidth_; x += step)
        {
            const GLubyte* px = row + x * 3;
            GLubyte hi = std::max(px[0], std::max(px[1], px[2]));
            if(hi > 250 || hi < 8)
                continue;
            sum += glm::dvec3(toLinear[px[0]], toLinear[px[1]], toLinear[px[2]]);
            ++count;
        }
    }
    
    double dt = wbTime_ >= 0.0 ? captureTime_ - wbTime_ : 0.0;
    wbTime_ = captureTime_;
    if(count < 16 || sum.r <= 0.0 || sum.g <= 0.0 || sum.b <= 0.0 || dt <= 0.0)
        return;
    
    //The gains follow the correction that makes the mean color gray, within the limits of the camera (closed loop on the output image)
    GLfloat alpha = wbTimeConstant_ > 0.f ? 1.f - expf(-(GLfloat)dt/wbTimeConstant_) : 1.f;
    wbGains_.r = glm::clamp(wbGains_.r * powf((GLfloat)(sum.g/sum.r), alpha), 1.f/wbLimit_, wbLimit_);
    wbGains_.b = glm::clamp(wbGains_.b * powf((GLfloat)(sum.g/sum.b), alpha), 1.f/wbLimit_, wbLimit_);
    wbGains_.g = 1.f;
}

void OpenGLRealCamera::DrawMotionBlur()
{
    //Displacement of the camera during the exposure
    glm::vec3 translation = linearVelocity_ * exposureTime_;
    glm::vec3 rotation = angularVelocity_ * exposureTime_;
    GLfloat tanX = tanf(fovx_/2.f);
    GLfloat tanY = (GLfloat)viewportHeight_/(GLfloat)viewportWidth_ * tanX;
    
    //Nothing to do when the image would move by less than a pixel (points at 1 m from the camera)
    GLfloat pixel = 2.f * tanX/(GLfloat)viewportWidth_;
    if(glm::length(translation) < pixel && glm::length(rotation) < pixel)
        return;

    GenerateLinearDepth(true);
    GLuint source = lastActiveRenderColorBuffer_;
    OpenGLState::BindTexture(TEX_POSTPROCESS1, GL_TEXTURE_2D, renderColorTex_[source]);
    OpenGLState::BindTexture(TEX_POSTPROCESS2, GL_TEXTURE_2D, GetLinearDepthTexture(true));
    OpenGLState::BindFramebuffer(renderFBO_);
    OpenGLState::DisableDepthTest();
    OpenGLState::DisableBlend();
    SetRenderBuffers(1 - source, false, false); //The blurred image becomes the active color buffer
    OpenGLState::Viewport(0, 0, viewportWidth_, viewportHeight_);
    shaders["motion_blur"]->Use();
    shaders["motion_blur"]->SetUniform("texSource", TEX_POSTPROCESS1);
    shaders["motion_blur"]->SetUniform("texLinearDepth", TEX_POSTPROCESS2);
    shaders["motion_blur"]->SetUniform("tanHalfFov", glm::vec2(tanX, tanY));
    shaders["motion_blur"]->SetUniform("translation", translation);
    shaders["motion_blur"]->SetUniform("rotation", rotation);
    shaders["motion_blur"]->SetUniform("viewportSize", glm::vec2((GLfloat)viewportWidth_, (GLfloat)viewportHeight_));
    static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetGlPipeline()->GetContent()->DrawSAQ();
    OpenGLState::UseProgram(0);
    OpenGLState::BindFramebuffer(0);
    OpenGLState::UnbindTexture(TEX_POSTPROCESS2);
    OpenGLState::UnbindTexture(TEX_POSTPROCESS1);
    OpenGLState::EnableDepthTest();
}

OpenGLRealCamera::~OpenGLRealCamera()
{
    if(camera_ != nullptr)
    {
        glDeleteFramebuffers(1, &cameraFBO_);
        glDeleteBuffers(1, &cameraPBO_);
        glDeleteTextures(2, cameraColorTex_);
    }
}

ViewType OpenGLRealCamera::GetType() const
{
    return ViewType::CAMERA;
}

void OpenGLRealCamera::Update()
{
    needsUpdate_ = true;
}

bool OpenGLRealCamera::NeedsUpdate()
{
    if(needsUpdate_)
    {
        needsUpdate_ = false;
        return enabled_;
    }
    else
        return false;
}

void OpenGLRealCamera::SetCamera(ColorCamera* cam)
{
    //Connect with camera sensor
    camera_ = cam;
    
    //Generate buffers
    cameraColorTex_[0] = OpenGLContent::GenerateTexture(GL_TEXTURE_2D, glm::uvec3((GLuint)viewportWidth_, (GLuint)viewportHeight_, 0), 
                                                       GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE, NULL, sf::FilteringMode::BILINEAR, false); //Resampled when the lens has distortion
    cameraColorTex_[1] = OpenGLContent::GenerateTexture(GL_TEXTURE_2D, glm::uvec3((GLuint)viewportWidth_, (GLuint)viewportHeight_, 0), 
                                                       GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE, NULL, sf::FilteringMode::NEAREST, false);
    std::vector<FBOTexture> textures;
    textures.push_back(FBOTexture(GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, cameraColorTex_[0]));
    textures.push_back(FBOTexture(GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, cameraColorTex_[1]));
    cameraFBO_ = OpenGLContent::GenerateFramebuffer(textures);
    
    glGenBuffers(1, &cameraPBO_);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, cameraPBO_);
    glBufferData(GL_PIXEL_PACK_BUFFER, viewportWidth_ * viewportHeight_ * 3, 0, GL_STREAM_READ);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

glm::vec3 OpenGLRealCamera::GetEyePosition() const
{
    return eye_;
}

glm::vec3 OpenGLRealCamera::GetLookingDirection() const
{
    return dir_;
}

glm::vec3 OpenGLRealCamera::GetUpDirection() const
{
    return up_;
}

void OpenGLRealCamera::SetupCamera(glm::vec3 _eye, glm::vec3 _dir, glm::vec3 _up)
{
    tempDir_ = _dir;
    tempEye_ = _eye;
    tempUp_ = _up;
}

void OpenGLRealCamera::UpdateTransform()
{
    pendingCaptureTime_ = tempCaptureTime_;
    eye_ = tempEye_;
    dir_ = tempDir_;
    up_ = tempUp_;
    linearVelocity_ = tempLinearVelocity_;
    angularVelocity_ = tempAngularVelocity_;
    SetupCamera();
    
    viewUBOData_.VP = GetProjectionMatrix() * GetViewMatrix();
    viewUBOData_.eye = GetEyePosition();
    ExtractFrustumFromVP(viewUBOData_.frustum, viewUBOData_.VP);

    //Inform camera to run callback
    if(newData_)
    {
        glBindBuffer(GL_PIXEL_PACK_BUFFER, cameraPBO_);
        GLubyte* src = (GLubyte*)glMapBuffer(GL_PIXEL_PACK_BUFFER, GL_READ_ONLY);
        if(src)
        {
            if(wbAuto_)
                UpdateAutoWhiteBalance(src);
            camera_->NewDataReady(src);
            glUnmapBuffer(GL_PIXEL_PACK_BUFFER); //Release pointer to the mapped buffer
        }
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        newData_ = false;
    }
}

void OpenGLRealCamera::SetupCamera()
{
    cameraTransform_ = glm::lookAt(eye_, eye_+dir_, up_);
}

glm::mat4 OpenGLRealCamera::GetViewMatrix() const
{
    return cameraTransform_;
}

void OpenGLRealCamera::DrawLDR(GLuint destinationFBO, bool updated)
{
    if(camera_ != nullptr && updated)
    {
        //Blur caused by the motion of the camera during the exposure
        if(exposureTime_ > 0.f)
            DrawMotionBlur();

        //White balance gains that do not change the luminance of a gray surface
        whiteBalance_ = wbGains_/glm::dot(wbGains_, glm::vec3(0.2125f, 0.7154f, 0.0721f));
        OpenGLCamera::DrawLDR(cameraFBO_, updated);

        //Lens and image sensor (also flips the image)
        OpenGLState::BindFramebuffer(cameraFBO_);
        OpenGLState::Viewport(0, 0, viewportWidth_, viewportHeight_);
        glDrawBuffer(GL_COLOR_ATTACHMENT1);
        OpenGLState::BindTexture(TEX_POSTPROCESS1, GL_TEXTURE_2D, cameraColorTex_[0]);
        glm::vec2 tanHalfFov(tanf(sensorFovx_/2.f), (GLfloat)viewportHeight_/(GLfloat)viewportWidth_ * tanf(sensorFovx_/2.f));
        std::uniform_real_distribution<GLfloat> seedDist(0.f, 1.f);
        shaders["sensor"]->Use();
        shaders["sensor"]->SetUniform("texSource", TEX_POSTPROCESS1);
        shaders["sensor"]->SetUniform("tanHalfFov", tanHalfFov);
        shaders["sensor"]->SetUniform("renderScale", renderScale_);
        shaders["sensor"]->SetUniform("radialDistortion", radialDistortion_);
        shaders["sensor"]->SetUniform("tangentialDistortion", tangentialDistortion_);
        shaders["sensor"]->SetUniform("vignetting", vignetting_);
        shaders["sensor"]->SetUniform("noise", noise_);
        shaders["sensor"]->SetUniform("whiteBalance", whiteBalance_);
        shaders["sensor"]->SetUniform("seed", glm::vec3(seedDist(noiseRng_), seedDist(noiseRng_), seedDist(noiseRng_)));
        static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetGlPipeline()->GetContent()->DrawSAQ();
        OpenGLState::UseProgram(0);
        OpenGLState::BindFramebuffer(0);

        OpenGLState::BindTexture(TEX_POSTPROCESS1, GL_TEXTURE_2D, cameraColorTex_[1]);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, cameraPBO_);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        OpenGLState::UnbindTexture(TEX_POSTPROCESS1);
        captureTime_ = pendingCaptureTime_;
        newData_ = true;
    }
    
    //Check if there is a need to display image on screen
    bool display = true;
    unsigned int dispX, dispY;
    GLfloat dispScale;
    if(camera_ != nullptr)
        display = camera_->GetDisplayOnScreen(dispX, dispY, dispScale);
    
    //Draw on screen
    if(display)
    {
        OpenGLContent* content = static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetGlPipeline()->GetContent();
        int windowHeight = static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetWindowHeight();
        int windowWidth = static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetWindowWidth();
        OpenGLState::BindFramebuffer(destinationFBO);
        OpenGLState::DisableCullFace();
        OpenGLState::Viewport(0, 0, windowWidth, windowHeight);
        content->SetViewportSize(windowWidth, windowHeight);
        content->DrawTexturedQuad(dispX, dispY, viewportWidth_*dispScale, viewportHeight_*dispScale, cameraColorTex_[0]);
        OpenGLState::EnableCullFace();
        OpenGLState::BindFramebuffer(0);
    }
}

}

/*
float computeEV100(float aperture, float shutterTime , float ISO)
{
    //EV number is defined as:
    // 2^ EV_s = N ^2 / t    and     EV_s = EV_100 + log2 ( S /100)
    // This gives
    // EV_s = log2 ( N ^2 / t )
    // EV_100 + log2 ( S /100) = log2 ( N ^2 / t )
    // EV_100 = log2 ( N ^2 / t ) - log2 ( S /100)
    // EV_100 = log2 ( N ^2 / t . 100 / S )
    return log2(aperture*aperture/shutterTime*100.0/ISO);
}

float computeEV100FromAvgLuminance(float avgLuminance)
{
    // We later use the middle gray at 12.7% in order to have
    // a middle gray at 18% with a sqrt (2) room for specular highlights
    // But here we deal with the spot meter measuring the middle gray
    // which is fixed at 12.5 for matching standard camera
    // constructor settings ( i . e . calibration constant K = 12.5)
    // Reference: http://en.wikipedia.org/wiki/Film_speed
    return log2(avgLuminance*100.0/12.5);
}

float convertEV100ToExposure(float EV100)
{
    // Compute the maximum luminance possible with H_sbs sensitivity
    // maxLum = 78 / ( S * q ) * N ^2 / t
    //        = 78 / ( S * q ) * 2^ EV_100
    //        = 78 / (100 * 0.65) * 2^ EV_100
    //        = 1.2 * 2^ EV
    // Reference: http://en.wikipedia.org/wiki/Film_speed
    float maxLuminance = 1.2*pow(2.0, EV100);
    return 1.0/maxLuminance;
}*/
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
//  ColorCamera.cpp
//  Stonefish
//
//  Created by Patryk Cieslak on 4/5/18.
//  Copyright (c) 2018-2026 Patryk Cieslak. All rights reserved.
//

#include "sensors/vision/ColorCamera.h"

#include "core/GraphicalSimulationApp.h"
#include "core/DeviceFactory.h"
#include "graphics/OpenGLRealCamera.h"
#include "graphics/OpenGLPipeline.h"
#include "graphics/OpenGLContent.h"

namespace sf
{

ColorCamera::ColorCamera(std::string_view uniqueName, unsigned int resolutionX, unsigned int resolutionY, Scalar hFOVDeg, Scalar frequency, 
    Scalar near, Scalar far) : Camera(uniqueName, resolutionX, resolutionY, hFOVDeg, frequency)
{
    depthRange_ = glm::vec2((GLfloat)near, (GLfloat)far);
    newDataCallback_ = nullptr;
    imageData_ = nullptr;
    glCamera_ = nullptr;
    exposureComp_ = Scalar(0);
    distortion_.fill(Scalar(0));
    vignetting_ = Scalar(0);
    readNoise_ = shotNoise_ = Scalar(0);
    wbAuto_ = false;
    wbGains_ = Vector3(1, 1, 1);
    wbLimit_ = Scalar(2);
    wbTimeConstant_ = Scalar(1);
    exposureTime_ = Scalar(0);
}

void ColorCamera::SetDistortion(Scalar k1, Scalar k2, Scalar p1, Scalar p2, Scalar k3)
{
    distortion_ = {k1, k2, p1, p2, k3};
    ApplySensorModel();
}

std::array<Scalar, 5> ColorCamera::GetDistortion() const
{
    return distortion_;
}

void ColorCamera::SetVignetting(Scalar v)
{
    vignetting_ = btClamped(v, Scalar(0), Scalar(1));
    ApplySensorModel();
}

void ColorCamera::SetNoise(Scalar readNoise, Scalar shotNoise)
{
    readNoise_ = btMax(readNoise, Scalar(0));
    shotNoise_ = btMax(shotNoise, Scalar(0));
    ApplySensorModel();
}

void ColorCamera::SetWhiteBalance(const Vector3& gains)
{
    wbAuto_ = false;
    wbGains_ = gains;
    ApplySensorModel();
}

void ColorCamera::SetAutoWhiteBalance(Scalar limit, Scalar timeConstant)
{
    wbAuto_ = true;
    wbLimit_ = btMax(limit, Scalar(1));
    wbTimeConstant_ = btMax(timeConstant, Scalar(0));
    ApplySensorModel();
}

void ColorCamera::SetExposureTime(Scalar t)
{
    exposureTime_ = btMax(t, Scalar(0));
    ApplySensorModel();
}

Scalar ColorCamera::GetExposureTime() const
{
    return exposureTime_;
}

void ColorCamera::ApplySensorModel()
{
    if(glCamera_ == nullptr) //Applied when the graphics is initialized
        return;
    glCamera_->SetDistortion((GLfloat)distortion_[0], (GLfloat)distortion_[1], (GLfloat)distortion_[2], (GLfloat)distortion_[3], (GLfloat)distortion_[4]);
    glCamera_->SetVignetting((GLfloat)vignetting_);
    glCamera_->SetNoise((GLfloat)readNoise_, (GLfloat)shotNoise_);
    if(wbAuto_)
        glCamera_->SetAutoWhiteBalance((GLfloat)wbLimit_, (GLfloat)wbTimeConstant_);
    else
        glCamera_->SetWhiteBalance(glm::vec3((GLfloat)wbGains_.x(), (GLfloat)wbGains_.y(), (GLfloat)wbGains_.z()));
    glCamera_->SetExposureTime((GLfloat)exposureTime_);
}

void ColorCamera::UpdateTransform()
{
    Camera::UpdateTransform();

    //Velocity of the camera in its view space (x right, y up, z backwards), for the motion blur
    if(glCamera_ == nullptr || exposureTime_ <= Scalar(0))
        return;
    Vector3 linear, angular;
    GetSensorVelocity(linear, angular);
    Matrix3 toSensor = GetSensorFrame().getBasis().transpose();
    linear = toSensor * linear;
    angular = toSensor * angular;
    glCamera_->SetVelocity(glm::vec3((GLfloat)linear.x(), (GLfloat)-linear.y(), (GLfloat)-linear.z()),
                           glm::vec3((GLfloat)angular.x(), (GLfloat)-angular.y(), (GLfloat)-angular.z()));
}
    
void ColorCamera::SetExposureCompensation(Scalar comp)
{
    exposureComp_ = comp;
    if(glCamera_ != nullptr)
        glCamera_->SetExposureCompensation((GLfloat)comp);
}
    
Scalar ColorCamera::GetExposureCompensation() const
{
    return exposureComp_;
}

void* ColorCamera::GetImageDataPointer(unsigned int index)
{
    return imageData_;
}

VisionSensorType ColorCamera::GetVisionSensorType() const
{
    return VisionSensorType::COLOR_CAMERA;
}

OpenGLView* ColorCamera::GetOpenGlView() const
{
    return glCamera_;
}

void ColorCamera::InitGraphics(bool& seesParticles)
{
    seesParticles = true;
    
    // Create camera
    std::unique_ptr<OpenGLRealCamera> glCamera = 
        std::make_unique<OpenGLRealCamera>(glm::vec3(0,0,0), glm::vec3(0,0,1.f), glm::vec3(0,-1.f,0), 0, 0, resX_, resY_, (GLfloat)fovH_, depthRange_, freq_ < Scalar(0));
    
    // Set up camera
    glCamera_ = glCamera.get();
    glCamera_->SetCamera(this);
    glCamera_->SetExposureCompensation((GLfloat)exposureComp_);
    ApplySensorModel();
    Camera::UpdateTransform(); //The body is not in the simulation yet, so its velocity is not available
    glCamera_->UpdateTransform();
    InternalUpdate(0);
    
    static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetGlPipeline()->GetContent()->AddView(std::move(glCamera));
}

void ColorCamera::SetupCamera(const Vector3& eye, const Vector3& dir, const Vector3& up)
{
    glm::vec3 eye_ = glm::vec3((GLfloat)eye.x(), (GLfloat)eye.y(), (GLfloat)eye.z());
    glm::vec3 dir_ = glm::vec3((GLfloat)dir.x(), (GLfloat)dir.y(), (GLfloat)dir.z());
    glm::vec3 up_ = glm::vec3((GLfloat)up.x(), (GLfloat)up.y(), (GLfloat)up.z());
    glCamera_->SetupCamera(eye_, dir_, up_);
}

void ColorCamera::InstallNewDataHandler(std::function<void(ColorCamera*)> callback)
{
    newDataCallback_ = callback;
}

void ColorCamera::NewDataReady(void* data, unsigned int index)
{
    if(newDataCallback_ != nullptr)
    {
        imageData_ = (GLubyte*)data;
        newDataCallback_(this);
        imageData_ = nullptr;
    }
}

void ColorCamera::InternalUpdate(Scalar dt)
{
    glCamera_->Update();
}

// Statics

ConstructInfo ColorCamera::GetConstructInfo()
{
    ConstructInfo info;
    ConstructInfoNode node;

    // Specs
    node.optional = false;
    node.attributes.insert({"resolution_x", {ConstructInfoValueType::INT, false}});
    node.attributes.insert({"resolution_y", {ConstructInfoValueType::INT, false}});
    node.attributes.insert({"horizontal_fov", {ConstructInfoValueType::SCALAR, false}});
    info.nodes.insert({"specs", node});

    // Rendering
    node.attributes.clear();
    node.optional = true;
    node.attributes.insert({"near", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"far", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"exposure_compensation", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"exposure_time", {ConstructInfoValueType::SCALAR, true}});
    info.nodes.insert({"rendering", node});

    // Lens
    node.attributes.clear();
    node.optional = true;
    node.attributes.insert({"k1", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"k2", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"p1", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"p2", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"k3", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"vignetting", {ConstructInfoValueType::SCALAR, true}});
    info.nodes.insert({"lens", node});

    // White balance
    node.attributes.clear();
    node.optional = true;
    node.attributes.insert({"auto", {ConstructInfoValueType::BOOL, true}});
    node.attributes.insert({"gains", {ConstructInfoValueType::VECTOR3, true}});
    node.attributes.insert({"limit", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"time_constant", {ConstructInfoValueType::SCALAR, true}});
    info.nodes.insert({"white_balance", node});

    // Noise
    node.attributes.clear();
    node.optional = true;
    node.attributes.insert({"read", {ConstructInfoValueType::SCALAR, true}});
    node.attributes.insert({"shot", {ConstructInfoValueType::SCALAR, true}});
    info.nodes.insert({"noise", node});

    return info;
}

std::unique_ptr<ColorCamera> ColorCamera::Construct(std::string_view uniqueName, Scalar frequency, ConstructInfo& info)
{
    // Specs
    int resolutionX = std::get<int>(info.nodes.at("specs").attributes.at("resolution_x").value);
    int resolutionY = std::get<int>(info.nodes.at("specs").attributes.at("resolution_y").value);
    Scalar hFov = std::get<Scalar>(info.nodes.at("specs").attributes.at("horizontal_fov").value);

    // Rendering (optional)
    Scalar near (STD_NEAR_PLANE_DISTANCE);
    Scalar far (STD_FAR_PLANE_DISTANCE);

    ConstructInfoValue& value = info.nodes.at("rendering").attributes.at("near");
    if (value.valid)
        near = std::get<Scalar>(value.value);

    value = info.nodes.at("rendering").attributes.at("far");
    if (value.valid)
        far = std::get<Scalar>(value.value);

    std::unique_ptr<ColorCamera> camera = std::make_unique<ColorCamera>(uniqueName, resolutionX, resolutionY, hFov, frequency, near, far);

    value = info.nodes.at("rendering").attributes.at("exposure_compensation");
    if (value.valid)
        camera->SetExposureCompensation(std::get<Scalar>(value.value));

    value = info.nodes.at("rendering").attributes.at("exposure_time");
    if (value.valid)
        camera->SetExposureTime(std::get<Scalar>(value.value));

    // Lens (optional)
    auto scalarAttribute = [&info](const char* node, const char* attribute, Scalar defaultValue) -> Scalar
    {
        const ConstructInfoValue& v = info.nodes.at(node).attributes.at(attribute);
        return v.valid ? std::get<Scalar>(v.value) : defaultValue;
    };
    Scalar k1 = scalarAttribute("lens", "k1", 0);
    Scalar k2 = scalarAttribute("lens", "k2", 0);
    Scalar p1 = scalarAttribute("lens", "p1", 0);
    Scalar p2 = scalarAttribute("lens", "p2", 0);
    Scalar k3 = scalarAttribute("lens", "k3", 0);
    if (k1 != Scalar(0) || k2 != Scalar(0) || p1 != Scalar(0) || p2 != Scalar(0) || k3 != Scalar(0))
        camera->SetDistortion(k1, k2, p1, p2, k3);
    camera->SetVignetting(scalarAttribute("lens", "vignetting", 0));

    // White balance (optional)
    bool wbAuto = false;
    value = info.nodes.at("white_balance").attributes.at("auto");
    if (value.valid)
        wbAuto = std::get<bool>(value.value);
    if (wbAuto)
        camera->SetAutoWhiteBalance(scalarAttribute("white_balance", "limit", 2), scalarAttribute("white_balance", "time_constant", 1));
    else
    {
        value = info.nodes.at("white_balance").attributes.at("gains");
        if (value.valid)
            camera->SetWhiteBalance(std::get<Vector3>(value.value));
    }

    // Noise (optional)
    camera->SetNoise(scalarAttribute("noise", "read", 0), scalarAttribute("noise", "shot", 0));

    return camera;
}

REGISTER_SENSOR("camera", ColorCamera)

}

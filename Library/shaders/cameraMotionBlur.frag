/*    
    Copyright (c) 2026 Patryk Cieslak. All rights reserved.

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

#version 330

/*
    Motion blur caused by the motion of the camera during the exposure. The scene is considered static:
    each point seen by the camera is moved, relative to it, by the displacement of the camera,
    and the image is averaged along the resulting path on the screen.
*/

in vec2 texcoord;
layout(location = 0) out vec4 fragColor;

uniform sampler2D texSource; //Scene color (HDR)
uniform sampler2D texLinearDepth; //Distance along the optical axis [m]
uniform vec2 tanHalfFov; //Tangents of the half of the horizontal and vertical field of view
uniform vec3 translation; //Translation of the camera during the exposure, in the view space [m]
uniform vec3 rotation; //Rotation of the camera during the exposure, in the view space [rad]
uniform vec2 viewportSize; //[px]

const int maxSamples = 24;

vec2 Project(vec3 P)
{
    return P.xy/max(-P.z, 1e-3)/tanHalfFov * 0.5 + 0.5;
}

void main(void)
{
    float Z = max(texture(texLinearDepth, texcoord).r, 1e-3);
    vec3 P = vec3((texcoord * 2.0 - 1.0) * tanHalfFov * Z, -Z);

    //Displacement of the point relative to the camera, during the exposure
    vec3 dP = -(translation + cross(rotation, P));
    vec2 uv0 = Project(P - 0.5 * dP);
    vec2 uv1 = Project(P + 0.5 * dP);

    //One sample for every two pixels of the path
    float pathLength = length((uv1 - uv0) * viewportSize);
    int samples = clamp(int(ceil(pathLength * 0.5)), 1, maxSamples);
    if(samples == 1)
    {
        fragColor = texture(texSource, texcoord);
        return;
    }

    vec4 color = vec4(0.0);
    for(int i=0; i<samples; ++i)
        color += texture(texSource, clamp(mix(uv0, uv1, (float(i) + 0.5)/float(samples)), vec2(0.0), vec2(1.0)));
    fragColor = color/float(samples);
}

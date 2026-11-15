/*    
    Copyright (c) 2025 Patryk Cieslak. All rights reserved.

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

#version 430

in vec2 texcoord;
out uvec4 fragColor;
uniform usampler2D texSource;
uniform vec2 tanHalfFov; //Tangents of the half of the horizontal and vertical field of view of the sensor
uniform float renderScale; //Ratio of the tangents of the half field of view of the rendered image and of the sensor
uniform vec3 radialDistortion; //k1, k2, k3
uniform vec2 tangentialDistortion; //p1, p2

//Position in the ideal image of a point seen at a position of the distorted one (normalized coordinates, plumb bob model)
vec2 Undistort(vec2 xd)
{
    vec2 x = xd;
    for(int i=0; i<8; ++i)
    {
        float r2 = dot(x, x);
        float radial = 1.0 + r2 * (radialDistortion.x + r2 * (radialDistortion.y + r2 * radialDistortion.z));
        vec2 tangential = vec2(2.0 * tangentialDistortion.x * x.x * x.y + tangentialDistortion.y * (r2 + 2.0 * x.x * x.x),
                               tangentialDistortion.x * (r2 + 2.0 * x.y * x.y) + 2.0 * tangentialDistortion.y * x.x * x.y);
        x = (xd - tangential)/max(radial, 1e-3);
    }
    return x;
}

void main(void) 
{
    //The image is flipped vertically and, when a lens with distortion is defined, resampled accordingly (nearest value)
    if(renderScale > 0.0)
    {
        vec2 xu = Undistort((texcoord - 0.5) * 2.0 * tanHalfFov);
        vec2 uv = vec2(0.5 + 0.5 * xu.x/(renderScale * tanHalfFov.x), 0.5 - 0.5 * xu.y/(renderScale * tanHalfFov.y));
        ivec2 size = textureSize(texSource, 0);
        fragColor = texelFetch(texSource, clamp(ivec2(uv * vec2(size)), ivec2(0), size - 1), 0);
    }
    else
        fragColor = texture(texSource, vec2(texcoord.x, 1.0-texcoord.y));
}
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
    Output of a camera sensor: the rendered (ideal pinhole) image is resampled according to the distortion of the lens,
    darkened towards the corners (vignetting) and the noise of the image sensor is added. The image is also flipped
    vertically, to start with its top row.
*/

in vec2 texcoord;
out vec4 fragColor;

uniform sampler2D texSource; //Rendered image (display encoded)
uniform vec2 tanHalfFov; //Tangents of the half of the horizontal and vertical field of view of the sensor
uniform float renderScale; //Ratio of the tangents of the half field of view of the rendered image and of the sensor
uniform vec3 radialDistortion; //k1, k2, k3
uniform vec2 tangentialDistortion; //p1, p2
uniform float vignetting; //Relative loss of light in the corners of the image
uniform vec2 noise; //Standard deviation of the read noise and of the shot noise at full signal, as a fraction of the full signal
uniform vec3 whiteBalance; //Gains applied to the signal of the sensor (they amplify its noise)
uniform vec3 seed;

vec3 SRGBToLinear(vec3 c)
{
    return mix(c/12.92, pow((c + 0.055)/1.055, vec3(2.4)), step(vec3(0.04045), c));
}

vec3 LinearToSRGB(vec3 c)
{
    return mix(c * 12.92, pow(c, vec3(1.0/2.4)) * 1.055 - 0.055, step(vec3(0.0031308), c));
}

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

//Uniformly distributed random numbers (PCG hash)
uint Hash(uint v)
{
    uint state = v * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

float Random(uvec3 v)
{
    return (float(Hash(v.x ^ Hash(v.y ^ Hash(v.z)))) + 0.5)/4294967296.0;
}

//Normally distributed random numbers (Box-Muller)
vec3 Gaussian(uvec2 pixel, uint frame)
{
    vec3 n;
    for(int i=0; i<3; ++i)
    {
        float u1 = Random(uvec3(pixel, frame + uint(2*i)));
        float u2 = Random(uvec3(pixel, frame + uint(2*i+1)));
        n[i] = sqrt(-2.0 * log(u1)) * cos(6.2831853 * u2);
    }
    return n;
}

void main(void) 
{
    //Normalized coordinates of the pixel on the sensor (x right, y down)
    vec2 xd = (texcoord - 0.5) * 2.0 * tanHalfFov;
    vec2 xu = xd;
    if(radialDistortion != vec3(0.0) || tangentialDistortion != vec2(0.0))
        xu = Undistort(xd);
    vec2 uv = vec2(0.5 + 0.5 * xu.x/(renderScale * tanHalfFov.x), 0.5 - 0.5 * xu.y/(renderScale * tanHalfFov.y));
    vec3 color = texture(texSource, clamp(uv, vec2(0.0), vec2(1.0))).rgb;

    if(vignetting > 0.0 || noise != vec2(0.0))
    {
        vec3 signal = SRGBToLinear(color);
        //Vignetting
        signal *= 1.0 - vignetting * dot(xd, xd)/dot(tanHalfFov, tanHalfFov);
        //Read noise and shot noise of the sensor, amplified by the white balance gains
        if(noise != vec2(0.0))
        {
            vec3 raw = max(signal, vec3(0.0))/whiteBalance;
            vec3 stdDev = whiteBalance * sqrt(noise.x * noise.x + noise.y * noise.y * raw);
            signal += stdDev * Gaussian(uvec2(gl_FragCoord.xy), uint(seed.x * 4294967295.0));
        }
        color = LinearToSRGB(clamp(signal, vec3(0.0), vec3(1.0)));
    }
    fragColor = vec4(color, 1.0);
}

/*    
    Copyright (c) 2019 Patryk Cieslak. All rights reserved.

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

uniform vec3 cWater;

const int SHAFT_POINTS = 3;

vec2 Random(uint dimension);
vec3 SunRay(vec3 L, uint dimension);
bool Occluded(vec3 O, vec3 D, float distance);
float FocusedLight(vec3 P, vec3 S, float z, float footprint);

//Sun light that the water scatters along a view ray, relative to that without shadows and ripples
float SunShafts(vec3 X, vec3 V, vec3 S, float d)
{
    if(S.z <= 0.0)
        return 1.0;
    float range = min(d, 3.0/cWater.g);
    float jitter = Random(5u).x;
    float lit = 0.0;
    float all = 0.0;
    for(int i=0; i<SHAFT_POINTS; ++i)
    {
        float s = range * (float(i) + jitter)/float(SHAFT_POINTS);
        vec3 Q = X + V * s;
        if(Q.z <= 0.0)
            continue;
        float weight = exp(-cWater.g * (s + Q.z/S.z));
        all += weight;
        if(!Occluded(Q, SunRay(-S, 6u + uint(i)), Q.z/S.z))
            lit += weight * FocusedLight(Q, S, Q.z, 0.01);
    }
    return all > 0.0 ? lit/all : 1.0;
}

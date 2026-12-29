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

//Diffuse light in water with the scene in its way and lit by the sun: one ray for what a surface scatters, one for its gloss

uniform vec2 waterBottom; //Depth of the bottom [m], its albedo

#inject "lightingDef.glsl"

vec2 Random(uint dimension);
vec3 Around(vec3 axis, vec2 offset, float along);
vec2 Disc(vec2 u);
vec3 SunRay(vec3 L, uint dimension);
bool Occluded(vec3 O, vec3 D, float distance);
bool Trace(vec3 O, vec3 D, inout float t, out vec3 N, out vec3 albedo);
vec3 AmbientShadingModel(vec3 N, vec3 V, vec3 E, vec3 albedo);
vec3 DiffuseIlluminanceInWater(vec3 Edown0, vec3 Eup, vec3 N, float z);
vec3 InScatteringDiffuse(vec3 Edown0, vec3 Eup, vec3 V, float z, float d);
vec3 SunIlluminanceInWater(vec3 Eh, vec3 sunDir, vec3 S);
vec3 BeerLambert(float d);
float FocusedLight(vec3 P, vec3 S, float z, float footprint);

const float PI = 3.14159265358979323846;
const float SURFACE_OFFSET = 1e-3; //[m]
const float FARTHEST = 30.0; //[m]
const float GLOSS = 0.02; //Spread of the reflections of wet, smooth surfaces

//Radiance that arrives at P against the direction D
vec3 Incoming(vec3 P, vec3 D, vec3 S, vec3 Edown0, vec3 Eup, uint dimension)
{
    float t = D.z < -1e-3 ? min(FARTHEST, P.z/(-D.z)) : FARTHEST; //To the surface, whose light is that going down
    vec3 N, albedo;
    if(!Trace(P, D, t, N, albedo))
        return D.z < 0.0 ? Edown0/PI * BeerLambert(P.z) : Eup/PI * BeerLambert(max(waterBottom.x - P.z, 0.0));
    vec3 Q = P + D * t + SURFACE_OFFSET * N;
    vec3 E = DiffuseIlluminanceInWater(Edown0, Eup, N, Q.z);
    float cosSun = dot(N, -S);
    if(cosSun > 0.0 && Q.z > 0.0 && !Occluded(Q, SunRay(-S, dimension), Q.z/S.z))
        E += cosSun * SunIlluminanceInWater(surfaceSunIlluminance, sunDirection, S) * FocusedLight(Q, S, Q.z, 0.05 + 0.02 * t) * BeerLambert(Q.z/S.z);
    return albedo * E/PI * BeerLambert(t) + InScatteringDiffuse(Edown0, Eup, D, P.z, t);
}

vec3 AmbientLight(vec3 P, vec3 N, vec3 V, vec3 albedo, float z, vec3 S, vec3 Edown0, vec3 Eup)
{
    if(z <= 0.0)
        return AmbientShadingModel(N, V, DiffuseIlluminanceInWater(Edown0, Eup, N, z), albedo);
    vec3 O = P + SURFACE_OFFSET * N;
    vec2 u = Random(1u);
    vec3 diffuse = PI * Incoming(O, Around(N, Disc(u), sqrt(1.0 - u.x)), S, Edown0, Eup, 2u); //Cosine-weighted
    vec3 mirrored = Around(reflect(-V, N), GLOSS * Disc(Random(3u)), 1.0);
    vec3 glossy = dot(mirrored, N) > 0.0 ? PI * Incoming(O, mirrored, S, Edown0, Eup, 4u) : diffuse;
    vec3 reflectance = AmbientShadingModel(N, V, vec3(1.0), vec3(0.0)); //The shading model is linear in the light
    return diffuse * (AmbientShadingModel(N, V, vec3(1.0), albedo) - reflectance) + glossy * reflectance;
}

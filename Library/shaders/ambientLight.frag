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

#version 330

//Diffuse light in water, as if nothing were in its way: ambientLightTraced.frag traces it instead

vec3 AmbientShadingModel(vec3 N, vec3 V, vec3 E, vec3 albedo);
vec3 DiffuseIlluminanceInWater(vec3 Edown0, vec3 Eup, vec3 N, float z);

vec3 AmbientLight(vec3 P, vec3 N, vec3 V, vec3 albedo, float z, vec3 S, vec3 Edown0, vec3 Eup)
{
    return AmbientShadingModel(N, V, DiffuseIlluminanceInWater(Edown0, Eup, N, z), albedo);
}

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

//Illuminance of a horizontal plane just above the water surface, the same for the whole scene

layout(location = 0) out vec4 sun;
layout(location = 1) out vec4 sky;

#inject "lightingDef.glsl"

vec3 GetSunAndSkyIlluminance(vec3 p, vec3 normal, vec3 sun_direction, out vec3 sky_irradiance);

void main()
{
    vec3 P = vec3(0.0, 0.0, -0.5/atmLengthUnitInMeters - planetRadiusInUnits);
    vec3 skyIlluminance;
    sun = vec4(GetSunAndSkyIlluminance(P, vec3(0.0, 0.0, -1.0), sunDirection, skyIlluminance), 1.0);
    sky = vec4(skyIlluminance, 1.0);
}

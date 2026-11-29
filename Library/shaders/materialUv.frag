/*   
    Copyright (c) 2020 Patryk Cieslak. All rights reserved.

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

in vec3 normal;
in mat3 TBN;
in vec2 texCoord;
in vec4 fragPos;
in vec3 eyeSpaceNormal;
in float logz;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec4 fragNormal;

uniform vec3 eyePos;
uniform vec3 viewDir;
uniform float FC;
uniform vec4 color;
uniform float reflectivity;
uniform float opacity;
uniform sampler2D texAlbedo;
uniform sampler2D texNormal;
uniform bool enableAlbedoTex;
uniform bool enableNormalTex;

#inject "lightingDef.glsl"

//---------------Functions-------------------
vec3 GetSolarLuminance();
vec3 GetSkyLuminance(vec3 camera, vec3 view_ray, float shadow_length, vec3 sun_direction, out vec3 transmittance);
vec3 GetSkyLuminanceToPoint(vec3 camera, vec3 point, float shadow_length, vec3 sun_direction, out vec3 transmittance);
vec3 GetSunAndSkyIlluminance(vec3 p, vec3 normal, vec3 sun_direction, out vec3 sky_irradiance);
vec4 PointLightContribution(int id, vec3 P, vec3 N, vec3 toEye, vec3 albedo);
vec4 SpotLightContribution(int id, vec3 P, vec3 N, vec3 toEye, vec3 albedo);
vec3 SunContribution(vec3 P, vec3 N, vec3 toEye, vec3 albedo, vec3 illuminance);
vec3 AmbientShadingModel(vec3 N, vec3 V, vec3 E, vec3 albedo);

void main()
{	
	//Logarithmic z-buffer correction
	gl_FragDepth = log2(logz) * FC;

	//Vectors
	vec3 P = fragPos.xyz/fragPos.w;
	vec3 N = normalize(normal);
	vec3 toEye = normalize(eyePos - P);
	
	vec4 albedo = vec4(color.rgb, 1.0);
	if(enableAlbedoTex)
	{
		vec4 texColor = texture(texAlbedo, texCoord);
		texColor.rgb /= max(texColor.a, 1e-4); //Color is stored premultiplied by alpha
		albedo = vec4(mix(color.rgb, texColor.rgb, color.a), texColor.a);
	}
	if(enableNormalTex)
	{
		N = texture(texNormal, texCoord).rgb;
		N = N * 2.0 - 1.0;
		N = normalize(TBN * N);	
	}
	if(!gl_FrontFacing) N = -N; //Back faces are only drawn for transparent surfaces
	
	//A transparent surface diffuses a fraction of the light only, while it reflects as much as an opaque one
	vec3 diffuse = albedo.rgb * opacity;

	//1. Direct lighting
	//Ambient
	vec3 center = vec3(0.0, 0.0, planetRadiusInUnits);
	vec3 posSky = vec3(P.xy/atmLengthUnitInMeters, clamp(P.z/atmLengthUnitInMeters, -100000.0/atmLengthUnitInMeters, -0.5/atmLengthUnitInMeters));
	vec3 skyIlluminance;
    vec3 sunIlluminance = GetSunAndSkyIlluminance(posSky - center, N, sunDirection, skyIlluminance);
    fragColor.rgb = AmbientShadingModel(N, toEye, skyIlluminance, diffuse);
	
	//Sun (illuminance converted to normal incidence, the cosine law is applied by the shading model)
	fragColor.rgb += SunContribution(P, N, toEye, diffuse, sunIlluminance/max(dot(N, sunDirection), 1e-6));
	
	fragColor.rgb = fragColor.rgb/whitePoint; //Color correction and normalization
	
	//Point lights
	for(int i=0; i<numPointLights; ++i)
		fragColor.rgb += PointLightContribution(i, P, N, toEye, diffuse).rgb;
	//Spot lights
	for(int i=0; i<numSpotLights; ++i)
		fragColor.rgb += SpotLightContribution(i, P, N, toEye, diffuse).rgb;
	
	//2. Transparency (color premultiplied by the alpha of the texture, which is the coverage of the surface)
	fragColor = vec4(fragColor.rgb * albedo.a, albedo.a * opacity);

	//Normal
	fragNormal = vec4(normalize(eyeSpaceNormal) * 0.5 + 0.5, reflectivity);
}

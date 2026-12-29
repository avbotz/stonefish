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

//Rays through the opaque solids of the scene (kept by OpenGLRayTracer)

struct Node //A leaf has things, an inner node (count < 0) two children beside each other
{
    vec3 low;
    int first;
    vec3 high;
    int count;
};

struct Triangle
{
    vec3 corner;
    uint uv0;
    vec3 edge1;
    uint uv1;
    vec3 edge2;
    uint uv2;
};

struct Instance
{
    mat4 worldToObject;
    vec3 albedo;
    int layer;
    ivec4 root;
};

layout(std430, binding = 11) readonly buffer RayNodes { Node nodes[]; };
layout(std430, binding = 12) readonly buffer RayTriangles { Triangle triangles[]; };
layout(std430, binding = 13) readonly buffer RayTopNodes { Node topNodes[]; };
layout(std430, binding = 14) readonly buffer RayInstances { Instance instances[]; };
layout(std140, binding = 5) uniform RayTracing { uint sampleIndex; uint frameIndex; };
layout(binding = 20) uniform sampler2DArray texRayPictures;

const float SURFACE_OFFSET = 1e-3; //[m]
const float SUN_SPREAD = 0.012; //[rad] of the sun's rays in water, by its size and mostly by the ripples

uint Hash(uint v) //PCG
{
    uint state = v * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

//Two numbers in <0,1) that fill the square evenly over the samples of a pixel (R2 sequence, M. Roberts)
vec2 Random(uint dimension)
{
    uint seed = Hash(uint(gl_FragCoord.x) ^ Hash(uint(gl_FragCoord.y) ^ Hash(dimension ^ Hash(frameIndex))));
    vec2 start = vec2(float(seed & 0xffffu), float(seed >> 16u))/65536.0;
    return fract(start + float(sampleIndex) * vec2(0.7548776662466927, 0.5698402909980532));
}

vec3 Around(vec3 axis, vec2 offset, float along)
{
    vec3 side = normalize(cross(axis, abs(axis.x) < 0.5 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0)));
    return normalize(side * offset.x + cross(axis, side) * offset.y + axis * along);
}

vec2 Disc(vec2 u)
{
    return sqrt(u.x) * vec2(cos(6.2831853 * u.y), sin(6.2831853 * u.y));
}

float Enter(vec3 low, vec3 high, vec3 O, vec3 invD, float tMax) //Distance to a box, or more than tMax
{
    vec3 a = (low - O) * invD;
    vec3 b = (high - O) * invD;
    vec3 near = min(a, b);
    vec3 far = max(a, b);
    float t0 = max(max(near.x, near.y), max(near.z, 0.0));
    float t1 = min(min(far.x, far.y), min(far.z, tMax));
    return t0 <= t1 ? t0 : 2.0 * tMax + 1.0;
}

//The nearest triangle of an object, in whose frame the ray is (its direction is not normalized, so t stays in metres)
bool TraceObject(int root, vec3 O, vec3 D, bool any, inout float t, inout vec2 bary, inout int triangle)
{
    int stack[32];
    int top = 0;
    int at = root;
    bool hit = false;
    vec3 invD = 1.0/D;
    if(Enter(nodes[at].low, nodes[at].high, O, invD, t) > t)
        return false;
    while(true)
    {
        int first = nodes[at].first;
        int count = nodes[at].count;
        if(count >= 0)
        {
            for(int i=first; i<first+count; ++i) //Moeller-Trumbore
            {
                vec3 p = cross(D, triangles[i].edge2);
                float det = dot(triangles[i].edge1, p);
                if(det == 0.0)
                    continue;
                vec3 s = O - triangles[i].corner;
                float u = dot(s, p)/det;
                vec3 q = cross(s, triangles[i].edge1);
                float v = dot(D, q)/det;
                float distance = dot(triangles[i].edge2, q)/det;
                if(u >= 0.0 && v >= 0.0 && u + v <= 1.0 && distance > 0.0 && distance < t)
                {
                    t = distance;
                    bary = vec2(u, v);
                    triangle = i;
                    hit = true;
                    if(any)
                        return true;
                }
            }
        }
        else
        {
            float left = Enter(nodes[first].low, nodes[first].high, O, invD, t);
            float right = Enter(nodes[first + 1].low, nodes[first + 1].high, O, invD, t);
            int nearer = left <= right ? first : first + 1;
            if(max(left, right) <= t)
                stack[top++] = 2 * first + 1 - nearer;
            if(min(left, right) <= t)
            {
                at = nearer;
                continue;
            }
        }
        if(top == 0)
            return hit;
        at = stack[--top];
    }
    return hit;
}

bool TraceScene(vec3 O, vec3 D, bool any, inout float t, out vec2 bary, out int triangle, out int instance)
{
    int stack[16];
    int top = 0;
    int at = 0;
    instance = -1;
    triangle = -1;
    bary = vec2(0.0);
    vec3 invD = 1.0/D;
    while(true)
    {
        if(Enter(topNodes[at].low, topNodes[at].high, O, invD, t) <= t)
        {
            int first = topNodes[at].first;
            int count = topNodes[at].count;
            if(count < 0)
            {
                stack[top++] = first + 1;
                at = first;
                continue;
            }
            for(int i=first; i<first+count; ++i)
            {
                vec3 o = (instances[i].worldToObject * vec4(O, 1.0)).xyz;
                vec3 d = mat3(instances[i].worldToObject) * D;
                if(TraceObject(instances[i].root.x, o, d, any, t, bary, triangle))
                {
                    instance = i;
                    if(any)
                        return true;
                }
            }
        }
        if(top == 0)
            return instance >= 0;
        at = stack[--top];
    }
    return false;
}

bool Occluded(vec3 O, vec3 D, float distance)
{
    vec2 bary;
    int triangle, instance;
    return TraceScene(O, D, true, distance, bary, triangle, instance);
}

//Finds what a ray meets, its normal towards the ray and its color
bool Trace(vec3 O, vec3 D, inout float t, out vec3 N, out vec3 albedo)
{
    vec2 bary;
    int triangle, instance;
    N = -D;
    albedo = vec3(0.0);
    if(!TraceScene(O, D, false, t, bary, triangle, instance))
        return false;
    N = normalize(transpose(mat3(instances[instance].worldToObject)) * cross(triangles[triangle].edge1, triangles[triangle].edge2));
    N = faceforward(N, D, N);
    albedo = instances[instance].albedo;
    if(instances[instance].layer >= 0)
    {
        vec2 uv = mix(unpackHalf2x16(triangles[triangle].uv0), unpackHalf2x16(triangles[triangle].uv1), bary.x)
                  + bary.y * (unpackHalf2x16(triangles[triangle].uv2) - unpackHalf2x16(triangles[triangle].uv0));
        albedo = textureLod(texRayPictures, vec3(uv, float(instances[instance].layer)), 1.0).rgb;
    }
    return true;
}

vec3 SunRay(vec3 L, uint dimension)
{
    return Around(L, SUN_SPREAD * Disc(Random(dimension)), 1.0);
}

float SunVisibility(vec3 P, vec3 N, vec3 L)
{
    vec3 ray = SunRay(L, 0u);
    float toSurface = P.z > 0.0 ? P.z/max(-ray.z, 0.01) : 100.0;
    return Occluded(P + SURFACE_OFFSET * N, ray, toSurface) ? 0.0 : 1.0;
}

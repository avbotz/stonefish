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

#pragma once

#include <vector>
#include "graphics/OpenGLDataStructs.h"

namespace sf
{
    class OpenGLContent;

    //! A class keeping the opaque solids of the scene on the GPU, for shaders to trace rays through (see rayTracing.frag).
    class OpenGLRayTracer
    {
    public:
        //! A constructor.
        OpenGLRayTracer();

        //! A destructor.
        ~OpenGLRayTracer();

        //! A method adding the next object that the content builds.
        /*!
         \param mesh a pointer to the mesh of the object
         */
        void AddObject(const Mesh* mesh);

        //! A method placing the objects as they are in this frame.
        /*!
         \param queue the renderables of the frame
         \param content a pointer to the content, which has their looks
         */
        void Update(const std::vector<Renderable>& queue, OpenGLContent* content);

        //! A method choosing the random numbers of the next pass.
        /*!
         \param sample the index of the pass, of those averaged into one image
         */
        void SetSample(GLuint sample);

    private:
        struct Box
        {
            glm::vec3 low = glm::vec3(INFINITY);
            glm::vec3 high = glm::vec3(-INFINITY);
            void Add(const glm::vec3& p) { low = glm::min(low, p); high = glm::max(high, p); }
            void Add(const Box& b) { low = glm::min(low, b.low); high = glm::max(high, b.high); }
            GLfloat Area() const { glm::vec3 d = high - low; return d.x * d.y + d.y * d.z + d.z * d.x; }
        };

        //The structures below are read by rayTracing.frag (std430)
        struct Node //A leaf has things, an inner node (count < 0) two children beside each other
        {
            glm::vec3 low;
            GLint first;
            glm::vec3 high;
            GLint count;
        };

        struct Triangle
        {
            glm::vec3 corner;
            GLuint uv0;
            glm::vec3 edge1;
            GLuint uv1;
            glm::vec3 edge2;
            GLuint uv2;
        };

        struct Instance
        {
            glm::mat4 worldToObject;
            glm::vec3 albedo;
            GLint layer; //Of the pictures, -1 if it has none
            glm::ivec4 root;
        };

        struct Settings
        {
            GLuint sample;
            GLuint frame;
            glm::uvec2 padding;
        };

        static std::vector<Node> Build(const std::vector<Box>& boxes, std::vector<GLuint>& order);
        static void Split(std::vector<Node>& nodes, GLuint at, const std::vector<Box>& boxes, std::vector<GLuint>& order);
        GLint PictureLayer(GLuint texture);
        
        std::vector<Node> nodes_;
        std::vector<Triangle> triangles_;
        std::vector<GLint> roots_; //By object
        std::vector<Box> bounds_; //By object
        std::vector<GLuint> pictures_; //Textures, by layer
        bool uploaded_;
        Settings settings_;
        GLuint buffers_[4]; //Nodes, triangles, nodes over the instances, instances
        GLuint settingsUBO_;
        GLuint picturesTex_;
    };
}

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

#include "graphics/OpenGLRayTracer.h"

#include <algorithm>
#include <array>
#include <numeric>
#include <glm/gtc/packing.hpp>
#include "graphics/OpenGLContent.h"
#include "graphics/OpenGLState.h"
#include "utils/SystemUtil.hpp"

namespace sf
{

static constexpr GLint PICTURE_SIZE = 256; //[px]
static constexpr GLint MAX_PICTURES = 64;
static constexpr GLint LEAF_SIZE = 4;
static constexpr int BINS = 12;

OpenGLRayTracer::OpenGLRayTracer() : uploaded_(false), settings_{}
{
    glGenBuffers(4, buffers_);
    glGenBuffers(1, &settingsUBO_);
    glBindBuffer(GL_UNIFORM_BUFFER, settingsUBO_);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(Settings), &settings_, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    glBindBufferBase(GL_UNIFORM_BUFFER, UBO_RAY_TRACING, settingsUBO_);

    GLsizei levels = 1 + (GLsizei)log2f((GLfloat)PICTURE_SIZE);
    glGenTextures(1, &picturesTex_);
    OpenGLState::BindTexture(TEX_RAY_PICTURES, GL_TEXTURE_2D_ARRAY, picturesTex_);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY, levels, GL_SRGB8_ALPHA8, PICTURE_SIZE, PICTURE_SIZE, MAX_PICTURES);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

OpenGLRayTracer::~OpenGLRayTracer()
{
    glDeleteBuffers(4, buffers_);
    glDeleteBuffers(1, &settingsUBO_);
    glDeleteTextures(1, &picturesTex_);
}

void OpenGLRayTracer::AddObject(const Mesh* mesh)
{
    VertexPosAccessor position = mesh->GetVertexPosAccessor();
    std::vector<Box> boxes(mesh->faces.size());
    Box all;
    for(size_t i=0; i<boxes.size(); ++i)
    {
        for(unsigned short k=0; k<3; ++k)
            boxes[i].Add(position(mesh->faces[i], k));
        all.Add(boxes[i]);
    }
    std::vector<GLuint> order;
    std::vector<Node> nodes = Build(boxes, order);

    GLint firstNode = (GLint)nodes_.size();
    GLint firstTriangle = (GLint)triangles_.size();
    for(Node& node : nodes)
        node.first += node.count >= 0 ? firstTriangle : firstNode;
    nodes_.insert(nodes_.end(), nodes.begin(), nodes.end());

    const TexturableMesh* textured = mesh->IsTexturable() ? static_cast<const TexturableMesh*>(mesh) : nullptr;
    auto uv = [&](const Face& face, int k) { return textured ? glm::packHalf2x16(textured->vertices[face.vertexID[k]].uv) : 0u; };
    for(GLuint i : order)
    {
        const Face& face = mesh->faces[i];
        glm::vec3 corner = position(face, 0);
        triangles_.push_back({corner, uv(face, 0), position(face, 1) - corner, uv(face, 1), position(face, 2) - corner, uv(face, 2)});
    }
    roots_.push_back(firstNode);
    bounds_.push_back(all);
    uploaded_ = false;
}

std::vector<OpenGLRayTracer::Node> OpenGLRayTracer::Build(const std::vector<Box>& boxes, std::vector<GLuint>& order)
{
    order.resize(boxes.size());
    std::iota(order.begin(), order.end(), 0);
    std::vector<Node> nodes(1);
    nodes[0].first = 0;
    nodes[0].count = (GLint)boxes.size();
    Split(nodes, 0, boxes, order);
    return nodes;
}

//Binned surface area heuristic (Wald, "On fast construction of SAH-based bounding volume hierarchies", 2007)
void OpenGLRayTracer::Split(std::vector<Node>& nodes, GLuint at, const std::vector<Box>& boxes, std::vector<GLuint>& order)
{
    auto begin = order.begin() + nodes[at].first;
    auto end = begin + nodes[at].count;
    Box all, centers;
    for(auto i = begin; i != end; ++i)
    {
        all.Add(boxes[*i]);
        centers.Add(0.5f * (boxes[*i].low + boxes[*i].high));
    }
    nodes[at].low = all.low;
    nodes[at].high = all.high;
    glm::vec3 extent = centers.high - centers.low;
    int axis = extent.x > extent.y ? (extent.x > extent.z ? 0 : 2) : (extent.y > extent.z ? 1 : 2);
    if(nodes[at].count <= LEAF_SIZE || !(extent[axis] > 0.f))
        return;

    auto binOf = [&](GLuint i) 
    {
        GLfloat center = 0.5f * (boxes[i].low[axis] + boxes[i].high[axis]);
        return std::min((int)(BINS * (center - centers.low[axis])/extent[axis]), BINS - 1);
    };
    std::array<Box, BINS> bins;
    std::array<int, BINS> counts{};
    for(auto i = begin; i != end; ++i)
    {
        bins[binOf(*i)].Add(boxes[*i]);
        ++counts[binOf(*i)];
    }
    GLfloat bestCost = INFINITY;
    int bestSplit = 1;
    for(int split=1; split<BINS; ++split)
    {
        Box sides[2];
        int in[2] = {0, 0};
        for(int b=0; b<BINS; ++b)
            if(counts[b] > 0)
            {
                sides[b >= split].Add(bins[b]);
                in[b >= split] += counts[b];
            }
        if(in[0] == 0 || in[1] == 0)
            continue;
        GLfloat cost = in[0] * sides[0].Area() + in[1] * sides[1].Area();
        if(cost < bestCost)
        {
            bestCost = cost;
            bestSplit = split;
        }
    }
    auto middle = std::partition(begin, end, [&](GLuint i) { return binOf(i) < bestSplit; });

    GLint first = nodes[at].first;
    GLint left = (GLint)(middle - begin);
    GLint right = nodes[at].count - left;
    GLint children = (GLint)nodes.size();
    nodes.resize(nodes.size() + 2);
    nodes[children].first = first;
    nodes[children].count = left;
    nodes[children + 1].first = first + left;
    nodes[children + 1].count = right;
    nodes[at].first = children;
    nodes[at].count = -1;
    Split(nodes, children, boxes, order);
    Split(nodes, children + 1, boxes, order);
}

GLint OpenGLRayTracer::PictureLayer(GLuint texture)
{
    auto known = std::find(pictures_.begin(), pictures_.end(), texture);
    if(known != pictures_.end())
        return (GLint)(known - pictures_.begin());
    if(pictures_.size() == MAX_PICTURES)
        cCritical("Ray tracing: more than %d textures!", MAX_PICTURES);

    //The level of the texture that is just larger, shrunk
    glm::ivec2 size;
    GLint level = -1;
    glBindTexture(GL_TEXTURE_2D, texture);
    do
    {
        ++level;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, level, GL_TEXTURE_WIDTH, &size.x);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, level, GL_TEXTURE_HEIGHT, &size.y);
    } 
    while(std::min(size.x, size.y) >= 2 * PICTURE_SIZE);
    glBindTexture(GL_TEXTURE_2D, 0);

    GLint layer = (GLint)pictures_.size();
    GLuint fbos[2];
    glGenFramebuffers(2, fbos);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbos[0]);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, level);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbos[1]);
    glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, picturesTex_, 0, layer);
    glBlitFramebuffer(0, 0, size.x, size.y, 0, 0, PICTURE_SIZE, PICTURE_SIZE, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glDeleteFramebuffers(2, fbos);
    OpenGLState::BindFramebuffer(0);

    pictures_.push_back(texture);
    return layer;
}

void OpenGLRayTracer::Update(const std::vector<Renderable>& queue, OpenGLContent* content)
{
    if(!uploaded_)
    {
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers_[0]);
        glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Node) * nodes_.size(), nodes_.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers_[1]);
        glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Triangle) * triangles_.size(), triangles_.data(), GL_STATIC_DRAW);
        cInfo("Ray tracing: %zu triangles in %zu objects.", triangles_.size(), roots_.size());
        uploaded_ = true;
    }

    size_t pictures = pictures_.size();
    std::vector<Instance> instances;
    std::vector<Box> boxes;
    for(const Renderable& r : queue)
    {
        if(r.type != RenderableType::SOLID || r.objectId < 0 || r.lookId < 0)
            continue;
        const Look& look = content->GetLook(r.lookId);
        if(look.opacity < 1.f)
            continue;
        bool textured = look.albedoTexture > 0 && content->GetObject(r.objectId).texturable;
        instances.push_back({glm::inverse(r.model), look.color.rgb, textured ? PictureLayer(look.albedoTexture) : -1, 
                             glm::ivec4(roots_[r.objectId], 0, 0, 0)});
        Box box;
        for(int corner=0; corner<8; ++corner)
        {
            const Box& own = bounds_[r.objectId];
            glm::vec3 p(corner & 1 ? own.high.x : own.low.x, corner & 2 ? own.high.y : own.low.y, corner & 4 ? own.high.z : own.low.z);
            box.Add(glm::vec3(r.model * glm::vec4(p, 1.f)));
        }
        boxes.push_back(box);
    }
    if(pictures_.size() > pictures)
    {
        glBindTexture(GL_TEXTURE_2D_ARRAY, picturesTex_);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    }

    std::vector<GLuint> order;
    std::vector<Node> nodes = Build(boxes, order);
    std::vector<Instance> ordered;
    for(GLuint i : order)
        ordered.push_back(instances[i]);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers_[2]);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Node) * nodes.size(), nodes.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffers_[3]);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(Instance) * std::max(ordered.size(), (size_t)1), ordered.data(), GL_STREAM_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    for(GLuint i=0; i<4; ++i)
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBO_RAY_NODES + i, buffers_[i]);
    OpenGLState::BindTexture(TEX_RAY_PICTURES, GL_TEXTURE_2D_ARRAY, picturesTex_);
    ++settings_.frame;
}

void OpenGLRayTracer::SetSample(GLuint sample)
{
    settings_.sample = sample;
    glBindBuffer(GL_UNIFORM_BUFFER, settingsUBO_);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(Settings), &settings_);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

}

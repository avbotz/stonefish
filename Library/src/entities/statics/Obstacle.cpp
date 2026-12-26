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

//
//  Obstacle.cpp
//  Stonefish
//
//  Created by Patryk Cieslak on 24/05/2014.
//  Copyright (c) 2014-2026 Patryk Cieslak. All rights reserved.
//

#include "entities/statics/Obstacle.h"

#include "core/GraphicalSimulationApp.h"
#include "graphics/OpenGLPipeline.h"
#include "graphics/OpenGLContent.h"
#include <algorithm>
#include <array>
#include <map>
#include <set>

namespace sf
{

//The convex parts of a mesh as hulls, each one test instead of one for every triangle near a body, and the rest as triangles
static std::unique_ptr<btCollisionShape> BuildPartsShape(const Mesh& mesh)
{
    //Parts: faces that share corners, by position because a corner has a vertex for each normal
    std::map<std::array<float, 3>, int> ids;
    std::vector<Vector3> corners;
    std::vector<int> parent;
    auto root = [&parent](int i) { while(parent[i] != i) i = parent[i] = parent[parent[i]]; return i; };
    std::vector<std::array<int, 3>> faces;
    for(const Face& face : mesh.faces)
    {
        std::array<int, 3> f;
        for(int i=0; i<3; ++i)
        {
            glm::vec3 pos = mesh.GetVertexPos(face.vertexID[i]);
            auto [it, added] = ids.try_emplace({pos.x, pos.y, pos.z}, (int)corners.size());
            if(added)
            {
                corners.emplace_back(pos.x, pos.y, pos.z);
                parent.push_back(it->second);
            }
            f[i] = it->second;
        }
        parent[root(f[1])] = root(f[0]);
        parent[root(f[2])] = root(f[0]);
        faces.push_back(f);
    }
    std::map<int, std::vector<std::array<int, 3>>> parts;
    for(const auto& f : faces)
        parts[root(f[0])].push_back(f);

    std::unique_ptr<btCompoundShape> shape = std::make_unique<btCompoundShape>();
    std::unique_ptr<btTriangleMesh> rest = std::make_unique<btTriangleMesh>();
    for(const auto& [_, part] : parts)
    {
        std::map<std::pair<int, int>, int> edges;
        std::set<int> used;
        for(const auto& f : part)
            for(int i=0; i<3; ++i)
            {
                used.insert(f[i]);
                ++edges[std::minmax(f[i], f[(i+1)%3])];
            }
        bool convex = std::all_of(edges.begin(), edges.end(), [](const auto& e) { return e.second == 2; }); //Closed
        for(size_t k=0; k<part.size() && convex; ++k)
        {
            const Vector3& a = corners[part[k][0]];
            Vector3 n = (corners[part[k][1]] - a).cross(corners[part[k][2]] - a);
            if(n.length2() < Scalar(1e-18)) //No area
                continue;
            n.normalize();
            Scalar low(0), high(0);
            for(int i : used)
            {
                low = std::min(low, n.dot(corners[i] - a));
                high = std::max(high, n.dot(corners[i] - a));
            }
            convex = std::min(-low, high) < Scalar(1e-5) && std::max(-low, high) > Scalar(1e-4); //All on one side, and not flat
        }
        if(convex)
        {
            btConvexHullShape* hull = new btConvexHullShape();
            for(int i : used)
                hull->addPoint(corners[i]);
            hull->optimizeConvexHull();
            hull->setMargin(0);
            shape->addChildShape(I4(), hull);
        }
        else
            for(const auto& f : part)
                rest->addTriangle(corners[f[0]], corners[f[1]], corners[f[2]]);
    }
    if(rest->getNumTriangles() > 0)
    {
        btBvhTriangleMeshShape* triangles = new btBvhTriangleMeshShape(rest.release(), true); //Needs them for as long as it lives
        triangles->setMargin(0);
        shape->addChildShape(I4(), triangles);
    }
    return shape;
}

Obstacle::Obstacle(std::string_view uniqueName,
         std::string_view graphicsFilename, Scalar graphicsScale, const Transform& graphicsOrigin,
         std::string_view physicsFilename, Scalar physicsScale, const Transform& physicsOrigin, bool convexHull,
         std::string_view material, std::string_view look) : StaticEntity(uniqueName, material, look)
{
    graMesh_ = OpenGLContent::LoadMesh(graphicsFilename, graphicsScale, false);
    OpenGLContent::TransformMesh(graMesh_.get(), graphicsOrigin);
    
    if(physicsFilename != "")
    {
        phyMesh_ = OpenGLContent::LoadMesh(physicsFilename, physicsScale, false);
        OpenGLContent::TransformMesh(phyMesh_.get(), physicsOrigin);
    }
    else
        phyMesh_ = graMesh_;
        
    graObjectId_ = -1;

    //Buidling collision shape
    if(convexHull) // Convex approximation
    {
        std::unique_ptr<btConvexHullShape> shape = std::make_unique<btConvexHullShape>();
        for(size_t i=0; i<phyMesh_->GetNumOfVertices(); ++i)
        {
            glm::vec3 pos = phyMesh_->GetVertexPos(i);
            Vector3 v(pos.x, pos.y, pos.z);
            shape->addPoint(v);
        }
        shape->optimizeConvexHull(); //The points inside the hull only cost time, at every step
        shape->setMargin(0);
        collisionShape_ = std::move(shape);
    }
    else // Non-convex (arbitrary triangle mesh)
        collisionShape_ = BuildPartsShape(*phyMesh_);
    BuildRigidBody();
}
    
Obstacle::Obstacle(std::string_view uniqueName, std::string_view modelFilename, Scalar scale, const Transform& origin, bool convexHull, std::string_view material, std::string_view look)
    : Obstacle(uniqueName, modelFilename, scale, origin, "", scale, origin, convexHull, material, look)
{
}

Obstacle::Obstacle(std::string_view uniqueName, Scalar sphereRadius, const Transform& origin, std::string_view material, std::string_view look) : StaticEntity(uniqueName, material, look)
{
    phyMesh_ = OpenGLContent::BuildSphere(sphereRadius);
    graMesh_ = phyMesh_;
    graObjectId_ = -1;
    
    btSphereShape* shape = new btSphereShape(sphereRadius);
    if(origin == I4())
    {
        collisionShape_.reset(shape);
        BuildRigidBody();
    }
    else
    {
        OpenGLContent::TransformMesh(phyMesh_.get(), origin);
        std::unique_ptr<btCompoundShape> cShape = std::make_unique<btCompoundShape>();
        cShape->addChildShape(origin, shape);
        collisionShape_ = std::move(cShape);
        BuildRigidBody();
    }
}

Obstacle::Obstacle(std::string_view uniqueName, Vector3 boxDimensions, const Transform& origin, std::string_view material, std::string_view look, unsigned int uvMode) : StaticEntity(uniqueName, material, look)
{
    Vector3 halfExtents = boxDimensions/Scalar(2);
    glm::vec3 glHalfExtents(halfExtents.x(), halfExtents.y(), halfExtents.z());
	phyMesh_ = OpenGLContent::BuildBox(glHalfExtents, 0, uvMode);
    graMesh_ = phyMesh_;
	graObjectId_ = -1;
    
    btBoxShape* shape = new btBoxShape(halfExtents);
    shape->setMargin(COLLISION_MARGIN);
    if(origin == I4())
    {
        collisionShape_.reset(shape);
        BuildRigidBody();
    }
    else
    {
        OpenGLContent::TransformMesh(phyMesh_.get(), origin);
        std::unique_ptr<btCompoundShape> cShape = std::make_unique<btCompoundShape>();
        cShape->addChildShape(origin, shape);
        collisionShape_ = std::move(cShape);
        BuildRigidBody();
    }
}

Obstacle::Obstacle(std::string_view uniqueName, Scalar cylinderRadius, Scalar cylinderHeight, const Transform& origin, std::string_view material, std::string_view look) : StaticEntity(uniqueName, material, look)
{
    Scalar halfHeight = cylinderHeight/Scalar(2);
    phyMesh_ = OpenGLContent::BuildCylinder((GLfloat)cylinderRadius, (GLfloat)cylinderHeight, (unsigned int)btMax(ceil(2.0*M_PI*cylinderRadius/0.1), 32.0)); //Max 0.1 m cylinder wall slice width
    graMesh_ = phyMesh_;
    graObjectId_ = -1;
    
    btCylinderShape* shape = new btCylinderShapeZ(Vector3(cylinderRadius, cylinderRadius, halfHeight));
    shape->setMargin(COLLISION_MARGIN);
    if(origin == I4())
    {
        collisionShape_.reset(shape);    
        BuildRigidBody();
    }
    else
    {
        OpenGLContent::TransformMesh(phyMesh_.get(), origin);
        std::unique_ptr<btCompoundShape> cShape = std::make_unique<btCompoundShape>();
        cShape->addChildShape(origin, shape);
        collisionShape_ = std::move(cShape);
        BuildRigidBody();
    }
}

Obstacle::~Obstacle()
{
    btBvhTriangleMeshShape* tms;
    if ((tms = dynamic_cast<btBvhTriangleMeshShape*>(collisionShape_.get())) != nullptr)
    {
        btTriangleIndexVertexArray* tva = static_cast<btTriangleIndexVertexArray*>(tms->getMeshInterface());
        delete [] tva->getIndexedMeshArray()[0].m_vertexBase;
        delete [] tva->getIndexedMeshArray()[0].m_triangleIndexBase;
        delete tva;
    }
    btCompoundShape* cs;
    if ((cs = dynamic_cast<btCompoundShape*>(collisionShape_.get())) != nullptr)
    {
        for (int i = 0; i < cs->getNumChildShapes(); ++i)
            delete cs->getChildShape(i);
    }
}

StaticEntityType Obstacle::GetStaticType()
{
    return StaticEntityType::OBSTACLE;
}
    
void Obstacle::BuildGraphicalObject()
{
    if(graMesh_ == nullptr || !SimulationApp::GetApp()->HasGraphics())
        return;
        
    graObjectId_ = static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetGlPipeline()->GetContent()->BuildObject(graMesh_.get());
    phyObjectId_ = static_cast<GraphicalSimulationApp*>(SimulationApp::GetApp())->GetGlPipeline()->GetContent()->BuildObject(phyMesh_.get());
}

std::vector<Renderable> Obstacle::Render()
{
    std::vector<Renderable> items(0);
	
    if(rigidBody_ != nullptr && IsRenderable())
    {
        Renderable item;
        item.type = RenderableType::SOLID;
        item.materialName = mat_.name;
        
        if(dm_ == DisplayMode::GRAPHICAL && graObjectId_ >= 0)
        { 
            item.objectId = graObjectId_;
            item.lookId = lookId_;
            item.model = glMatrixFromTransform(GetTransform());
            items.push_back(item);
        }
        else if(dm_ == DisplayMode::PHYSICAL && phyObjectId_ >= 0)
        {
            item.objectId = phyObjectId_;
            item.lookId = -1;
            item.model = glMatrixFromTransform(GetTransform());
            items.push_back(item);
        }
    }
	
	return items;
}

}

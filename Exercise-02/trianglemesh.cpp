// ========================================================================= //
// Authors: Daniel Rutz, Daniel Ströter, Roman Getto, Matthias Bein          //
//                                                                           //
// GRIS - Graphisch Interaktive Systeme                                      //
// Technische Universität Darmstadt                                          //
// Fraunhoferstrasse 5                                                       //
// D-64283 Darmstadt, Germany                                                //
//                                                                           //
// Content: Simple class for reading and rendering triangle meshes           //
// ========================================================================= //

#include <cfloat>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>

#include <QtMath>
#include <QOpenGLContext>
#include <QOpenGLFunctions_2_1>

#include "trianglemesh.h"

// =========================
// === PRIVATE FUNCTIONS ===
// =========================

void TriangleMesh::calculateNormals() {
    normals.clear();
    normals.resize(vertices.size());
    for (const auto& face : triangles) {
        const GLuint iX = face[0];
        const GLuint iY = face[1];
        const GLuint iZ = face[2];

        const Vertex& vecX = vertices[iX];
        const Vertex& vecY = vertices[iY];
        const Vertex& vecZ = vertices[iZ];

        const Vertex vec1 = vecY - vecX;
        const Vertex vec2 = vecZ - vecX;
        const Vertex normal = cross(vec1, vec2);

        normals[iX] += normal;
        normals[iY] += normal;
        normals[iZ] += normal;
    }

    for (auto& normal : normals) {
        normal.normalize();
    }
}

void TriangleMesh::rewriteAllVBOs() {
    //TODO: Fill VBO buffers with data (Ex. 2)

    if (VBOv == 0 || VBOn == 0 || VBOf == 0) return;

    // Upload vertex data
    f->glBindBuffer(GL_ARRAY_BUFFER, VBOv);
    f->glBufferData(GL_ARRAY_BUFFER,
                    vertices.size() * sizeof(Vertex),
                    vertices.data(),
                    GL_STATIC_DRAW);

    // Upload normal data
    f->glBindBuffer(GL_ARRAY_BUFFER, VBOn);
    f->glBufferData(GL_ARRAY_BUFFER,
                    normals.size() * sizeof(Normal),
                    normals.data(),
                    GL_STATIC_DRAW);

    // Upload index data
    f->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, VBOf);
    f->glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                    triangles.size() * sizeof(Triangle),
                    triangles.data(),
                    GL_STATIC_DRAW);

    // Unbind buffers
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
    f->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void TriangleMesh::createAllVBOs() {
    //TODO: Generate Buffers (Ex. 2)

    // Generate vertex buffer
    if (VBOv == 0)
        f->glGenBuffers(1, &VBOv);

    // Generate normal buffer
    if (VBOn == 0)
        f->glGenBuffers(1, &VBOn);

    // Generate index buffer
    if (VBOf == 0)
        f->glGenBuffers(1, &VBOf);

    // Upload data into buffers
    rewriteAllVBOs();
}

void TriangleMesh::cleanupVBO() {
	// delete VBO
    if (VBOv != 0) f->glDeleteBuffers(1, &VBOv);
	if (VBOn != 0) f->glDeleteBuffers(1, &VBOn);
	if (VBOf != 0) f->glDeleteBuffers(1, &VBOf);
	VBOv = 0;
	VBOn = 0;
	VBOf = 0;
}

void TriangleMesh::cleanup() {
	// clear mesh data
	vertices.clear();
	triangles.clear();
	normals.clear();
	// clear bounding box data
	boundingBoxMin = Vec3f(FLT_MAX, FLT_MAX, FLT_MAX);
	boundingBoxMax = Vec3f(-FLT_MAX, -FLT_MAX, -FLT_MAX);

	// clear VBO data
	cleanupVBO();
}

// ===============================
// === CONSTRUCTOR, DESTRUCTOR ===
// ===============================

TriangleMesh::TriangleMesh(QOpenGLFunctions_2_1* f) :
	VBOv(0), VBOn(0), VBOf(0), f(f)
{ }

TriangleMesh::~TriangleMesh()
{
	// delete VBO
	if (VBOv != 0) f->glDeleteBuffers(1, &VBOv);
	if (VBOn != 0) f->glDeleteBuffers(1, &VBOn);
	if (VBOf != 0) f->glDeleteBuffers(1, &VBOf);
}

// ================
// === RAW DATA ===
// ================

void TriangleMesh::flipNormals() {
  for (auto& normal : normals) {
    normal *= -1.0;
  }
}

void TriangleMesh::translateToCenter(const Vec3f& newBBmid) {
	Vec3f trans = newBBmid - boundingBoxMid;
	for (auto& vertex : vertices) {
        vertex += trans;
    }
	boundingBoxMin += trans;
	boundingBoxMax += trans;
	boundingBoxMid += trans;
	// data changed => fix VBOs
	rewriteAllVBOs();
}

void TriangleMesh::scaleToLength(const float newLength) {
	float length = std::max(std::max(boundingBoxSize.x(), boundingBoxSize.y()), boundingBoxSize.z());
	float scale = newLength / length;
	for (auto& vertex : vertices) {
        vertex *= scale;
    }
	boundingBoxMin *= scale;
	boundingBoxMax *= scale;
	boundingBoxMid *= scale;
	boundingBoxSize *= scale;
	// data changed => fix VBOs
	rewriteAllVBOs();
}

// =================
// === LOAD MESH ===
// =================

void TriangleMesh::loadOBJ(const char* filename) 
{
    std::ifstream in(filename);
    if (!in.is_open()) {
        std::cout << "loadOBJ: can not find " << filename << std::endl;
        return;
    }

    vertices.resize(0);
    triangles.resize(0);
    normals.resize(0);

    // Load all vertices and triangles and ignore other entries.
    while (!in.eof()) 
    {
        std::string s;        
        in >> s;

        if (s == "v") {
            // read and store a vertex
            GLfloat x, y, z;
            in >> x >> y >> z;
            vertices.push_back({ x, y, z });

			// update bounding box
			boundingBoxMin[0] = std::min(x, boundingBoxMin[0]);
			boundingBoxMin[1] = std::min(y, boundingBoxMin[1]);
			boundingBoxMin[2] = std::min(z, boundingBoxMin[2]);
			boundingBoxMax[0] = std::max(x, boundingBoxMax[0]);
			boundingBoxMax[1] = std::max(y, boundingBoxMax[1]);
			boundingBoxMax[2] = std::max(z, boundingBoxMax[2]);
			
			// Ignore rest of line
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 
        } else if (s == "vn") {
            // read and store a vertex normal
            GLfloat x, y, z;
            in >> x >> y >> z;
            normals.push_back({ x, y, z });

			// Ignore rest of line
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 
        } else if (s == "f") 
        {
            // read and store a face
            std::string line;
            getline(in, line);
            std::stringstream ss(line);
            std::vector<int> indices;
            int num;

            while (ss >> num) {
                // convert negative indices to positive indices
                if (num < 0) num = vertices.size() + 1 + num;

                // Store and convert OBJ's 1-based indices to the required 0-based indices!
                indices.push_back(num - 1);
            }
            if (indices.size() == 3)
                triangles.push_back({ (unsigned int) indices[0], (unsigned int)indices[1], (unsigned int)indices[2]});
            else
                qWarning("The OBJ file contains polygons that are not triangles! Ignoring "
                        "entry, this will lead to holes in your mesh!");
        } else 
        {
            // Skip comments and other entries
            in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }

    }

	// update bounding box
	boundingBoxMid = 0.5f*boundingBoxMin + 0.5f*boundingBoxMax;
	boundingBoxSize = boundingBoxMax - boundingBoxMin;

	// close ifstream
	in.close();

    // calculate normals if they are not present in the file
    if(normals.size() != vertices.size())
        calculateNormals();
		
	// createVBO
	createAllVBOs();
}

void TriangleMesh::loadOBJ(const char* filename, const Vec3f& BBmid, const float BBlength) {
	loadOBJ(filename);
	translateToCenter(BBmid);
	scaleToLength(BBlength);
}

// ==============
// === RENDER ===
// ==============

void TriangleMesh::drawImmediate() {
    if (triangles.empty()) return;

    f->glBegin(GL_TRIANGLES);
    for (const auto& face : triangles) {
        const auto& vertex1 = vertices[face[0]];
        const auto& vertex2 = vertices[face[1]];
        const auto& vertex3 = vertices[face[2]];

        const auto& normal1 = normals[face[0]];
        const auto& normal2 = normals[face[1]];
        const auto& normal3 = normals[face[2]];

        f->glNormal3f(normal1.x(), normal1.y(), normal1.z());
        f->glVertex3f(vertex1.x(), vertex1.y(), vertex1.z());

        f->glNormal3f(normal2.x(), normal2.y(), normal2.z());
        f->glVertex3f(vertex2.x(), vertex2.y(), vertex2.z());

        f->glNormal3f(normal3.x(), normal3.y(), normal3.z());
        f->glVertex3f(vertex3.x(), vertex3.y(), vertex3.z());
    }
    f->glEnd();
}

void TriangleMesh::drawArray() {
    if (triangles.empty()) return;

    // Unbind VBOs
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
    f->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // Enable vertex and normal arrays
    f->glEnableClientState(GL_VERTEX_ARRAY);
    f->glEnableClientState(GL_NORMAL_ARRAY);

    // Specify vertex and normal data
    f->glVertexPointer(3, GL_FLOAT, sizeof(Vertex), vertices.data());
    f->glNormalPointer(GL_FLOAT, sizeof(Normal), normals.data());

    // Draw triangles
    f->glDrawElements(GL_TRIANGLES,
                      static_cast<GLsizei>(triangles.size() * 3),
                      GL_UNSIGNED_INT,
                      triangles.data());

    // Disable arrays
    f->glDisableClientState(GL_NORMAL_ARRAY);
    f->glDisableClientState(GL_VERTEX_ARRAY);
}

void TriangleMesh::drawVBO() {
    //TODO: Implement VBO Mode (Ex. 2)

    if (triangles.empty()) return;
    if (VBOv == 0 || VBOn == 0 || VBOf == 0) return;

    // Enable vertex and normal arrays
    f->glEnableClientState(GL_VERTEX_ARRAY);
    f->glEnableClientState(GL_NORMAL_ARRAY);

    // Bind vertex buffer
    f->glBindBuffer(GL_ARRAY_BUFFER, VBOv);
    f->glVertexPointer(3, GL_FLOAT, sizeof(Vertex), nullptr);

    // Bind normal buffer
    f->glBindBuffer(GL_ARRAY_BUFFER, VBOn);
    f->glNormalPointer(GL_FLOAT, sizeof(Normal), nullptr);

    // Bind index buffer
    f->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, VBOf);

    // Draw triangles
    f->glDrawElements(GL_TRIANGLES,
                      static_cast<GLsizei>(triangles.size() * 3),
                      GL_UNSIGNED_INT,
                      nullptr);

    // Disable arrays
    f->glDisableClientState(GL_NORMAL_ARRAY);
    f->glDisableClientState(GL_VERTEX_ARRAY);

    // Unbind buffers
    f->glBindBuffer(GL_ARRAY_BUFFER, 0);
    f->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}
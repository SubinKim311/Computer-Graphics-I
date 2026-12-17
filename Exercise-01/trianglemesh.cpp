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

#include <iostream>
#include <fstream>
#include <cfloat>

#include <sstream>
#include <string>
#include <algorithm>

#include <QtMath>
#include <QOpenGLContext>
#include <QOpenGLFunctions_2_1>

#include "trianglemesh.h"

void TriangleMesh::calculateNormals(bool weightByAngle)
{
    normals.clear();
    normals.resize(vertices.size());

    // SOLVED: 4a) calculate normals for each vertex

    for (const auto &triangle : triangles) {

        const auto &a = vertices[triangle[0]];
        const auto &b = vertices[triangle[1]];
        const auto &c = vertices[triangle[2]];

        Vec3f ab = b - a;
        Vec3f ac = c - a;
        Vec3f faceNormal = cross(ab, ac);

        if (weightByAngle) {
            faceNormal.normalize();
            for (int j = 0; j < 3; ++j) {
                // SOLVED: 4b) weight normals by angle if weightByAngle is true

                const auto &v1 = vertices[triangle[j]];
                const auto &v2 = vertices[triangle[(j + 1) % 3]];
                const auto &v3 = vertices[triangle[(j + 2) % 3]];

                Vec3f e1 = v2 - v1;
                Vec3f e2 = v3 - v1;
                e1.normalize();
                e2.normalize();

                float scalar = std::clamp(e1 * e2, -1.f, 1.f);
                float weight = std::acosf(scalar);

                normals[triangle[j]] += faceNormal * weight;
            }
        } else {
            for (int j = 0; j < 3; ++j) {
                normals[triangle[j]] += faceNormal;
            }
        }
    }

    for (auto &normal : normals) {
        // the normalize() function returns a boolean which can be used if you want to check for
        // erroneous normals
        normal.normalize();
    }
}

// ================
// === RAW DATA ===
// ================

vector<TriangleMesh::Vertex> &TriangleMesh::getPoints()
{
    return vertices;
}
vector<TriangleMesh::Triangle> &TriangleMesh::getTriangles()
{
    return triangles;
}

vector<TriangleMesh::Normal> &TriangleMesh::getNormals()
{
    return normals;
}

const vector<TriangleMesh::Vertex> &TriangleMesh::getPoints() const
{
    return vertices;
}

const vector<TriangleMesh::Triangle> &TriangleMesh::getTriangles() const
{
    return triangles;
}

const vector<TriangleMesh::Normal> &TriangleMesh::getNormals() const
{
    return normals;
}

void TriangleMesh::flipNormals()
{
    for (auto &normal : normals) {
        normal *= -1.0;
    }
}

// =================
// === LOAD MESH ===
// =================

void TriangleMesh::loadLSA(const char *filename)
{
    std::ifstream in(filename);
    if (!in.is_open()) {
        cout << "loadLSA: can not open " << filename << endl;
        return;
    }

    float baseline = -1.0; // Initial baseline with invalid value. Needs to be updated when reading the file.
    vertices.resize(0);
    triangles.resize(0);

    // read vertices and triangles
    // SOLVED: 2) read alpha, beta, gamma for each vertex and calculate vertex coordinates
    // SOLVED: 2) read all triangles from the file

    bool invalidModel = false;

    std::string line;
    int lineNumber = 0; // For error messages
    while (std::getline(in, line)) {
        ++lineNumber;
        std::istringstream ls(line); // Line as stream
        std::string type;
        ls >> type; // First word: b, v, f, #

        if (type == "b") {
            float token;
            ls >> token;
            if (token <= 0) {
                reportError("loadLSA", filename, lineNumber,
                            "invalid baseline '" + std::to_string(token)
                                    + "' must be positive, loading model failed");
                invalidModel = true;
                break;
            }
            baseline = token;
        } else if (type == "v") {
            if (baseline < 0) {
                reportError("loadLSA", filename, lineNumber,
                            "vertex before baseline 'b', loading model failed");
                invalidModel = true;
                break;
            }
            float alphaDeg, betaDeg, gammaDeg;
            ls >> alphaDeg >> betaDeg >> gammaDeg;

            Vertex v;
            if (!lsaToVertex(alphaDeg, betaDeg, gammaDeg, baseline, v)) {
                reportError("loadLSA", filename, lineNumber,
                            "laser and camera ray do not meet in front of the scanner, "
                            "loading model failed");
                invalidModel = true;
                break;
            }
            vertices.push_back(v);

        } else if (type == "f") {
            parseFace(ls, "loadLSA", filename, lineNumber);
        }
    }

    if (invalidModel) {
        vertices.resize(0);
        triangles.resize(0);
    }

    // calculate normals
    calculateNormals();
}

void TriangleMesh::loadOBJ(const char *filename)
{
    std::ifstream in(filename);
    if (!in.is_open()) {
        cout << "loadOBJ: can not find " << filename << endl;
        return;
    }

    vertices.resize(0);
    triangles.resize(0);

    // read vertices and triangles
    // SOLVED: 1) read all vertices and triangles from the file
    // You can ignore all other information in the file

    std::string line;
    int lineNumber = 0; // For error messages
    while (std::getline(in, line)) {
        ++lineNumber;
        std::istringstream ls(line); // Line as stream
        std::string type;
        ls >> type; // First word: v, f, #

        if (type == "v") {
            float x, y, z;
            ls >> x >> y >> z;
            Vertex v(x, y, z);
            vertices.push_back(v);
        } else if (type == "f") {
            parseFace(ls, "loadOBJ", filename, lineNumber);
        }
    }

    // calculate normals
    calculateNormals();
}

bool TriangleMesh::parseFace(std::istringstream &ls, const char *loader, const char *filename,
                             int lineNumber)
{
    // Parse vertex indices
    std::string token;
    std::vector<int> vs;
    bool invalidV = false;
    while (ls >> token) {
        try {
            int v(std::stoi(token)); // Also support formats of downloaded obj files
            if (v < 1 || v > static_cast<int>(vertices.size())) {
                reportError(loader, filename, lineNumber,
                            "vertex index '" + token + "' out of range, skipping face");
                invalidV = true; // Invalid vertex index
                break;
            }
            vs.push_back(v);
        } catch (const std::exception &e) {
            reportError(loader, filename, lineNumber,
                        "cannot parse vertex index '" + token + "', skipping face");
            invalidV = true;
            break;
        }
    }

    if (invalidV) {
        return false;
    }

    // Not enough vertices for a triangle
    if (vs.size() < 3) {
        reportError(loader, filename, lineNumber, "face has fewer than 3 vertices, skipping face");
        return false;
    }

    // Create triangles (divide polygons in multiple triangles)
    // Fan-triangulation: Won’t work for concave polygons
    int v1 = vs[0];
    for (size_t i = 2; i < vs.size(); i++) {
        int v2 = vs[i - 1];
        int v3 = vs[i];
        Triangle t(v1 - 1, v2 - 1, v3 - 1); // Indices in files start with 1
        triangles.push_back(t);
    }

    return true;
}

bool TriangleMesh::lsaToVertex(float alphaDeg, float betaDeg, float gammaDeg, float baseline,
                               Vertex &out)
{
    const constexpr auto DEG_TO_RAD = M_PI / 180.;

    float tanAlpha = std::tan(DEG_TO_RAD * alphaDeg);
    float tanBeta = std::tan(DEG_TO_RAD * betaDeg);
    float tanGamma = std::tan(DEG_TO_RAD * gammaDeg);

    if (tanAlpha + tanBeta <= 0) {
        return false;
    }

    float d = baseline / (tanAlpha + tanBeta);
    float x = d * tanBeta;
    float y = d * tanGamma;
    float z = -d;

    out = Vertex(x, y, z);
    return true;
}

void TriangleMesh::reportError(const char *loader, const char *filename, int lineNumber,
                               const std::string &message)
{
    std::cerr << loader << ": " << filename << ":" << lineNumber << ": " << message << "\n";
}

// ==============
// === RENDER ===
// ==============

void TriangleMesh::draw(QOpenGLFunctions_2_1 *f)
{
    if (triangles.empty())
        return;

    // SOLVED: 3) draw triangles with immediate mode

    f->glBegin(GL_TRIANGLES);

    for (const auto &triangle : triangles) {
        for (int i = 0; i < 3; ++i) {
            const auto &n = normals[triangle[i]];
            const auto &v = vertices[triangle[i]];

            f->glNormal3f(n[0], n[1], n[2]);
            f->glVertex3f(v[0], v[1], v[2]);
        }
    }

    f->glEnd();
}

// ========================================================================= //
// Authors: Roman Getto, Matthias Bein                                       //
// mailto:roman.getto@gris.informatik.tu-darmstadt.de                        //
//                                                                           //
// GRIS - Graphisch Interaktive Systeme                                      //
// Technische Universität Darmstadt                                          //
// Fraunhoferstrasse 5                                                       //
// D-64283 Darmstadt, Germany                                                //
//                                                                           //
// Content: Simple class for reading and rendering triangle meshes            //
// ========================================================================== //
#ifndef TRIANGLEMESH_H
#define TRIANGLEMESH_H

#include <array>
#include <sstream>
#include <string>
#include <vector>

#include <QOpenGLFunctions_2_1>

#include "vec3.h"

using namespace std;

class TriangleMesh
{

private:
    // typedefs for data
    typedef Vec3i Triangle;
    typedef Vec3f Normal;
    typedef Vec3f Vertex;
    typedef vector<Triangle> Triangles;
    typedef vector<Normal> Normals;
    typedef vector<Vertex> Vertices;

    // data of TriangleMesh
    Vertices vertices;
    Normals normals;
    Triangles triangles;

    // === LOAD HELPERS ===

    // Parse the indices of one face line ("f ..." without the leading "f"),
    // split polygons into triangles (fan) and append them to triangles.
    // Returns false and skips the face if an index is invalid or there are fewer than 3.
    bool parseFace(std::istringstream &ls, const char *loader, const char *filename,
                   int lineNumber);

    // Convert laser scanner angles (in degrees) to a vertex position.
    // Returns false if laser and camera ray do not meet in front of the scanner.
    static bool lsaToVertex(float alphaDeg, float betaDeg, float gammaDeg, float baseline,
                            Vertex &out);

    // Print "<loader>: <filename>:<lineNumber>: <message>" to std::cerr.
    static void reportError(const char *loader, const char *filename, int lineNumber,
                            const std::string &message);

public:
    // ================
    // === RAW DATA ===
    // ================

    // get raw data references
    vector<Vertex> &getPoints();
    vector<Triangle> &getTriangles();
    vector<Normal> &getNormals();

    const vector<Vertex> &getPoints() const;
    const vector<Triangle> &getTriangles() const;
    const vector<Normal> &getNormals() const;

    // flip all normals
    void flipNormals();
    void calculateNormals(bool weightByAngle = false);
    void drawNormals();

    // =================
    // === LOAD MESH ===
    // =================

    // read from an LSA file. also calculates normals.
    void loadLSA(const char *filename);

    // read from an OBJ file. also calculates normals.
    void loadOBJ(const char *filename);

    // ==============
    // === RENDER ===
    // ==============

    // draw mesh with set transformation
    void draw(QOpenGLFunctions_2_1 *f);
};

#endif

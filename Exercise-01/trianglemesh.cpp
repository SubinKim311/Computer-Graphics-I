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

#include <QtMath>
#include <QOpenGLContext>
#include <QOpenGLFunctions_2_1>

#include <cmath>
#include <sstream> 

#include "trianglemesh.h"


namespace {

// readTriangle() : OBJ의 f 줄에서 정점 번호 3개를 읽어 c++배열 인덱스 3개로 바꿔주는 함수 (f 247 242 535를 읽으면 triangle에 (247 242 535)를 저장하고 true를 반환)
bool readTriangle(std::istringstream &line, int vertexCount, Vec3i &triangle)
{
    // (1) 반복문이 정점 번호를 하나 씩 읽는다
    // corner : 지금 읽고 있는 삼각형의 꼭짓점 자리. 0,1,2 세 번 반복함
    for (int corner = 0; corner < 3; ++corner) {
        std::string token;
        if (!(line >> token))
            return false;

        // OBJ accepts v, v/vt, v//vn and v/vt/vn.
        std::istringstream indexText(token.substr(0, token.find('/')));
        int index;
        char extra;
        if (!(indexText >> index) || (indexText >> extra) || index == 0)
            return false;

        // (2) 읽은 번호를 배열 인덱스로 바꾼다
        index = index > 0 ? index - 1 : vertexCount + index;
        // 양수 : OBJ가 1부터 세고 C++ 배열이 0부터 세므로 1을 뺀다. 247 -> 246
        // 음수 : 지금까지 읽은 정점의 끝에서부터 셈. 정점이 5개일 때 -1 -> 5 + (-1) = 4

        if (index < 0 || index >= vertexCount)
            return false;
        // 0 이나 범위를 벗어난 번호는 실패로 처리.

        triangle[corner] = index;
    }

    // (3) 세 번째 번호 뒤를 확인한다.
    std::string extra;
    return !(line >> extra) || extra.front() == '#';
    // 세 번째 번호 뒤에는 줄이 끝나거나 # 주석이 올 수 있음.
}
}

void TriangleMesh::calculateNormals(bool weightByAngle)
{
    normals.clear();
    normals.resize(vertices.size());
    // TODO: 4a) calculate normals for each vertex
    // TODO: 4b) weight normals by angle if weightByAngle is true
    for (const auto &triangle : triangles) {
        const auto &a = vertices[triangle[0]];
        const auto &b = vertices[triangle[1]];
        const auto &c = vertices[triangle[2]];

        Normal faceNormal = cross(b - a, c - a);
        const float faceLength = faceNormal.length();
        if (faceLength == 0.f)
            continue;

        if (weightByAngle)
            faceNormal /= faceLength;

        for (int corner = 0; corner < 3; ++corner) {
            const int index = triangle[corner];
            float weight = 1.f;

            if (weightByAngle) {
                const auto u = vertices[triangle[(corner + 1) % 3]] - vertices[index];
                const auto v = vertices[triangle[(corner + 2) % 3]] - vertices[index];
                const float cosine = (u * v) / (u.length() * v.length());
                weight = std::acos(qBound(-1.f, cosine, 1.f));
            }

            normals[index] += faceNormal * weight;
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

// delphin.lsa 파일의 구성
// b 5 (카메라와 레이저 사이의 거리)
// v 57.6311 7.13124 -2.83448 (정점마다 측정한 각도)

//loadLSA() : 이 정보를 바탕으로 정점이 3D 공간의 어디에 있는지 계산 "광학삼각측량"
{
    const constexpr auto DEG_TO_RAD = M_PI / 180.;

    std::ifstream in(filename);
    if (!in.is_open()) {
        cout << "loadLSA: can not open " << filename << endl;
        return;
    }

    float baseline = -1.0; // Initial baseline with invalid value. Needs to be updated when reading the file.
    vertices.resize(0);
    triangles.resize(0);
    // read vertices and triangles
    // TODO: 2) read alpha, beta, gamma for each vertex and calculate vertex coordinates
    // TODO: 2) read all triangles from the file
    std::string row;
    while (std::getline(in, row)) {
        std::istringstream line(row);
        std::string key;
        line >> key;

        // 카메라와 레이저 사이의 거리를 baseline에 저장
        if (key == "b") {
            if (!(line >> baseline) || !std::isfinite(baseline) || baseline <= 0.0f) {
                std::cerr << "Invalid LSA baseline: " << filename << '\n';
                return;
            }
        } 
        // 숫자 세 개를 각도 alpha, beta, gamma로 읽고, 계산한 (x,y,z)를 vertices에 저장
        // Task1(OBJ)에서는 v에 좌표가 들어있지만, Task2(LSA)에서는 좌표를 계산하는 데 필요한 각도가 들어있다.
        else if (key == "v") {
            double alpha, beta, gamma;
            if (baseline <= 0.0f || !(line >> alpha >> beta >> gamma)) {
                std::cerr << "Invalid LSA vertex: " << filename << '\n';
                return;
            }

            // (1) 위에서 내려다보면 x와 z를 구할 수 있다.
            // 카메라는 원점에 있고, 레이저는 x축 방향으로 baseline만큼 떨어져 있다. 
            // 정점의 앞쪽 길이를 depth라고 하면, 위에서 봤을 때 다음과 같은 관계가 성립한다.

            // 카메라 ~ 정점의 x 방향 차이 x = depth * tan(Beta)
            // 정점 ~ 레이저의 x 방향 차이 b - x = depth * tan(Alpha)

            // 두 식을 더하면 좌변의 x가 사라져서 이미 아는 거리 b와 두 각도만으로도 깊이를 구할 수 있다.

            const double laserSlope = std::tan(alpha * DEG_TO_RAD);
            const double cameraSlope = std::tan(beta * DEG_TO_RAD);
            const double denominator = laserSlope + cameraSlope;
            if (!std::isfinite(denominator) || denominator <= 1e-12) {
                std::cerr << "Invalid LSA depth: " << filename << '\n';
                return;
            }

            const double depth = baseline / denominator;
            const double x = depth * cameraSlope;
            const double y = std::hypot(baseline - x, depth) * std::tan(gamma * DEG_TO_RAD);

            vertices.emplace_back(static_cast<float>(x), static_cast<float>(y),
                                  static_cast<float>(-depth));
        } 
        // Task1의 readTriangle() 을 그대로 호출해 삼각형 인덱스를 triangles에 저장.
        else if (key == "f") {
            Triangle triangle;
            if (readTriangle(line, static_cast<int>(vertices.size()), triangle))
                triangles.push_back(triangle);
        }
    }

    // calculate normals
    calculateNormals();
    std::cout << filename << ": " << vertices.size() << " vertices, " << triangles.size()
              << " triangles" << std::endl;
}


void TriangleMesh::loadOBJ(const char *filename)
{
    std::ifstream in(filename);
    if (!in) { // 파일을 열었는지 확인
        std::cerr << "Cannot open OBJ: " << filename << '\n';
        return;
    }

    // TriangleMesh 객체에 새 모델을 불러올 때, 이전 모델의 데이터를 비우기 위해 사용.
    vertices.clear(); // 이전 정점 좌표 지우기
    triangles.clear(); // 이전 삼각형 인덱스 비우기

    // read vertices and triangles
    // TODO: 1) read all vertices and triangles from the file

    // row : 파일에서 가져온 한 줄 (f 247 242 535)
    // line : 그 줄을 앞에서부터 읽는 입력 스트림 (어디까지 읽었는지 기억함)
    // key : 그 줄에서 처음 읽은 v 또는 f
    // >> : 다음 숫자 하나를 읽어 오른쪽에 있는 변수에 넣고, 같은 입력스트림을 돌려줌. 

    std::string row; // row (f 247 242 535) 에 한 줄 전체를 글자로 저장
    while (std::getline(in, row)) { // in은 파일 전체를 읽는 스트림
        std::istringstream line(row); // 그 글을 처음부터 읽을 수 있도록 line으로 만듦
        std::string key;
        line >> key; //line에서 다음 단어 하나를 읽어 key에 저장하라. >> 왼쪽은 읽는 곳, 오른쪽은 읽은 값을 저장하는 변수

        // v 줄이면 정점 좌표를 저장
        if (key == "v") { 
            Vertex vertex;
            if (line >> vertex.x() >> vertex.y() >> vertex.z()) // 숫자 3 개를 각각 x, y, z에 저장. >>는 다음 숫자 하나를 읽고 같은 스트림을 돌려주므로, x, y, z를 순서대로 읽을 수 있다.
                vertices.push_back(vertex); // 세 숫자를 모두 읽었을 때만 vertices에 저장 (v 0 1 처럼 z가 빠진 줄은 정점 배열에 추가되지 않음)
        }
        // f 줄이면 readTriangle() 으로 인덱스를 읽음
        else if (key == "f") { 
            Triangle triangle;
            if (readTriangle(line, static_cast<int>(vertices.size()), triangle))
                triangles.push_back(triangle);
        }
    }

    calculateNormals();
    std::cout << filename << ": " << vertices.size() << " vertices, " << triangles.size()
              << " triangles" << std::endl;

}

// ==============
// === RENDER ===
// ==============

void TriangleMesh::draw(QOpenGLFunctions_2_1 *f)
{
    if (triangles.empty())
        return;

    // TODO: 3) draw triangles with immediate mode
    f->glBegin(GL_TRIANGLES);

    for (const auto &triangle : triangles) {
        for (int corner = 0; corner < 3; ++corner) {
            const int index = triangle[corner];
            const auto &vertex = vertices[index];
            const auto &normal = normals[index];

            f->glNormal3f(normal.x(), normal.y(), normal.z());
            f->glVertex3f(vertex.x(), vertex.y(), vertex.z());
        }
    }

    f->glEnd();
}

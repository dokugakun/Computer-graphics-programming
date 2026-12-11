#ifndef MESH3D_H
#define MESH3D_H

#include "math3d.h"
#include <vector>
#include <utility>
#include <QString>

struct Triangle
{
    int i0 = 0;
    int i1 = 0;
    int i2 = 0;
};

struct GearParams
{
    int seed = 101;
    int N = 6;
    int M = 4;
    double rOut = 100.0;
    double rIn = 65.0;
    double rHole = 25.0;
    double dx = 0.0;
    double dy = 0.0;
    double H = 60.0;
    double alphaTwistDeg = 25.0;
    double kTaper = 0.85;
};

struct MeshDiagnostics
{
    int V = 0;
    int E = 0;
    int F = 0;
    int euler = 0;
    int expectedGenus = 0;
    Math3D::Vec3 centerOfMass;
    double surfaceArea = 0.0;
};

struct Mesh3D
{
    QString name;
    int genus = 0;
    std::vector<Math3D::Vec4> vertices;
    std::vector<Triangle> triangles;
    std::vector<std::pair<int, int>> uniqueEdges;

    void rebuildUniqueEdges();
    MeshDiagnostics computeDiagnostics(const Math3D::Mat4 &modelMatrix) const;

    static Mesh3D generateTwistedGear(int seed, GearParams &outParams);
    static Mesh3D generateLetterC();
};

#endif // MESH3D_H
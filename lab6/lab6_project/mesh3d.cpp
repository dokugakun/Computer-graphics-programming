#include "mesh3d.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <set>

namespace
{
struct Pt2
{
    double x = 0.0;
    double y = 0.0;
};

double cross2(const Pt2 &a, const Pt2 &b, const Pt2 &c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool pointInTriangle2D(const Pt2 &p, const Pt2 &a, const Pt2 &b, const Pt2 &c)
{
    constexpr double EPS = 1e-9;
    double c1 = cross2(a, b, p);
    double c2 = cross2(b, c, p);
    double c3 = cross2(c, a, p);
    return c1 >= -EPS && c2 >= -EPS && c3 >= -EPS;
}

bool segmentsProperlyIntersect(const Pt2 &a, const Pt2 &b, const Pt2 &c, const Pt2 &d)
{
    constexpr double EPS = 1e-9;
    double d1 = cross2(a, b, c);
    double d2 = cross2(a, b, d);
    double d3 = cross2(c, d, a);
    double d4 = cross2(c, d, b);
    if (((d1 > EPS && d2 < -EPS) || (d1 < -EPS && d2 > EPS)) &&
        ((d3 > EPS && d4 < -EPS) || (d3 < -EPS && d4 > EPS)))
    {
        return true;
    }
    return false;
}

bool pointInPoly2D(const Pt2 &p, const std::vector<Pt2> &poly)
{
    bool inside = false;
    size_t n = poly.size();
    for (size_t i = 0, j = n - 1; i < n; j = i++)
    {
        bool cond = ((poly[i].y > p.y) != (poly[j].y > p.y)) &&
                    (p.x < (poly[j].x - poly[i].x) * (p.y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x);
        if (cond) inside = !inside;
    }
    return inside;
}

// Триангуляция простого CCW-многоугольника методом отрезания ушей (Ear Clipping)
std::vector<Triangle> earClipCCW(const std::vector<Pt2> &allPts, std::vector<int> poly)
{
    std::vector<Triangle> tris;
    int guard = static_cast<int>(poly.size()) * static_cast<int>(poly.size()) + 10;

    while (poly.size() > 3 && guard-- > 0)
    {
        bool clipped = false;
        size_t n = poly.size();

        for (size_t i = 0; i < n; ++i)
        {
            int iPrev = poly[(i + n - 1) % n];
            int iCurr = poly[i];
            int iNext = poly[(i + 1) % n];

            if (iPrev == iCurr || iCurr == iNext || iPrev == iNext)
            {
                poly.erase(poly.begin() + static_cast<ptrdiff_t>(i));
                clipped = true;
                break;
            }

            const Pt2 &a = allPts[iPrev];
            const Pt2 &b = allPts[iCurr];
            const Pt2 &c = allPts[iNext];

            // Ухо должно быть выпуклым (CCW: cross > 0)
            if (cross2(a, b, c) <= 1e-9) continue;

            bool containsOther = false;
            for (size_t j = 0; j < n; ++j)
            {
                int idx = poly[j];
                if (idx == iPrev || idx == iCurr || idx == iNext) continue;
                if (pointInTriangle2D(allPts[idx], a, b, c))
                {
                    containsOther = true;
                    break;
                }
            }

            if (!containsOther)
            {
                tris.push_back({iPrev, iCurr, iNext});
                poly.erase(poly.begin() + static_cast<ptrdiff_t>(i));
                clipped = true;
                break;
            }
        }

        if (!clipped) break;
    }

    if (poly.size() == 3)
    {
        tris.push_back({poly[0], poly[1], poly[2]});
    }
    return tris;
}

// Сшивка внешнего контура (CCW) и отверстия (CCW в массиве, инвертируется в CW) через кратчайший мост
std::vector<int> spliceOuterAndHole(const std::vector<Pt2> &allPts,
                                    const std::vector<int> &outerCCW,
                                    const std::vector<int> &holeCCW)
{
    std::vector<Pt2> outerPts, holePts;
    for (int idx : outerCCW) outerPts.push_back(allPts[idx]);
    for (int idx : holeCCW) holePts.push_back(allPts[idx]);

    int bestO = 0, bestH = 0;
    double bestDistSq = 1e30;

    for (int oi = 0; oi < static_cast<int>(outerCCW.size()); ++oi)
    {
        for (int hi = 0; hi < static_cast<int>(holeCCW.size()); ++hi)
        {
            const Pt2 &pO = allPts[outerCCW[oi]];
            const Pt2 &pH = allPts[holeCCW[hi]];
            double dx = pO.x - pH.x, dy = pO.y - pH.y;
            double d2 = dx * dx + dy * dy;
            if (d2 >= bestDistSq) continue;

            Pt2 mid{(pO.x + pH.x) * 0.5, (pO.y + pH.y) * 0.5};
            if (!pointInPoly2D(mid, outerPts) || pointInPoly2D(mid, holePts)) continue;

            bool blocked = false;
            size_t nO = outerCCW.size();
            for (size_t k = 0; k < nO && !blocked; ++k)
            {
                int a = outerCCW[k], b = outerCCW[(k + 1) % nO];
                if (a == outerCCW[oi] || b == outerCCW[oi]) continue;
                if (segmentsProperlyIntersect(pO, pH, allPts[a], allPts[b])) blocked = true;
            }
            size_t nH = holeCCW.size();
            for (size_t k = 0; k < nH && !blocked; ++k)
            {
                int a = holeCCW[k], b = holeCCW[(k + 1) % nH];
                if (a == holeCCW[hi] || b == holeCCW[hi]) continue;
                if (segmentsProperlyIntersect(pO, pH, allPts[a], allPts[b])) blocked = true;
            }

            if (!blocked)
            {
                bestDistSq = d2;
                bestO = oi;
                bestH = hi;
            }
        }
    }

    // Формируем единый простой контур: outer (CCW) -> мост -> hole (CW) -> обратный мост
    std::vector<int> merged;
    int nO = static_cast<int>(outerCCW.size());
    int nH = static_cast<int>(holeCCW.size());
    merged.reserve(nO + nH + 2);

    for (int i = 0; i <= nO; ++i)
    {
        merged.push_back(outerCCW[(bestO + i) % nO]);
    }
    for (int i = 0; i <= nH; ++i)
    {
        int idx = (bestH - i + nH * 2) % nH; // Обход отверстия по часовой стрелке (CW)
        merged.push_back(holeCCW[idx]);
    }
    return merged;
}
} // namespace

void Mesh3D::rebuildUniqueEdges()
{
    std::set<std::pair<int, int>> edgeSet;
    for (const auto &t : triangles)
    {
        int vs[3] = {t.i0, t.i1, t.i2};
        for (int k = 0; k < 3; ++k)
        {
            int a = vs[k];
            int b = vs[(k + 1) % 3];
            if (a > b) std::swap(a, b);
            edgeSet.insert({a, b});
        }
    }
    uniqueEdges.assign(edgeSet.begin(), edgeSet.end());
}

MeshDiagnostics Mesh3D::computeDiagnostics(const Math3D::Mat4 &modelMatrix) const
{
    MeshDiagnostics diag;
    diag.V = static_cast<int>(vertices.size());
    diag.E = static_cast<int>(uniqueEdges.size());
    diag.F = static_cast<int>(triangles.size());
    diag.euler = diag.V - diag.E + diag.F;
    diag.expectedGenus = genus;

    if (vertices.empty()) return diag;

    std::vector<Math3D::Vec3> worldVerts;
    worldVerts.reserve(vertices.size());
    Math3D::Vec3 sum{0, 0, 0};

    for (const auto &v : vertices)
    {
        Math3D::Vec4 tv = modelMatrix * v;
        double invW = (std::abs(tv.w) > 1e-12) ? (1.0 / tv.w) : 1.0;
        Math3D::Vec3 p{tv.x * invW, tv.y * invW, tv.z * invW};
        worldVerts.push_back(p);
        sum = sum + p;
    }
    diag.centerOfMass = sum * (1.0 / static_cast<double>(worldVerts.size()));

    double area = 0.0;
    for (const auto &t : triangles)
    {
        Math3D::Vec3 e1 = worldVerts[t.i1] - worldVerts[t.i0];
        Math3D::Vec3 e2 = worldVerts[t.i2] - worldVerts[t.i0];
        area += 0.5 * Math3D::Vec3::cross(e1, e2).length();
    }
    diag.surfaceArea = area;
    return diag;
}

Mesh3D Mesh3D::generateTwistedGear(int seed, GearParams &outParams)
{
    std::mt19937 rng(static_cast<uint32_t>(seed));

    outParams.seed = seed;
    outParams.N = std::uniform_int_distribution<int>(5, 8)(rng);
    outParams.M = std::uniform_int_distribution<int>(3, 6)(rng);
    outParams.rOut = 100.0;
    outParams.rIn = std::uniform_real_distribution<double>(55.0, 75.0)(rng);
    outParams.rHole = std::uniform_real_distribution<double>(0.28 * outParams.rIn, 0.52 * outParams.rIn)(rng);

    double maxOffset = std::max(0.0, outParams.rIn - outParams.rHole - 12.0);
    double offR = std::uniform_real_distribution<double>(0.25 * maxOffset, 0.75 * maxOffset)(rng);
    double offAng = std::uniform_real_distribution<double>(0.0, 2.0 * Math3D::PI)(rng);
    outParams.dx = offR * std::cos(offAng);
    outParams.dy = offR * std::sin(offAng);

    outParams.H = std::uniform_real_distribution<double>(40.0, 80.0)(rng);
    outParams.alphaTwistDeg = std::uniform_real_distribution<double>(15.0, 45.0)(rng);
    outParams.kTaper = std::uniform_real_distribution<double>(0.75, 0.95)(rng);

    Mesh3D mesh;
    mesh.name = QString("Зубчатый фланец (Seed=%1)").arg(seed);
    mesh.genus = 1; // 1 сквозное отверстие -> V - E + F = 2 - 2*1 = 0

    int outerCount = 2 * outParams.N;
    int holeCount = outParams.M;
    int perFace = outerCount + holeCount;

    std::vector<Pt2> front2D;
    front2D.reserve(perFace);

    // Шаг 2.1: Внешний звездчатый контур (Z = 0, CCW)
    for (int i = 0; i < outerCount; ++i)
    {
        double angle = 2.0 * Math3D::PI * i / outerCount;
        double r = (i % 2 == 0) ? outParams.rOut : outParams.rIn;
        double x = r * std::cos(angle);
        double y = r * std::sin(angle);
        mesh.vertices.push_back({x, y, 0.0, 1.0});
        front2D.push_back({x, y});
    }

    // Шаг 2.2: Внутренний контур отверстия (Z = 0, CCW в массиве)
    for (int i = 0; i < holeCount; ++i)
    {
        double angle = 2.0 * Math3D::PI * i / holeCount;
        double x = outParams.dx + outParams.rHole * std::cos(angle);
        double y = outParams.dy + outParams.rHole * std::sin(angle);
        mesh.vertices.push_back({x, y, 0.0, 1.0});
        front2D.push_back({x, y});
    }

    // Шаг 3: Задняя грань (Z = H) с сужением k_taper и закруткой alpha_twist
    double twRad = outParams.alphaTwistDeg * Math3D::DEG2RAD;
    double c = std::cos(twRad), s = std::sin(twRad);
    for (int i = 0; i < perFace; ++i)
    {
        double x0 = front2D[i].x * outParams.kTaper;
        double y0 = front2D[i].y * outParams.kTaper;
        double xr = x0 * c - y0 * s;
        double yr = x0 * s + y0 * c;
        mesh.vertices.push_back({xr, yr, outParams.H, 1.0});
    }

    // Шаг 4.1: Внешние боковые стенки (нормаль наружу)
    for (int i = 0; i < outerCount; ++i)
    {
        int next = (i + 1) % outerCount;
        int f0 = i, f1 = next;
        int b0 = perFace + i, b1 = perFace + next;
        mesh.triangles.push_back({f0, f1, b1});
        mesh.triangles.push_back({f0, b1, b0});
    }

    // Шаг 4.2: Внутренние стенки отверстия (обратный обход — нормаль внутрь отверстия)
    for (int i = 0; i < holeCount; ++i)
    {
        int next = (i + 1) % holeCount;
        int f0 = outerCount + i, f1 = outerCount + next;
        int b0 = perFace + outerCount + i, b1 = perFace + outerCount + next;
        mesh.triangles.push_back({f0, b1, f1});
        mesh.triangles.push_back({f0, b0, b1});
    }

    // Шаг 4.3: Торцевые крышки (Ear Clipping многоугольника с дыркой)
    std::vector<int> outerIdx(outerCount), holeIdx(holeCount);
    for (int i = 0; i < outerCount; ++i) outerIdx[i] = i;
    for (int i = 0; i < holeCount; ++i) holeIdx[i] = outerCount + i;

    std::vector<int> mergedPoly = spliceOuterAndHole(front2D, outerIdx, holeIdx);
    std::vector<Triangle> capCCW = earClipCCW(front2D, mergedPoly);

    for (const auto &t : capCCW)
    {
        // Передняя крышка (Z = 0, нормаль -Z -> обратный обход CW в Oxy)
        mesh.triangles.push_back({t.i0, t.i2, t.i1});
        // Задняя крышка (Z = H, нормаль +Z -> прямой обход CCW в Oxy)
        mesh.triangles.push_back({perFace + t.i0, perFace + t.i1, perFace + t.i2});
    }

    mesh.rebuildUniqueEdges();
    return mesh;
}

Mesh3D Mesh3D::generateLetterC()
{
    Mesh3D mesh;
    mesh.name = "3D Буква «С» (Спесивцев)";
    mesh.genus = 0; // Без сквозных отверстий -> V - E + F = 2

    const int segs = 16;
    const double rOut = 95.0;
    const double rIn = 62.0;
    const double startDeg = 42.0;
    const double endDeg = 318.0;
    const double H = 45.0;

    std::vector<Pt2> contour2D;
    // Внешняя дуга против часовой стрелки
    for (int i = 0; i <= segs; ++i)
    {
        double ang = (startDeg + (endDeg - startDeg) * i / segs) * Math3D::DEG2RAD;
        contour2D.push_back({rOut * std::cos(ang), rOut * std::sin(ang)});
    }
    // Внутренняя дуга обратно по часовой стрелке
    for (int i = segs; i >= 0; --i)
    {
        double ang = (startDeg + (endDeg - startDeg) * i / segs) * Math3D::DEG2RAD;
        contour2D.push_back({rIn * std::cos(ang), rIn * std::sin(ang)});
    }

    int n = static_cast<int>(contour2D.size());
    for (int i = 0; i < n; ++i)
        mesh.vertices.push_back({contour2D[i].x, contour2D[i].y, -H * 0.5, 1.0});
    for (int i = 0; i < n; ++i)
        mesh.vertices.push_back({contour2D[i].x, contour2D[i].y,  H * 0.5, 1.0});

    // Боковые стенки (CCW снаружи)
    for (int i = 0; i < n; ++i)
    {
        int next = (i + 1) % n;
        int f0 = i, f1 = next;
        int b0 = n + i, b1 = n + next;
        mesh.triangles.push_back({f0, f1, b1});
        mesh.triangles.push_back({f0, b1, b0});
    }

    // Торцевые грани через Ear Clipping
    std::vector<int> polyIdx(n);
    for (int i = 0; i < n; ++i) polyIdx[i] = i;
    std::vector<Triangle> capCCW = earClipCCW(contour2D, polyIdx);

    for (const auto &t : capCCW)
    {
        mesh.triangles.push_back({t.i0, t.i2, t.i1});         // Передняя (-Z)
        mesh.triangles.push_back({n + t.i0, n + t.i1, n + t.i2}); // Задняя (+Z)
    }

    mesh.rebuildUniqueEdges();
    return mesh;
}
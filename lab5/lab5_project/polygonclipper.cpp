#include "polygonclipper.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
using namespace Geom;

double distSq(const Point2D &a, const Point2D &b)
{
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

double cross2D(const Point2D &a, const Point2D &b)
{
    return a.x * b.y - a.y * b.x;
}

bool pointOnSegment(const Point2D &p, const Point2D &a, const Point2D &b)
{
    double c = cross2D({b.x - a.x, b.y - a.y}, {p.x - a.x, p.y - a.y});
    double len = std::hypot(b.x - a.x, b.y - a.y);
    if (len <= EPS) return std::hypot(p.x - a.x, p.y - a.y) <= EPS;
    if (std::abs(c) > EPS * len) return false;
    return ge(p.x, std::min(a.x, b.x)) && le(p.x, std::max(a.x, b.x)) &&
           ge(p.y, std::min(a.y, b.y)) && le(p.y, std::max(a.y, b.y));
}

// Находит параметры t пересечения отрезка AB с отрезком CD (включая касания и коллинеарные наложения)
void collectEdgeIntersections(const Point2D &a, const Point2D &b,
                              const Point2D &c, const Point2D &d,
                              std::vector<double> &tParams)
{
    Point2D r{b.x - a.x, b.y - a.y};
    Point2D s{d.x - c.x, d.y - c.y};
    double denom = cross2D(r, s);
    Point2D ac{c.x - a.x, c.y - a.y};

    if (std::abs(denom) > EPS)
    {
        double t = cross2D(ac, s) / denom;
        double u = cross2D(ac, r) / denom;
        if (t >= -EPS && t <= 1.0 + EPS && u >= -EPS && u <= 1.0 + EPS)
        {
            tParams.push_back(std::clamp(t, 0.0, 1.0));
        }
    }
    else
    {
        // Параллельные / коллинеарные рёбра
        double lenR = std::hypot(r.x, r.y);
        if (lenR > EPS && std::abs(cross2D(ac, r)) <= EPS * lenR)
        {
            double r2 = r.x * r.x + r.y * r.y;
            double tc = (ac.x * r.x + ac.y * r.y) / r2;
            double td = ((d.x - a.x) * r.x + (d.y - a.y) * r.y) / r2;
            if (tc >= -EPS && tc <= 1.0 + EPS) tParams.push_back(std::clamp(tc, 0.0, 1.0));
            if (td >= -EPS && td <= 1.0 + EPS) tParams.push_back(std::clamp(td, 0.0, 1.0));
        }
    }
}

struct SubEdge
{
    Point2D a;
    Point2D b;
};

// Разбивает все рёбра polyA в точках пересечения с polyB
std::vector<SubEdge> subdividePolygonEdges(const Polygon2D &polyA, const Polygon2D &polyB)
{
    std::vector<SubEdge> result;
    for (const Ring2D &ringA : polyA)
    {
        size_t nA = ringA.size();
        if (nA < 3) continue;
        for (size_t i = 0; i < nA; ++i)
        {
            Point2D a = ringA[i];
            Point2D b = ringA[(i + 1) % nA];
            if (distSq(a, b) <= EPS * EPS) continue;

            std::vector<double> ts = {0.0, 1.0};
            for (const Ring2D &ringB : polyB)
            {
                size_t nB = ringB.size();
                if (nB < 3) continue;
                for (size_t j = 0; j < nB; ++j)
                {
                    collectEdgeIntersections(a, b, ringB[j], ringB[(j + 1) % nB], ts);
                }
            }

            std::sort(ts.begin(), ts.end());
            std::vector<double> uniq;
            for (double t : ts)
            {
                if (uniq.empty() || t - uniq.back() > EPS)
                {
                    uniq.push_back(t);
                }
            }

            for (size_t k = 0; k + 1 < uniq.size(); ++k)
            {
                Point2D p1{a.x + uniq[k] * (b.x - a.x), a.y + uniq[k] * (b.y - a.y)};
                Point2D p2{a.x + uniq[k + 1] * (b.x - a.x), a.y + uniq[k + 1] * (b.y - a.y)};
                if (distSq(p1, p2) > EPS * EPS)
                {
                    result.push_back({p1, p2});
                }
            }
        }
    }
    return result;
}

// Проверяет, лежит ли направленное ребро (a->b) на границе poly с тем же направлением
bool hasSameDirectionBoundaryEdge(const Point2D &a, const Point2D &b, const Polygon2D &poly)
{
    Point2D mid{(a.x + b.x) * 0.5, (a.y + b.y) * 0.5};
    Point2D dirA{b.x - a.x, b.y - a.y};

    for (const Ring2D &ring : poly)
    {
        size_t n = ring.size();
        for (size_t i = 0; i < n; ++i)
        {
            const Point2D &c = ring[i];
            const Point2D &d = ring[(i + 1) % n];
            if (pointOnSegment(mid, c, d))
            {
                Point2D dirB{d.x - c.x, d.y - c.y};
                double dot = dirA.x * dirB.x + dirA.y * dirB.y;
                if (dot > EPS) return true;
            }
        }
    }
    return false;
}

struct DirEdge
{
    int u;
    int v;
    bool used = false;
};
} // namespace

// Возвращает: 1 — строго внутри, 0 — на границе, -1 — строго снаружи
int PolygonClipper::classifyPointInPolygon(const Geom::Point2D &pt, const Geom::Polygon2D &poly)
{
    for (const auto &ring : poly)
    {
        size_t n = ring.size();
        for (size_t i = 0; i < n; ++i)
        {
            if (pointOnSegment(pt, ring[i], ring[(i + 1) % n]))
            {
                return 0;
            }
        }
    }

    bool inside = false;
    for (const auto &ring : poly)
    {
        size_t n = ring.size();
        for (size_t i = 0, j = n - 1; i < n; j = i++)
        {
            const auto &pi = ring[i];
            const auto &pj = ring[j];
            bool intersect = ((pi.y > pt.y) != (pj.y > pt.y)) &&
                             (pt.x < (pj.x - pi.x) * (pt.y - pi.y) / (pj.y - pi.y) + pi.x);
            if (intersect) inside = !inside;
        }
    }
    return inside ? 1 : -1;
}

Geom::Polygon2D PolygonClipper::clipWeilerAtherton(const Geom::Polygon2D &subject,
                                                   const Geom::Polygon2D &clipper)
{
    using namespace Geom;
    Polygon2D result;
    if (subject.empty() || clipper.empty()) return result;

    // 1. Разбиение рёбер Subject и Clipper во всех точках пересечения (включая вершины на рёбрах)
    std::vector<SubEdge> subEdges = subdividePolygonEdges(subject, clipper);
    std::vector<SubEdge> clipEdges = subdividePolygonEdges(clipper, subject);

    // 2. Отбор направленных полурёбер пересечения по классификации средней точки
    std::vector<Point2D> vertices;
    auto getVertexId = [&](const Point2D &p) -> int {
        for (size_t i = 0; i < vertices.size(); ++i)
        {
            if (std::abs(vertices[i].x - p.x) <= 1e-6 && std::abs(vertices[i].y - p.y) <= 1e-6)
            {
                return static_cast<int>(i);
            }
        }
        vertices.push_back(p);
        return static_cast<int>(vertices.size() - 1);
    };

    std::vector<DirEdge> edges;
    auto addEdge = [&](const Point2D &a, const Point2D &b) {
        int u = getVertexId(a);
        int v = getVertexId(b);
        if (u != v)
        {
            edges.push_back({u, v, false});
        }
    };

    for (const auto &e : subEdges)
    {
        Point2D mid{(e.a.x + e.b.x) * 0.5, (e.a.y + e.b.y) * 0.5};
        int cls = classifyPointInPolygon(mid, clipper);
        if (cls == 1 || (cls == 0 && hasSameDirectionBoundaryEdge(e.a, e.b, clipper)))
        {
            addEdge(e.a, e.b);
        }
    }

    for (const auto &e : clipEdges)
    {
        Point2D mid{(e.a.x + e.b.x) * 0.5, (e.a.y + e.b.y) * 0.5};
        int cls = classifyPointInPolygon(mid, subject);
        if (cls == 1)
        {
            addEdge(e.a, e.b);
        }
    }

    if (edges.empty()) return result;

    // 3. Построение списков исходящих рёбер для обхода замкнутых контуров (внешних и дыр)
    std::vector<std::vector<int>> adj(vertices.size());
    for (int i = 0; i < static_cast<int>(edges.size()); ++i)
    {
        adj[edges[i].u].push_back(i);
    }

    for (int startEdge = 0; startEdge < static_cast<int>(edges.size()); ++startEdge)
    {
        if (edges[startEdge].used) continue;

        Ring2D ring;
        int curEdge = startEdge;
        int startVertex = edges[curEdge].u;
        int safety = 0;

        while (curEdge != -1 && safety <= static_cast<int>(edges.size()) + 2)
        {
            safety++;
            edges[curEdge].used = true;
            int u = edges[curEdge].u;
            int v = edges[curEdge].v;
            ring.push_back(vertices[u]);

            if (v == startVertex) break;

            // Выбор следующего неиспользованного ребра (при касании в вершине — минимальный CW-угол от обратного вектора)
            double backAngle = std::atan2(vertices[u].y - vertices[v].y,
                                          vertices[u].x - vertices[v].x);
            int bestNext = -1;
            double bestCW = 1e9;

            for (int cand : adj[v])
            {
                if (edges[cand].used) continue;
                int w = edges[cand].v;
                double outAngle = std::atan2(vertices[w].y - vertices[v].y,
                                             vertices[w].x - vertices[v].x);
                double cw = std::fmod(backAngle - outAngle + 2.0 * PI, 2.0 * PI);
                if (cw <= EPS) cw = 2.0 * PI;
                if (cw < bestCW)
                {
                    bestCW = cw;
                    bestNext = cand;
                }
            }
            curEdge = bestNext;
        }

        if (ring.size() >= 3 && std::abs(signedArea(ring)) > EPS)
        {
            result.push_back(std::move(ring));
        }
    }

    return result;
}
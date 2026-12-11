#ifndef QUADTREE_H
#define QUADTREE_H

#include "geometry.h"
#include <vector>
#include <cstdint>

class Quadtree
{
public:
    struct Node
    {
        Geom::Rect2D bounds;
        int children[4] = {-1, -1, -1, -1};
        std::vector<int> segIndices;
        int depth = 0;

        bool isLeaf() const { return children[0] == -1; }
    };

    void build(const std::vector<Geom::Segment2D> &segments,
               const Geom::Rect2D &worldBounds,
               int maxDepth,
               int capacity = 32);

    void query(const Geom::Rect2D &window,
               std::vector<int> &outIndices,
               uint32_t &visitedNodes) const;

    const std::vector<Node> &nodes() const { return m_nodes; }
    int maxDepth() const { return m_maxDepth; }
    bool empty() const { return m_nodes.empty(); }

private:
    void insert(int nodeIdx, int segIdx, const Geom::Rect2D &segBox);
    void subdivide(int nodeIdx);
    void queryNode(int nodeIdx,
                   const Geom::Rect2D &window,
                   std::vector<int> &outIndices,
                   uint32_t &visitedNodes) const;

    const std::vector<Geom::Segment2D> *m_segments = nullptr;
    std::vector<Node> m_nodes;
    mutable std::vector<uint32_t> m_seenStamp;
    mutable uint32_t m_currentStamp = 0;
    int m_maxDepth = 7;
    int m_capacity = 32;
};

#endif // QUADTREE_H
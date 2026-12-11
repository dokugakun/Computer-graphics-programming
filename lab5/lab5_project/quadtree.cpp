#include "quadtree.h"
#include "lineclipper.h"

void Quadtree::build(const std::vector<Geom::Segment2D> &segments,
                     const Geom::Rect2D &worldBounds,
                     int maxDepth,
                     int capacity)
{
    m_segments = &segments;
    m_maxDepth = maxDepth;
    m_capacity = capacity;
    m_nodes.clear();
    m_nodes.reserve(1024);

    m_seenStamp.assign(segments.size(), 0);
    m_currentStamp = 0;

    Node root;
    root.bounds = worldBounds;
    root.depth = 0;
    m_nodes.push_back(std::move(root));

    for (int i = 0; i < static_cast<int>(segments.size()); ++i)
    {
        if (segments[i].aabb.intersects(worldBounds))
        {
            insert(0, i, segments[i].aabb);
        }
    }
}

void Quadtree::subdivide(int nodeIdx)
{
    Geom::Rect2D b = m_nodes[nodeIdx].bounds;
    double mx = 0.5 * (b.xmin + b.xmax);
    double my = 0.5 * (b.ymin + b.ymax);
    int nextDepth = m_nodes[nodeIdx].depth + 1;

    Geom::Rect2D childRects[4] = {
        {b.xmin, b.ymin, mx, my},
        {mx, b.ymin, b.xmax, my},
        {b.xmin, my, mx, b.ymax},
        {mx, my, b.xmax, b.ymax}
    };

    int baseIdx = static_cast<int>(m_nodes.size());
    for (int i = 0; i < 4; ++i)
    {
        Node child;
        child.bounds = childRects[i];
        child.depth = nextDepth;
        m_nodes.push_back(std::move(child));
        m_nodes[nodeIdx].children[i] = baseIdx + i;
    }

    std::vector<int> oldIndices = std::move(m_nodes[nodeIdx].segIndices);
    m_nodes[nodeIdx].segIndices.clear();

    for (int segIdx : oldIndices)
    {
        const Geom::Rect2D &sbox = (*m_segments)[segIdx].aabb;
        for (int i = 0; i < 4; ++i)
        {
            int cIdx = m_nodes[nodeIdx].children[i];
            if (!LineClipper::rejectByAABB(sbox, m_nodes[cIdx].bounds))
            {
                m_nodes[cIdx].segIndices.push_back(segIdx);
            }
        }
    }
}

void Quadtree::insert(int nodeIdx, int segIdx, const Geom::Rect2D &segBox)
{
    if (m_nodes[nodeIdx].isLeaf())
    {
        m_nodes[nodeIdx].segIndices.push_back(segIdx);
        if (static_cast<int>(m_nodes[nodeIdx].segIndices.size()) > m_capacity &&
            m_nodes[nodeIdx].depth < m_maxDepth)
        {
            subdivide(nodeIdx);
        }
        return;
    }

    for (int i = 0; i < 4; ++i)
    {
        int cIdx = m_nodes[nodeIdx].children[i];
        if (!LineClipper::rejectByAABB(segBox, m_nodes[cIdx].bounds))
        {
            insert(cIdx, segIdx, segBox);
        }
    }
}

void Quadtree::query(const Geom::Rect2D &window,
                     std::vector<int> &outIndices,
                     uint32_t &visitedNodes) const
{
    outIndices.clear();
    visitedNodes = 0;
    if (m_nodes.empty()) return;

    m_currentStamp++;
    if (m_currentStamp == 0)
    {
        std::fill(m_seenStamp.begin(), m_seenStamp.end(), 0);
        m_currentStamp = 1;
    }

    queryNode(0, window, outIndices, visitedNodes);
}

void Quadtree::queryNode(int nodeIdx,
                         const Geom::Rect2D &window,
                         std::vector<int> &outIndices,
                         uint32_t &visitedNodes) const
{
    visitedNodes++;
    const Node &node = m_nodes[nodeIdx];
    if (LineClipper::rejectByAABB(node.bounds, window))
    {
        return;
    }

    if (node.isLeaf())
    {
        for (int segIdx : node.segIndices)
        {
            if (m_seenStamp[segIdx] != m_currentStamp)
            {
                m_seenStamp[segIdx] = m_currentStamp;
                outIndices.push_back(segIdx);
            }
        }
        return;
    }

    for (int i = 0; i < 4; ++i)
    {
        queryNode(node.children[i], window, outIndices, visitedNodes);
    }
}
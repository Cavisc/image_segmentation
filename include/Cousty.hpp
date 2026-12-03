#ifndef COUSTY_HPP
#define COUSTY_HPP

#include "Graph.hpp"
#include "MergeNode.hpp"

#include <vector>

// Resultado da construcao da hierarquia
struct CoustyResult {
    int vertexCount;

    // Arestas que compoem a AGM
    std::vector<Edge> mst;

    // Historico das unioes que formam a hierarquia
    std::vector<MergeNode> mergeHistory;

    // Pai de cada no da hierarquia
    std::vector<int> hierarchyParent;
};

class Cousty {
public:
    CoustyResult buildHierarchy(const Graph& graph) const;

    std::vector<int> segment(
        const CoustyResult& hierarchy,
        double lambda
    ) const;
};

#endif
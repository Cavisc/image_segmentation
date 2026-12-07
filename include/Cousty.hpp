#ifndef COUSTY_HPP
#define COUSTY_HPP

#include "Graph.hpp"
#include "MergeNode.hpp"
#include "DSU.hpp"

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
private:
    // Atribui labels sequenciais (0, 1, 2, ...) as componentes da DSU
    static std::vector<int> labelsFromDSU(DSU& dsu, int vertexCount);

public:
    CoustyResult buildHierarchy(const Graph& graph) const;

    std::vector<int> segment(
        const CoustyResult& hierarchy,
        double lambda
    ) const;

    // Corta a hierarquia no nivel que possui exatamente
    // regionCount regioes (aplica as primeiras V - regionCount fusoes)
    std::vector<int> segmentByRegionCount(
        const CoustyResult& hierarchy,
        int regionCount
    ) const;

    // Mapa de saliencia Psi_G(w) (Cousty et al., Secoes 5 e 7):
    // para cada aresta {x, y} do grafo, o peso do menor ancestral
    // comum (LCA) de x e y na arvore de fusoes. Equivale ao menor
    // lambda a partir do qual x e y ficam na mesma regiao.
    //
    // O vetor retornado segue a mesma ordem de graph.getEdges().
    // O LCA e calculado com o algoritmo offline de Tarjan:
    // O((V + E) * alpha(V)).
    std::vector<double> computeSaliency(
        const Graph& graph,
        const CoustyResult& hierarchy
    ) const;
};

#endif
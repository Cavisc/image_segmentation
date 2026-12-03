#include "Cousty.hpp"

#include "DSU.hpp"

#include <iostream>
#include <algorithm>
#include <stdexcept>
#include <cmath>
#include <unordered_map>

CoustyResult Cousty::buildHierarchy(const Graph& graph) const {

    int vertexCount = graph.getVertexCount();

    if (vertexCount <= 0) {
        throw std::invalid_argument(
            "O grafo precisa possuir vertices."
        );
    }

    // 1. Copia as arestas do grafo
    std::vector<Edge> edges = graph.getEdges();

    // 2. Ordena as arestas por peso crescente
    std::sort(
        edges.begin(),
        edges.end(),
        [](const Edge& a, const Edge& b) {

            if (a.weight != b.weight) {
                return a.weight < b.weight;
            }

            // Desempate deterministico
            if (a.from != b.from) {
                return a.from < b.from;
            }

            return a.to < b.to;
        }
    );

    // 3. Cria uma DSU com historico habilitado
    DSU dsu(vertexCount, true);

    // 4. Armazena as arestas da AGM
    std::vector<Edge> mst;

    mst.reserve(vertexCount - 1);

    // 5. Executa Kruskal
    for (const Edge& edge : edges) {

        // Tenta unir os componentes e registra a hierarquia
        bool merged = dsu.unite(
            edge.from,
            edge.to,
            edge.weight
        );

        // Se a uniao aconteceu, a aresta pertence a AGM
        if (merged) {
            mst.push_back(edge);
        }

        // Uma AGM de um grafo conexo possui V - 1 arestas
        if (static_cast<int>(mst.size()) == vertexCount - 1) {
            break;
        }
    }

    // 6. Verifica se o grafo era conexo
    if (static_cast<int>(mst.size()) != vertexCount - 1) {
        throw std::runtime_error(
            "Nao foi possivel construir uma AGM: grafo desconexo."
        );
    }

    // 7. Monta o resultado
    CoustyResult result;

    result.vertexCount = vertexCount;
    result.mst = std::move(mst);
    result.mergeHistory = dsu.getMergeHistory();

    // 8. Constroi o relacionamento entre pais e filhos
    int totalNodes = 2 * vertexCount - 1;

    result.hierarchyParent.assign(totalNodes, -1);

    for (int i = 0; i < static_cast<int>(result.mergeHistory.size()); i++) {

        int parentNode = vertexCount + i;

        const MergeNode& merge = result.mergeHistory[i];

        result.hierarchyParent[merge.left] = parentNode;
        result.hierarchyParent[merge.right] = parentNode;
    }

    return result;
}

std::vector<int> Cousty::segment(
    const CoustyResult& hierarchy,
    double lambda
) const {

    // 1. Validar o limiar
    if (!std::isfinite(lambda) || lambda < 0.0) {
        throw std::invalid_argument(
            "Limiar lambda invalido."
        );
    }

    int vertexCount = hierarchy.vertexCount;

    if (vertexCount <= 0) {
        throw std::invalid_argument(
            "Hierarquia sem vertices."
        );
    }

    // 2. Criar uma DSU para representar os componentes
    DSU dsu(vertexCount);

    // 3. Percorrer as arestas da AGM
    for (const Edge& edge : hierarchy.mst) {

        // Se o peso ultrapassar lambda, podemos parar
        // porque as arestas estao ordenadas
        if (edge.weight > lambda) {
            break;
        }

        // Unir os vertices conectados pela aresta
        dsu.unite(edge.from, edge.to);
    }

    std::cout << "Limiar utilizado: " << lambda << '\n';

    std::cout << "Quantidade de componentes: "
          << dsu.getComponentCount() << '\n';

    // 4. Associar cada representante a um label
    std::unordered_map<int, int> labelsMap;

    std::vector<int> labels(vertexCount);

    int nextLabel = 0;

    for (int vertex = 0; vertex < vertexCount; vertex++) {

        int root = dsu.find(vertex);

        auto it = labelsMap.find(root);

        if (it == labelsMap.end()) {

            labelsMap[root] = nextLabel;

            labels[vertex] = nextLabel;

            nextLabel++;

        } else {

            labels[vertex] = it->second;
        }
    }

    return labels;
}
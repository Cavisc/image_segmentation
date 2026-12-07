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
    return labelsFromDSU(dsu, vertexCount);
}

std::vector<int> Cousty::segmentByRegionCount(
    const CoustyResult& hierarchy,
    int regionCount
) const {

    int vertexCount = hierarchy.vertexCount;

    if (regionCount < 1 || regionCount > vertexCount) {
        throw std::invalid_argument(
            "Quantidade de regioes invalida."
        );
    }

    // As arestas da AGM estao na mesma ordem das fusoes:
    // a i-esima aresta gerou a i-esima fusao. Aplicar as
    // primeiras V - k fusoes deixa exatamente k regioes.
    DSU dsu(vertexCount);

    int mergesToApply = vertexCount - regionCount;

    for (int i = 0; i < mergesToApply; i++) {
        const Edge& edge = hierarchy.mst[i];
        dsu.unite(edge.from, edge.to);
    }

    return labelsFromDSU(dsu, vertexCount);
}

std::vector<double> Cousty::computeSaliency(
    const Graph& graph,
    const CoustyResult& hierarchy
) const {

    const int vertexCount = hierarchy.vertexCount;
    const int totalNodes = 2 * vertexCount - 1;

    if (graph.getVertexCount() != vertexCount ||
        static_cast<int>(hierarchy.hierarchyParent.size()) != totalNodes) {
        throw std::invalid_argument(
            "A hierarquia nao corresponde ao grafo."
        );
    }

    const std::vector<Edge>& edges = graph.getEdges();
    const int edgeCount = static_cast<int>(edges.size());

    // 1. Peso de cada no da arvore de fusoes.
    //    Folhas (pixels) tem peso 0; o no interno V + i
    //    tem o peso da i-esima fusao.
    auto nodeWeight = [&](int node) -> double {
        return node < vertexCount
            ? 0.0
            : hierarchy.mergeHistory[node - vertexCount].weight;
    };

    // 2. Consultas de LCA em formato CSR: cada aresta e
    //    registrada nos seus dois extremos.
    std::vector<int> queryStart(vertexCount + 1, 0);

    for (const Edge& edge : edges) {
        queryStart[edge.from + 1]++;
        queryStart[edge.to + 1]++;
    }

    for (int v = 0; v < vertexCount; v++) {
        queryStart[v + 1] += queryStart[v];
    }

    std::vector<int> queryEdges(queryStart[vertexCount]);
    std::vector<int> fill(queryStart.begin(), queryStart.end() - 1);

    for (int e = 0; e < edgeCount; e++) {
        queryEdges[fill[edges[e].from]++] = e;
        queryEdges[fill[edges[e].to]++] = e;
    }

    fill.clear();
    fill.shrink_to_fit();

    // 3. LCA offline de Tarjan sobre a arvore de fusoes.
    //    A DFS e iterativa porque a arvore pode ser muito
    //    profunda (milhoes de nos em imagens grandes).
    DSU dsu(totalNodes);
    std::vector<int> ancestor(totalNodes);
    std::vector<char> visited(vertexCount, 0);
    std::vector<double> saliency(edgeCount, 0.0);

    for (int node = 0; node < totalNodes; node++) {
        ancestor[node] = node;
    }

    auto childOf = [&](int node, int which) -> int {
        const MergeNode& merge =
            hierarchy.mergeHistory[node - vertexCount];
        return which == 0 ? merge.left : merge.right;
    };

    // Pilha de (no, proximo filho a visitar)
    std::vector<std::pair<int, int>> stack;
    stack.reserve(1024);

    const int root = totalNodes - 1;
    stack.emplace_back(root, 0);

    while (!stack.empty()) {

        auto& [node, nextChild] = stack.back();

        // Folha: marca como visitada e responde as consultas
        // cujo outro extremo ja foi visitado.
        if (node < vertexCount) {

            int leaf = node;
            visited[leaf] = 1;

            for (int q = queryStart[leaf]; q < queryStart[leaf + 1]; q++) {

                const Edge& edge = edges[queryEdges[q]];

                int other = (edge.from == leaf) ? edge.to : edge.from;

                if (visited[other]) {
                    int lca = ancestor[dsu.find(other)];
                    saliency[queryEdges[q]] = nodeWeight(lca);
                }
            }

            stack.pop_back();

            if (!stack.empty()) {
                int parent = stack.back().first;
                dsu.unite(parent, leaf);
                ancestor[dsu.find(parent)] = parent;
            }

            continue;
        }

        // No interno: desce para o proximo filho ainda nao visitado.
        if (nextChild < 2) {
            int child = childOf(node, nextChild);
            nextChild++;
            stack.emplace_back(child, 0);
            continue;
        }

        // Os dois filhos foram processados: une o no ao pai.
        int finished = node;
        stack.pop_back();

        if (!stack.empty()) {
            int parent = stack.back().first;
            dsu.unite(parent, finished);
            ancestor[dsu.find(parent)] = parent;
        }
    }

    return saliency;
}

std::vector<int> Cousty::labelsFromDSU(DSU& dsu, int vertexCount) {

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
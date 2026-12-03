#include "Felzenszwalb.hpp"
#include "DSU.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <cmath>

std::vector<int> Felzenszwalb::segment(
    const Graph& graph,
    double k,
    int minSize
) const {

    // Validacao dos parametros
    if (!std::isfinite(k) || k < 0.0) {
        throw std::invalid_argument(
            "O parametro k nao pode ser negativo ou infinito."
        );
    }

    if (minSize < 1) {
        throw std::invalid_argument(
            "O tamanho minimo deve ser maior que zero."
        );
    }

    int vertexCount = graph.getVertexCount();

    if (vertexCount <= 0) {
        throw std::invalid_argument(
            "O grafo nao possui vertices."
        );
    }

    // Copia as arestas para permitir a ordenacao
    std::vector<Edge> edges = graph.getEdges();

    // Ordena as arestas pelo peso, em ordem crescente
    std::sort(
        edges.begin(),
        edges.end(),
        [](const Edge& a, const Edge& b) {
            if (a.weight != b.weight) {
                return a.weight < b.weight;
            }

            if (a.from != b.from) {
                return a.from < b.from;
            }

            return a.to < b.to;
        }
    );

    // Inicializa os conjuntos
    DSU dsu(vertexCount);

    // Armazena a diferenca interna de cada componente
    std::vector<double> internalDifference(vertexCount, 0.0);

    // -------------------------------------------------
    // PRIMEIRA ETAPA: criterio adaptativo de fusao
    // -------------------------------------------------

    for (const Edge& edge : edges) {

        int componentA = dsu.find(edge.from);
        int componentB = dsu.find(edge.to);

        // Ignora arestas dentro da mesma componente
        if (componentA == componentB) {
            continue;
        }

        // Calcula os limiares de cada componente
        double thresholdA =
            internalDifference[componentA] +
            k / dsu.getComponentSize(componentA);

        double thresholdB =
            internalDifference[componentB] +
            k / dsu.getComponentSize(componentB);

        // Verifica o criterio de fusao
        if (edge.weight <= std::min(thresholdA, thresholdB)) {

            dsu.unite(componentA, componentB);

            // Atualiza a diferenca interna da nova componente
            int newRoot = dsu.find(componentA);

            internalDifference[newRoot] = edge.weight;
        }
    }

    // -------------------------------------------------
    // SEGUNDA ETAPA: correcao pelo tamanho minimo
    // -------------------------------------------------

    for (const Edge& edge : edges) {

        int componentA = dsu.find(edge.from);
        int componentB = dsu.find(edge.to);

        if (componentA == componentB) {
            continue;
        }

        int sizeA = dsu.getComponentSize(componentA);
        int sizeB = dsu.getComponentSize(componentB);

        // Une componentes menores que o tamanho minimo
        if (sizeA < minSize || sizeB < minSize) {
            dsu.unite(componentA, componentB);
        }
    }

    // -------------------------------------------------
    // TERCEIRA ETAPA: gera rotulos consecutivos
    // -------------------------------------------------

    std::vector<int> labels(vertexCount);

    std::unordered_map<int, int> componentLabels;

    int nextLabel = 0;

    for (int vertex = 0; vertex < vertexCount; vertex++) {

        int root = dsu.find(vertex);

        // Se ainda nao existe um rotulo para essa componente
        if (componentLabels.find(root) == componentLabels.end()) {
            componentLabels[root] = nextLabel++;
        }

        labels[vertex] = componentLabels[root];
    }

    return labels;
}
#include "IFT.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <queue>
#include <stdexcept>

namespace {

// Entrada da fila de prioridade
struct QueueEntry {
    double cost;  // custo do caminho no momento da insercao
    std::uint64_t order;  // ordem de insercao (desempate FIFO)
    int vertex;
};

// A fila sempre entrega o vértice de menor custo
// Se houver empate, sai quem entrou primeiro (FIFO)
struct QueueCompare {
    bool operator()(const QueueEntry& a, const QueueEntry& b) const {
        if (a.cost != b.cost) {
            return a.cost > b.cost;
        }
        return a.order > b.order;
    }
};

// Custo do caminho (que chega em s com custo 'currentCost') estendido pela aresta (s, t) de peso 'arcWeight'
double extendPath(
    PathCost pathCost,
    double currentCost,
    double arcWeight
) {
    if (pathCost == PathCost::Max) {
        return std::max(currentCost, arcWeight);
    }

    return currentCost + arcWeight;
}

}  // namespace

IFTResult IFT::run(
    const Graph& graph,
    const std::vector<Seed>& seeds,
    PathCost pathCost
) const {

    int vertexCount = graph.getVertexCount();

    if (vertexCount <= 0) {
        throw std::invalid_argument("O grafo nao possui vertices.");
    }

    if (seeds.empty()) {
        throw std::invalid_argument(
            "A IFT precisa de pelo menos uma semente."
        );
    }

    const double infinity = std::numeric_limits<double>::infinity();

    // Mapas P, C e L do artigo. No começo estao vazios: sem predecessor, com custo infinito e sem rótulo.
    IFTResult result;
    result.predecessor.assign(vertexCount, -1);
    result.cost.assign(vertexCount, infinity);
    result.label.assign(vertexCount, -1);

    // Fila de prioridade Q
    std::priority_queue<
        QueueEntry,
        std::vector<QueueEntry>,
        QueueCompare
    > queue;

    std::uint64_t insertionOrder = 0;

    // Inicializacao: so as sementes tem custo finito (custo 0)
    for (const Seed& seed : seeds) {

        if (seed.vertex < 0 || seed.vertex >= vertexCount) {
            throw std::out_of_range("Semente com vertice invalido.");
        }

        if (seed.label < 0) {
            throw std::invalid_argument(
                "O rotulo da semente deve ser nao negativo."
            );
        }

        // Duas sementes no mesmo vertice: vale a primeira
        if (result.label[seed.vertex] != -1) {
            continue;
        }

        result.cost[seed.vertex] = 0.0;
        result.label[seed.vertex] = seed.label;

        queue.push({0.0, insertionOrder++, seed.vertex});
    }

    // Conjunto F: vertices ja processados
    std::vector<char> processed(vertexCount, 0);

    // Laco principal
    while (!queue.empty()) {

        // Pega o vértice s de menor custo da fila
        QueueEntry entry = queue.top();
        queue.pop();

        int s = entry.vertex;

        // Entrada desatualizada: o vertice ja foi processado ou ja entrou na fila de novo com custo menor
        if (processed[s] || entry.cost > result.cost[s]) {
            continue;
        }

        // s tem o menor custo da fila: seu caminho e definitivo
        processed[s] = 1;

        // Examina os vizinhos t de s
        for (const Edge& arc : graph.getNeighbors(s)) {

            int t = arc.to;

            if (processed[t]) {
                continue;
            }

            double newCost = extendPath(
                pathCost,
                result.cost[s],
                arc.weight
            );

            // Se melhorou, s vira predecessor de t e t herda o custo e o rotulo de s
            if (newCost < result.cost[t]) {
                result.cost[t] = newCost;
                result.predecessor[t] = s;
                result.label[t] = result.label[s];

                queue.push({newCost, insertionOrder++, t});
            }
        }
    }

    return result;
}

std::vector<int> IFT::segment(
    const Graph& graph,
    const std::vector<Seed>& seeds,
    PathCost pathCost
) const {
    return run(graph, seeds, pathCost).label;
}
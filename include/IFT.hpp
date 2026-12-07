#ifndef IFT_HPP
#define IFT_HPP

#include "Graph.hpp"

#include <vector>

// Pixel semente: de onde a propagação começa, junto com o rótulo da região
struct Seed {
    int vertex;
    int label;
};

// Função de custo do caminho (f no artigo)
enum class PathCost {
    Max,  // f_max: o custo é o maior peso de aresta do caminho
    Sum   // f_sum: o custo é a soma dos pesos das arestas do caminho
};

// Resultado da IFT: um valor para cada pixel
struct IFTResult {
    // P: pixel anterior no caminho ótimo (-1 se o pixel é raiz)
    std::vector<int> predecessor;

    // C: custo do caminho ótimo até o pixel
    std::vector<double> cost;

    // L: rótulo da raiz da árvore do pixel (é o mapa da segmentação).
    // Fica -1 se nenhuma semente chega até o pixel.
    std::vector<int> label;
};

class IFT {
public:
    // Roda a IFT e devolve os mapas P, C e L
    IFTResult run(
        const Graph& graph,
        const std::vector<Seed>& seeds,
        PathCost pathCost = PathCost::Max
    ) const;

    // Mesmo formato dos outros métodos: devolve só os rótulos
    std::vector<int> segment(
        const Graph& graph,
        const std::vector<Seed>& seeds,
        PathCost pathCost = PathCost::Max
    ) const;
};

#endif
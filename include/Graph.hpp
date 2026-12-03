#ifndef GRAPH_HPP
#define GRAPH_HPP

#include "Image.hpp"
#include "Edge.hpp"

#include <vector>

// Tipo de vizinhanca do grafo
enum class Neighborhood {
    Four,
    Eight
};

class Graph {
private:
    int vertexCount;

    int width;
    int height;

    Neighborhood neighborhood;

    std::vector<Edge> edges;
    std::vector<std::vector<Edge>> adjacencyList;

    // Constroi as arestas do grafo
    void buildGraph(const Image& image);

    // Adiciona uma aresta nas duas estruturas
    void addEdge(int from, int to, double weight);

    // Calcula a diferenca entre dois pixels
    double calculateWeight(
        const Image& image,
        int x1, int y1,
        int x2, int y2
    ) const;

public:
    // Construtor: por padrao, utiliza vizinhanca de 4
    explicit Graph(
        const Image& image,
        Neighborhood neighborhood = Neighborhood::Four
    );

    // Retorna a quantidade de vertices
    int getVertexCount() const;

    // Retorna a quantidade de arestas
    int getEdgeCount() const;

    // Retorna a largura e altura da imagem
    int getWidth() const;
    int getHeight() const;

    // Retorna todas as arestas
    const std::vector<Edge>& getEdges() const;

    // Retorna os vizinhos de um vertice
    const std::vector<Edge>& getNeighbors(int vertex) const;
};

#endif
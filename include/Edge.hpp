#ifndef EDGE_HPP
#define EDGE_HPP

struct Edge {
    int from;       // Índice do pixel de origem
    int to;         // Índice do pixel de destino
    double weight;  // Peso da aresta (diferença entre os pixels)

    Edge(int from, int to, double weight)
        : from(from), to(to), weight(weight) {}
};

#endif
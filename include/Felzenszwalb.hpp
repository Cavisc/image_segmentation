#ifndef FELZENSZWALB_HPP
#define FELZENSZWALB_HPP

#include "Graph.hpp"

#include <vector>

class Felzenszwalb {
public:
    // Executa a segmentacao e retorna o rotulo de cada pixel
    std::vector<int> segment(
        const Graph& graph,
        double k,
        int minSize
    ) const;
};

#endif
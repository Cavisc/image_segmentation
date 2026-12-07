#ifndef SEGMENTATION_UTILS_HPP
#define SEGMENTATION_UTILS_HPP

#include "Image.hpp"
#include "Graph.hpp"

#include <vector>

class SegmentationUtils {
public:
    static Image colorizeLabels(
        const std::vector<int>& labels,
        int width,
        int height
    );

    static Image drawBoundaries(
        const Image& original,
        const std::vector<int>& labels,
        Neighborhood neighborhood = Neighborhood::Four
    );

    // Visualiza um mapa de saliencia como imagem, usando a grade
    // de Khalimsky (Cousty et al., Fig. 5e-f). A imagem tem
    // (2W - 1) x (2H - 1) pixels:
    //  - (2x, 2y): pixel original, valor 0;
    //  - (2x + 1, 2y) e (2x, 2y + 1): arestas horizontais e verticais,
    //    com o valor da saliencia;
    //  - (2x + 1, 2y + 1): cantos, com o maior valor dos lados vizinhos.
    // Arestas diagonais (vizinhanca de 8) nao tem posicao na grade e
    // nao aparecem, mas influenciam a saliencia das demais arestas.
    // Os valores sao normalizados pelo percentil 99 (acima dele,
    // saturam) e invertidos: fundo branco, contornos mais salientes
    // mais escuros.
    static Image saliencyToImage(
        const Graph& graph,
        const std::vector<double>& saliency
    );
};

#endif
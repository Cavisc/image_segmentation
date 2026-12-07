#include "Image.hpp"
#include "Graph.hpp"
#include "Felzenszwalb.hpp"
#include "Cousty.hpp"
#include "SegmentationUtils.hpp"

#include <iostream>
#include <algorithm>
#include <vector>
#include <limits>
#include <string>

// Parametros dos experimentos
const double FELZENSZWALB_K = 300.0;
const int FELZENSZWALB_MIN_SIZE = 50;
const double COUSTY_LAMBDA = 20.0;
const Neighborhood NEIGHBORHOOD = Neighborhood::Eight;

// Analisa os pesos da AGM utilizando um limiar
void analyzeMST(const CoustyResult& result, double lambda) {

    int edgesBelowLambda = 0;
    double maxWeight = 0.0;
    double minWeight = std::numeric_limits<double>::max();

    for (const Edge& edge : result.mst) {

        minWeight = std::min(minWeight, edge.weight);
        maxWeight = std::max(maxWeight, edge.weight);

        if (edge.weight <= lambda) {
            edgesBelowLambda++;
        }
    }

    std::cout << "Menor peso da AGM: " << minWeight << '\n';
    std::cout << "Maior peso da AGM: " << maxWeight << '\n';

    std::cout << "Arestas com peso <= " << lambda << ": "
              << edgesBelowLambda << '\n';

    std::cout << "Arestas com peso > " << lambda << ": "
              << result.mst.size() - edgesBelowLambda << '\n';
}

// Executa Felzenszwalb e Cousty em uma imagem e salva os resultados.
//   name: nome do arquivo sem extensao (ex.: "frutas")
//   type: "colored" ou "grayscale"
void processImage(const std::string& name, const std::string& type) {

    const std::string inputPath = "../data/input/" + type + "/" + name + ".png";
    const std::string outputDir = "../data/output/" + type + "/";

    std::cout << "\n########## " << name << " (" << type << ") ##########\n";

    // 1. Carregar a imagem e construir o grafo.
    Image image(inputPath);
    Graph graph(image, NEIGHBORHOOD);

    std::cout << "Vertices: " << graph.getVertexCount() << '\n';
    std::cout << "Arestas: " << graph.getEdgeCount() << '\n';

    // 2. Felzenszwalb
    Felzenszwalb felzenszwalb;

    std::vector<int> labelsFelzenszwalb =
        felzenszwalb.segment(graph, FELZENSZWALB_K, FELZENSZWALB_MIN_SIZE);

    int segmentCountFelzenszwalb =
        *std::max_element(labelsFelzenszwalb.begin(), labelsFelzenszwalb.end()) + 1;

    SegmentationUtils::colorizeLabels(
        labelsFelzenszwalb, graph.getWidth(), graph.getHeight()
    ).save(outputDir + name + ".png");

    SegmentationUtils::drawBoundaries(
        image, labelsFelzenszwalb, NEIGHBORHOOD
    ).save(outputDir + name + "_boundaries.png");

    std::cout << "\n=== Felzenszwalb (k = " << FELZENSZWALB_K
              << ", minSize = " << FELZENSZWALB_MIN_SIZE << ") ===\n";
    std::cout << "Segmentos encontrados: " << segmentCountFelzenszwalb << '\n';

    // 3. Cousty: hierarquia (AGM + arvore de fusoes)
    Cousty cousty;

    CoustyResult hierarchy = cousty.buildHierarchy(graph);

    std::cout << "\n=== Cousty: analise da AGM ===\n";
    std::cout << "Arestas da AGM: " << hierarchy.mst.size()
              << " (esperado: " << graph.getVertexCount() - 1 << ")\n";
    std::cout << "Fusoes registradas: " << hierarchy.mergeHistory.size() << '\n';
    analyzeMST(hierarchy, COUSTY_LAMBDA);

    // 4. Cousty: corte da hierarquia no limiar lambda
    std::cout << "\n=== Cousty: segmentacao por limiar ===\n";

    std::vector<int> labelsCousty = cousty.segment(hierarchy, COUSTY_LAMBDA);

    SegmentationUtils::colorizeLabels(
        labelsCousty, graph.getWidth(), graph.getHeight()
    ).save(outputDir + "cousty_" + name + ".png");

    SegmentationUtils::drawBoundaries(
        image, labelsCousty, NEIGHBORHOOD
    ).save(outputDir + "cousty_" + name + "_boundaries.png");

    // 5. Cousty: mapa de saliencia (uma saliencia por aresta do grafo)
    std::vector<double> saliency = cousty.computeSaliency(graph, hierarchy);

    SegmentationUtils::saliencyToImage(graph, saliency)
        .save(outputDir + "cousty_" + name + "_saliency.png");

    std::cout << "Resultados salvos em data/output/" << type << "/\n";
}

// Uso: ./ImageSegmentation [nome1 nome2 ...]
// Sem argumentos, processa a imagem "frutas".
int main(int argc, char** argv) {

    std::vector<std::string> names;

    for (int i = 1; i < argc; i++) {
        names.emplace_back(argv[i]);
    }

    if (names.empty()) {
        names.emplace_back("frutas");
    }

    try {
        for (const std::string& name : names) {
            processImage(name, "colored");
            processImage(name, "grayscale");
        }

    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << '\n';
        return 1;
    }

    return 0;
}

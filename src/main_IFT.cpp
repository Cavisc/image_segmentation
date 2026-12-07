#include "Image.hpp"
#include "Graph.hpp"
#include "IFT.hpp"
#include "SeedGenerator.hpp"
#include "SegmentationUtils.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

// Parametros dos experimentos
const int NUM_SEEDS = 300;
const Neighborhood NEIGHBORHOOD = Neighborhood::Eight;

// Roda a IFT em um grafo com uma funcao de custo e salva os resultados.
//   costName: "max" ou "sum" (usado no nome dos arquivos)
void runIFT(
    const Image& image,
    const Graph& graph,
    const std::vector<Seed>& seeds,
    PathCost pathCost,
    const std::string& costName,
    const std::string& name,
    const std::string& type
) {
    const std::string outputDir = "../data/output/" + type + "/";

    // Executar a IFT: cada pixel recebe o rotulo da semente que o alcanca
    IFT ift;

    std::vector<int> labels = ift.segment(graph, seeds, pathCost);

    int segmentCount = *std::max_element(labels.begin(), labels.end()) + 1;

    SegmentationUtils::colorizeLabels(
        labels, graph.getWidth(), graph.getHeight()
    ).save(outputDir + "ift_" + name + "_" + costName + ".png");

    SegmentationUtils::drawBoundaries(
        image, labels, NEIGHBORHOOD
    ).save(outputDir + "ift_" + name + "_" + costName + "_boundaries.png");

    std::cout << "\n=== IFT (f_" << costName << ") ===\n";
    std::cout << "Segmentos encontrados: " << segmentCount << '\n';
}

// Executa a IFT em uma imagem, com as duas funcoes de custo.
//   name: nome do arquivo sem extensao (ex.: "frutas")
//   type: "colored" ou "grayscale"
void processImage(const std::string& name, const std::string& type) {

    const std::string inputPath = "../data/input/" + type + "/" + name + ".png";

    std::cout << "\n########## " << name << " (" << type << ") ##########\n";

    // 1. Carregar a imagem e construir o grafo.
    Image image(inputPath);
    Graph graph(image, NEIGHBORHOOD);

    std::cout << "Vertices: " << graph.getVertexCount() << '\n';
    std::cout << "Arestas: " << graph.getEdgeCount() << '\n';

    // 2. Gerar as sementes em grade.
    std::vector<Seed> seeds = generateGridSeeds(
        graph.getWidth(), graph.getHeight(), NUM_SEEDS
    );

    std::cout << "Sementes pedidas: " << NUM_SEEDS
              << ", geradas: " << seeds.size() << '\n';

    // 3. IFT com f_max e com f_sum.
    runIFT(image, graph, seeds, PathCost::Max, "max", name, type);
    runIFT(image, graph, seeds, PathCost::Sum, "sum", name, type);

    std::cout << "Resultados salvos em data/output/" << type << "/\n";
}

// Uso: ./IFTSegmentation [nome1 nome2 ...]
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
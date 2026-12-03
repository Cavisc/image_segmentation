#include "Image.hpp"
#include "Graph.hpp"
#include "Felzenszwalb.hpp"
#include "Cousty.hpp"
#include "SegmentationUtils.hpp"

#include <iostream>
#include <algorithm>
#include <vector>
#include <limits>

int main() {

    try {
        Image frutasColored("../data/input/colored/frutas.png");
        Image frutasGrayscale("../data/input/grayscale/frutas.png");
        Image paisagemColored("../data/input/colored/paisagem.png");
        Image paisagemGrayscale("../data/input/grayscale/paisagem.png");
        Image patoColored("../data/input/colored/pato.png");
        Image patoGrayscale("../data/input/grayscale/pato.png");
        Image solColored("../data/input/colored/sol.png");
        Image solGrayscale("../data/input/grayscale/sol.png");
        Image ursoColored("../data/input/colored/urso.png");
        Image ursoGrayscale("../data/input/grayscale/urso.png");
        Image vegetacaoColored("../data/input/colored/vegetacao.png");
        Image vegetacaoGrayscale("../data/input/grayscale/vegetacao.png");

        std::cout << "Imagens carregadas!" << std::endl;
        std::cout << "" << std::endl;

        // 2. Construir o grafo.
        Graph graphColored(frutasColored, Neighborhood::Eight);
        Graph graphGrayscale(frutasGrayscale, Neighborhood::Eight);

        // 3. Executar Felzenszwalb.
        Felzenszwalb algorithmColored;
        Felzenszwalb algorithmGrayscale;

        double k = 300.0;
        int minSize = 50;

        std::vector<int> labelsColored =
            algorithmColored.segment(graphColored, k, minSize);
        std::vector<int> labelsGrayscale =
            algorithmGrayscale.segment(graphGrayscale, k, minSize);

        // 4. Contar componentes encontradas.
        int segmentCountColored =
            *std::max_element(labelsColored.begin(), labelsColored.end()) + 1;
        int segmentCountGrayscale =
            *std::max_element(labelsGrayscale.begin(), labelsGrayscale.end()) + 1;

        // 5. Colorir os pixels de acordo com seus labels.
        Image segmentedImageColored = SegmentationUtils::colorizeLabels(
            labelsColored,
            graphColored.getWidth(),
            graphColored.getHeight()
        );
        Image segmentedImageGrayscale = SegmentationUtils::colorizeLabels(
            labelsGrayscale,
            graphGrayscale.getWidth(),
            graphGrayscale.getHeight()
        );

        // 6. Colorir os pixels de fronteira de acordo com seus labels.
        Image segmentedImageBoundariesColored = SegmentationUtils::drawBoundaries(
            frutasColored,
            labelsColored,
            Neighborhood::Eight
        );
        Image segmentedImageBoundariesGrayscale = SegmentationUtils::drawBoundaries(
            frutasGrayscale,
            labelsGrayscale,
            Neighborhood::Eight
        );

        // 7. Salvar resultado.
        segmentedImageColored.save("../data/output/colored/frutas.png");
        segmentedImageGrayscale.save("../data/output/grayscale/frutas.png");
        segmentedImageBoundariesColored.save("../data/output/colored/frutas_boundaries.png");
        segmentedImageBoundariesGrayscale.save("../data/output/grayscale/frutas_boundaries.png");

        std::cout << "=== Felzenszwalb Imagem Colorida ===\n";
        std::cout << "Vertices: " << graphColored.getVertexCount() << '\n';
        std::cout << "Arestas: " << graphColored.getEdgeCount() << '\n';
        std::cout << "Segmentos encontrados: " << segmentCountColored << '\n';
        std::cout << "Imagem salva em data/output/colored/frutas.png\n";
        std::cout << "" << std::endl;

        std::cout << "=== Felzenszwalb Imagem em Escala de Cinza ===\n";
        std::cout << "Vertices: " << graphGrayscale.getVertexCount() << '\n';
        std::cout << "Arestas: " << graphGrayscale.getEdgeCount() << '\n';
        std::cout << "Segmentos encontrados: " << segmentCountGrayscale << '\n';
        std::cout << "Imagem salva em data/output/grayscale/frutas.png\n";
        std::cout << "" << std::endl;

        Cousty coustyColored;
        Cousty coustyGrayscale;

        CoustyResult resultColored = coustyColored.buildHierarchy(graphColored);
        CoustyResult resultGrayscale = coustyGrayscale.buildHierarchy(graphGrayscale);

        // 1. Escolher o limiar
        double lambda = 20.0;

        std::cout << "\nLimiar utilizado: " << lambda << "\n";

        // 2. Analisar a AGM utilizando o mesmo limiar
        auto analyzeMST = [](const CoustyResult& result, double lambda) {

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
        };

        std::cout << "\n=== Analise AGM Colorida ===\n";
        analyzeMST(resultColored, lambda);

        std::cout << "" << std::endl;

        std::cout << "\n=== Analise AGM Escala de Cinza ===\n";
        analyzeMST(resultGrayscale, lambda);

        std::cout << "" << std::endl;

        // 3. Gerar os labels
        std::vector<int> labelsCoustyColored =
            coustyColored.segment(resultColored, lambda);

        std::vector<int> labelsCoustyGrayscale =
            coustyGrayscale.segment(resultGrayscale, lambda);

        // 4. Contar os segmentos
        int segmentCountCoustyColored =
            *std::max_element(labelsCoustyColored.begin(), labelsCoustyColored.end()) + 1;

        int segmentCountCoustyGrayscale =
            *std::max_element(labelsCoustyGrayscale.begin(), labelsCoustyGrayscale.end()) + 1;

        // 5. Colorir os segmentos
        Image segmentedImageCoustyColored = SegmentationUtils::colorizeLabels(
            labelsCoustyColored,
            graphColored.getWidth(),
            graphColored.getHeight()
        );

        Image segmentedImageCoustyGrayscale = SegmentationUtils::colorizeLabels(
            labelsCoustyGrayscale,
            graphGrayscale.getWidth(),
            graphGrayscale.getHeight()
        );

        // 6. Desenhar as fronteiras
        Image boundariesImageColored = SegmentationUtils::drawBoundaries(
            frutasColored,
            labelsCoustyColored,
            Neighborhood::Eight
        );

        Image boundariesImageGrayscale = SegmentationUtils::drawBoundaries(
            frutasGrayscale,
            labelsCoustyGrayscale,
            Neighborhood::Eight
        );

        // 7. Salvar resultados
        segmentedImageCoustyColored.save("../data/output/colored/cousty_frutas.png");
        boundariesImageColored.save("../data/output/colored/cousty_frutas_boundaries.png");
        segmentedImageCoustyGrayscale.save("../data/output/grayscale/cousty_frutas.png");
        boundariesImageGrayscale.save("../data/output/grayscale/cousty_frutas_boundaries.png");

        std::cout << "=== Cousty Imagem Colorida ===\n";
        std::cout << "Vertices: " << graphColored.getVertexCount() << '\n';
        std::cout << "Arestas do grafo: " << graphColored.getEdgeCount() << '\n';
        std::cout << "Arestas da AGM: " << resultColored.mst.size() << '\n';
        std::cout << "Fusoes registradas: " << resultColored.mergeHistory.size() << '\n';
        std::cout << "Quantidade esperada de arestas na AGM: " << graphColored.getVertexCount() - 1 << '\n';
        std::cout << "Quantidade esperada de fusoes: " << graphColored.getVertexCount() - 1 << '\n';
        std::cout << "" << std::endl;

        std::cout << "=== Cousty Imagem em Escala de Cinza ===\n";
        std::cout << "Vertices: " << graphGrayscale.getVertexCount() << '\n';
        std::cout << "Arestas do grafo: " << graphGrayscale.getEdgeCount() << '\n';
        std::cout << "Arestas da AGM: " << resultGrayscale.mst.size() << '\n';
        std::cout << "Fusoes registradas: " << resultGrayscale.mergeHistory.size() << '\n';
        std::cout << "Quantidade esperada de arestas na AGM: " << graphGrayscale.getVertexCount() - 1 << '\n';
        std::cout << "Quantidade esperada de fusoes: " << graphGrayscale.getVertexCount() - 1 << '\n';

    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
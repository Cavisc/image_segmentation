#include "Graph.hpp"

#include <cmath>
#include <stdexcept>

Graph::Graph(
    const Image& image,
    Neighborhood neighborhood
) : vertexCount(0), width(0), height(0),
    neighborhood(neighborhood) {

    if (image.isEmpty()) {
        throw std::invalid_argument(
            "Nao e possivel construir um grafo de uma imagem vazia."
        );
    }

    if (image.channels() != 1 && image.channels() != 3) {
        throw std::invalid_argument(
            "A imagem deve possuir 1 ou 3 canais."
        );
    }

    width = image.width();
    height = image.height();

    vertexCount = image.pixelCount();

    adjacencyList.resize(vertexCount);

    buildGraph(image);
}

void Graph::buildGraph(const Image& image) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {

            int current = y * width + x;

            // Vizinho a direita
            if (x + 1 < width) {
                int right = current + 1;

                double weight = calculateWeight(
                    image, x, y, x + 1, y
                );

                addEdge(current, right, weight);
            }

            // Vizinho abaixo
            if (y + 1 < height) {
                int bottom = current + width;

                double weight = calculateWeight(
                    image, x, y, x, y + 1
                );

                addEdge(current, bottom, weight);
            }

            // Conexoes diagonais: apenas para vizinhanca de 8
            if (neighborhood == Neighborhood::Eight &&
                y + 1 < height) {

                // Diagonal inferior direita
                if (x + 1 < width) {
                    int bottomRight = (y + 1) * width + (x + 1);

                    double weight = calculateWeight(
                        image, x, y, x + 1, y + 1
                    );

                    addEdge(current, bottomRight, weight);
                }

                // Diagonal inferior esquerda
                if (x - 1 >= 0) {
                    int bottomLeft = (y + 1) * width + (x - 1);

                    double weight = calculateWeight(
                        image, x, y, x - 1, y + 1
                    );

                    addEdge(current, bottomLeft, weight);
                }
            }
        }
    }
}

void Graph::addEdge(int from, int to, double weight) {
    if (from < 0 || from >= vertexCount ||
        to < 0 || to >= vertexCount) {
        throw std::out_of_range("Vertice invalido.");
    }

    if (from == to) {
        throw std::invalid_argument(
            "Uma aresta nao pode conectar um vertice a ele mesmo."
        );
    }

    if (!std::isfinite(weight) || weight < 0.0) {
        throw std::invalid_argument("Peso de aresta invalido.");
    }

    // Armazena a aresta uma unica vez
    edges.emplace_back(from, to, weight);

    // Registra a conexao nos dois sentidos
    adjacencyList[from].emplace_back(from, to, weight);
    adjacencyList[to].emplace_back(to, from, weight);
}

double Graph::calculateWeight(
    const Image& image,
    int x1, int y1,
    int x2, int y2
) const {

    // Imagem em escala de cinza
    if (image.isGrayscale()) {
        return std::abs(
            image.intensityAt(x1, y1) -
            image.intensityAt(x2, y2)
        );
    }

    // Imagem colorida (OpenCV utiliza BGR)
    cv::Vec3b p1 = image.colorAt(x1, y1);
    cv::Vec3b p2 = image.colorAt(x2, y2);

    double db = static_cast<double>(p1[0]) - p2[0];
    double dg = static_cast<double>(p1[1]) - p2[1];
    double dr = static_cast<double>(p1[2]) - p2[2];

    return std::sqrt(
        db * db +
        dg * dg +
        dr * dr
    );
}

int Graph::getVertexCount() const {
    return vertexCount;
}

int Graph::getEdgeCount() const {
    return static_cast<int>(edges.size());
}

int Graph::getWidth() const {
    return width;
}

int Graph::getHeight() const {
    return height;
}

const std::vector<Edge>& Graph::getEdges() const {
    return edges;
}

const std::vector<Edge>& Graph::getNeighbors(int vertex) const {
    if (vertex < 0 || vertex >= vertexCount) {
        throw std::out_of_range("Vertice invalido.");
    }

    return adjacencyList[vertex];
}
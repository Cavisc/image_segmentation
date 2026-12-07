#include "SeedGenerator.hpp"

#include <cmath>
#include <stdexcept>

std::vector<Seed> generateGridSeeds(
    int width,
    int height,
    int numSeeds
) {

    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("A imagem precisa ter tamanho positivo.");
    }

    if (numSeeds <= 0) {
        throw std::invalid_argument("O numero de sementes deve ser positivo.");
    }

    // Cada semente "manda" em uma célula quadrada de lado spacing.
    // Como a imagem tem width * height pixels, cada célula tem (width * height)/numSeeds pixels, e o lado é a raiz disso.
    double spacing = std::sqrt(
        static_cast<double>(width) * height / numSeeds
    );

    // Quantas colunas e linhas de células cabem na imagem.
    // Nunca menos que 1, e nunca mais que um por pixel.
    int columns = static_cast<int>(width / spacing + 0.5);
    int rows = static_cast<int>(height / spacing + 0.5);

    if (columns < 1) columns = 1;
    if (columns > width) columns = width;
    if (rows < 1) rows = 1;
    if (rows > height) rows = height;

    std::vector<Seed> seeds;
    seeds.reserve(static_cast<std::size_t>(columns) * rows);

    int label = 0;

    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {

            // A semente fica no centro da célula, longe da borda da imagem
            int x = (2 * column + 1) * width / (2 * columns);
            int y = (2 * row + 1) * height / (2 * rows);

            // Mesma numeração do grafo: linha por linha
            int vertex = y * width + x;

            seeds.push_back({vertex, label++});
        }
    }

    return seeds;
}
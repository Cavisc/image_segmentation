#include "SegmentationUtils.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_map>

Image SegmentationUtils::colorizeLabels(
    const std::vector<int>& labels,
    int width,
    int height
) {
    // 1. Validar as dimensoes da imagem.
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument(
            "As dimensoes da imagem devem ser positivas."
        );
    }

    // 2. Verificar se existe um label para cada pixel.
    if (labels.size() != static_cast<size_t>(width * height)) {
        throw std::invalid_argument(
            "A quantidade de labels nao corresponde aos pixels."
        );
    }

    // 3. Criar uma imagem HSV para armazenar as cores.
    cv::Mat hsv(height, width, CV_8UC3);

    // 4. Armazenar uma cor para cada label.
    std::unordered_map<int, cv::Vec3b> colorMap;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {

            // Converter coordenadas (x, y) para indice linear.
            int index = y * width + x;

            // Recuperar o label do pixel.
            int label = labels[index];

            if (label < 0) {
                throw std::invalid_argument(
                    "Os labels devem ser nao negativos."
                );
            }

            // Verificar se ja existe uma cor para esse label.
            if (colorMap.find(label) == colorMap.end()) {

                // Gerar uma tonalidade deterministica.
                double hue = std::fmod(label * 137.508, 180.0);

                colorMap[label] = cv::Vec3b(
                    static_cast<uchar>(hue),
                    200,
                    255
                );
            }

            // Aplicar a cor correspondente ao pixel.
            hsv.at<cv::Vec3b>(y, x) = colorMap[label];
        }
    }

    // 5. Converter HSV para BGR, formato utilizado pelo OpenCV.
    cv::Mat bgr;
    cv::cvtColor(hsv, bgr, cv::COLOR_HSV2BGR);

    // 6. Retornar uma nova imagem.
    return Image(bgr);
}

Image SegmentationUtils::drawBoundaries(
    const Image& original,
    const std::vector<int>& labels,
    Neighborhood neighborhood
) {
    // 1. Validar a imagem.
    if (original.isEmpty()) {
        throw std::invalid_argument(
            "A imagem original esta vazia."
        );
    }

    int width = original.width();
    int height = original.height();

    // 2. Verificar se existe um label para cada pixel.
    if (labels.size() != static_cast<size_t>(width * height)) {
        throw std::invalid_argument(
            "A quantidade de labels nao corresponde aos pixels."
        );
    }

    // 3. Copiar a imagem original em BGR, para que a fronteira
    //    seja desenhada em vermelho tambem em imagens em cinza.
    cv::Mat result;

    if (original.channels() == 1) {
        cv::cvtColor(original.matrix(), result, cv::COLOR_GRAY2BGR);
    } else {
        result = original.matrix().clone();
    }

    const int dx[] = {-1, 1, 0, 0, -1, 1, -1, 1};
    const int dy[] = {0, 0, -1, 1, -1, -1, 1, 1};

    // Define quantos vizinhos serão considerados.
    int neighborCount =
        (neighborhood == Neighborhood::Four) ? 4 : 8;

    // 4. Percorrer todos os pixels.
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {

            int currentIndex = y * width + x;
            int currentLabel = labels[currentIndex];

            if (currentLabel < 0) {
                throw std::invalid_argument(
                    "Os labels devem ser nao negativos."
                );
            }

            bool isBoundary = false;

             // 5. Verificar os vizinhos.
            for (int i = 0; i < neighborCount; i++) {

                int nx = x + dx[i];
                int ny = y + dy[i];

                // Ignorar vizinhos fora da imagem.
                if (nx < 0 || nx >= width ||
                    ny < 0 || ny >= height) {
                    continue;
                }

                int neighborIndex = ny * width + nx;
                int neighborLabel = labels[neighborIndex];

                if (neighborLabel < 0) {
                    throw std::invalid_argument(
                        "Os labels devem ser nao negativos."
                    );
                }

                // Labels diferentes indicam uma fronteira.
                if (currentLabel != neighborLabel) {
                    isBoundary = true;
                    break;
                }
            }

            // 6. Pintar a fronteira de vermelho.
            if (isBoundary) {
                result.at<cv::Vec3b>(y, x) = cv::Vec3b(0, 0, 255);
            }
        }
    }

    // 7. Retornar a imagem com as fronteiras.
    return Image(result);
}
Image SegmentationUtils::saliencyToImage(
    const Graph& graph,
    const std::vector<double>& saliency
) {
    const std::vector<Edge>& edges = graph.getEdges();

    if (saliency.size() != edges.size()) {
        throw std::invalid_argument(
            "O mapa de saliencia deve ter um valor por aresta."
        );
    }

    const int width = graph.getWidth();
    const int height = graph.getHeight();

    // 1. Grade de Khalimsky com os valores reais da saliencia.
    cv::Mat grid = cv::Mat::zeros(2 * height - 1, 2 * width - 1, CV_64F);

    // Saliencias das arestas que aparecem na grade (para a escala)
    std::vector<double> visible;
    visible.reserve(edges.size());

    for (size_t e = 0; e < edges.size(); e++) {

        int x1 = edges[e].from % width;
        int y1 = edges[e].from / width;
        int x2 = edges[e].to % width;
        int y2 = edges[e].to / width;

        // Apenas arestas horizontais e verticais tem um lado na grade.
        if (std::abs(x1 - x2) + std::abs(y1 - y2) != 1) {
            continue;
        }

        grid.at<double>(y1 + y2, x1 + x2) = saliency[e];
        visible.push_back(saliency[e]);
    }

    // 2. Cada canto recebe o maior valor dos lados que o contem.
    for (int gy = 1; gy < grid.rows; gy += 2) {
        for (int gx = 1; gx < grid.cols; gx += 2) {
            grid.at<double>(gy, gx) = std::max({
                grid.at<double>(gy - 1, gx),
                grid.at<double>(gy + 1, gx),
                grid.at<double>(gy, gx - 1),
                grid.at<double>(gy, gx + 1)
            });
        }
    }

    // 3. Normalizar para [0, 255] e inverter.
    //    A escala usa o percentil 99 das saliencias, e nao o maximo:
    //    poucas arestas muito salientes deixariam todos os outros
    //    contornos quase brancos. Valores acima do percentil saturam.
    double reference = 0.0;

    if (!visible.empty()) {
        auto nth = visible.begin() + static_cast<long>(0.99 * (visible.size() - 1));
        std::nth_element(visible.begin(), nth, visible.end());
        reference = *nth;

        if (reference <= 0.0) {
            reference = *std::max_element(visible.begin(), visible.end());
        }
    }

    cv::Mat result(grid.rows, grid.cols, CV_8UC1);

    double scale = reference > 0.0 ? 255.0 / reference : 0.0;

    for (int gy = 0; gy < grid.rows; gy++) {
        for (int gx = 0; gx < grid.cols; gx++) {
            double value = std::min(255.0, grid.at<double>(gy, gx) * scale);
            result.at<uchar>(gy, gx) =
                static_cast<uchar>(255.0 - std::round(value));
        }
    }

    return Image(result);
}

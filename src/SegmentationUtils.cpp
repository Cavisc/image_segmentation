#include "SegmentationUtils.hpp"

#include <opencv2/imgproc.hpp>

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

    // 3. Copiar a imagem original.
    cv::Mat result = original.matrix().clone();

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

                if (result.channels() == 1) {
                    result.at<uchar>(y, x) = 255;
                } else {
                    result.at<cv::Vec3b>(y, x) =
                        cv::Vec3b(0, 0, 255);
                }
            }
        }
    }

    // 7. Retornar a imagem com as fronteiras.
    return Image(result);
}
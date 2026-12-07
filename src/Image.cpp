#include "Image.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <stdexcept>

Image::Image() {}

Image::Image(const std::string& path) {
    load(path);
}

Image::Image(const cv::Mat& matrix) {
    data = matrix.clone();
}

void Image::load(const std::string& path) {
    // IMREAD_ANYCOLOR preserva o numero de canais do arquivo:
    // imagens em escala de cinza ficam com 1 canal (e o grafo usa
    // |I(u) - I(v)|); imagens coloridas ficam em BGR, sem alfa.
    // Com IMREAD_COLOR, as imagens em cinza eram convertidas para 3
    // canais iguais e o peso virava sqrt(3) * |I(u) - I(v)|.
    data = cv::imread(path, cv::IMREAD_ANYCOLOR);

    if (data.empty()) {
        throw std::runtime_error("Erro ao carregar imagem: " + path);
    }
}

void Image::save(const std::string& path) const {
    if (data.empty()) {
        throw std::runtime_error("Imagem vazia.");
    }

    cv::imwrite(path, data);
}

int Image::width() const {
    return data.cols;
}

int Image::height() const {
    return data.rows;
}

int Image::channels() const {
    return data.channels();
}

int Image::pixelCount() const {
    return data.rows * data.cols;
}

bool Image::isEmpty() const {
    return data.empty();
}

bool Image::isGrayscale() const {
    return data.channels() == 1;
}

cv::Vec3b Image::colorAt(int x, int y) const {
    if (data.empty() || data.channels() != 3 ||
        x < 0 || x >= width() ||
        y < 0 || y >= height()) {
        throw std::out_of_range("Pixel invalido.");
    }

    return data.at<cv::Vec3b>(y, x);
}

double Image::intensityAt(int x, int y) const {
    if (data.empty() ||
        x < 0 || x >= width() ||
        y < 0 || y >= height()) {
        throw std::out_of_range("Pixel invalido.");
    }

    if (isGrayscale()) {
        return data.at<uchar>(y, x);
    }

    cv::Vec3b pixel = data.at<cv::Vec3b>(y, x);

    return 0.114 * pixel[0] +
           0.587 * pixel[1] +
           0.299 * pixel[2];
}

Image Image::toGrayscale() const {
    cv::Mat gray;

    if (isGrayscale()) {
        return Image(data);
    }

    cv::cvtColor(data, gray, cv::COLOR_BGR2GRAY);

    return Image(gray);
}

const cv::Mat& Image::matrix() const {
    return data;
}
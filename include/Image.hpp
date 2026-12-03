#ifndef IMAGE_HPP
#define IMAGE_HPP

#include <opencv2/core.hpp>
#include <string>

class Image {
private:
    cv::Mat data;

public:
    // Construtores
    Image();
    explicit Image(const std::string& path);
    explicit Image(const cv::Mat& matrix);

    // Carregamento e armazenamento
    void load(const std::string& path);
    void save(const std::string& path) const;

    // Informações da imagem
    int width() const;
    int height() const;
    int channels() const;
    int pixelCount() const;

    bool isEmpty() const;
    bool isGrayscale() const;

    // Acesso aos pixels
    cv::Vec3b colorAt(int x, int y) const;
    double intensityAt(int x, int y) const;

    // Conversão
    Image toGrayscale() const;

    // Acesso à matriz original
    const cv::Mat& matrix() const;
};

#endif
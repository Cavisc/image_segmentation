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
};

#endif
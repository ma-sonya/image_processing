#include "Test.h"
#include "Image.h"

#include <cmath>
#include <cassert>
#include <algorithm>
#include <iostream>

void compareTwoImages(const std::string& imagePath_1, const std::string& imagePath_2) {
    Image image1(imagePath_1);
    Image image2(imagePath_2);

    assert(image1.width() == image2.width());
    assert(image1.height() == image2.height());

    auto pixDiff = [](const PixelRGB& p1, const PixelRGB& p2) {
        return std::max({std::abs(p1._r_channel - p2._r_channel), std::abs(p1._g_channel - p2._g_channel), std::abs(p1._b_channel - p2._b_channel)});
    };

    int maxDiff = 0;
    for (size_t x = 0; x < image1.width(); ++x) {
        for (size_t y = 0; y < image1.height(); ++y) {
            auto pix1 = image1.getPixel(x, y);
            auto pix2 = image2.getPixel(x, y);
            auto curDiff = pixDiff(pix1, pix2);
            maxDiff = std::max(curDiff, maxDiff);
        }
    }

    std::cout << "Max difference " << maxDiff << std::endl;
}

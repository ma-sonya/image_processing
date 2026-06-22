#pragma once

#include "Image.h"
#include "SimpleBarrier.hpp"
#include <memory>
#include <array>

namespace image_processing {

using Histogram = std::array<size_t, 256>;
using LookUpTable = std::array<std::uint8_t, 256>;
struct YcbcrPixels {
  std::unique_ptr<std::uint8_t[]> Y;
  std::unique_ptr<std::int16_t[]> Cb;
  std::unique_ptr<std::int16_t[]> Cr;
};
struct RegionOfInterest {
  std::size_t x, y, width, height;
};

void doHistogramEqualization(Image &image, RegionOfInterest roi);

} // namespace image_processing
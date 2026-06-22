#pragma once

#include "Image.h"
#include "ImageProcessing.h"
#include <iostream>
#include <stdexcept>
#include <sstream>
#include <cassert>
#include <thread>

namespace image_processing_helpers {

using namespace image_processing;

inline void AssertRoiInBounds(const Image &image, const image_processing::RegionOfInterest &roi) {
  if (!(roi.x >= 0 && roi.y >= 0 && roi.width >= 0 && roi.height >= 0 &&
        roi.x + roi.width <= image.width() &&
        roi.y + roi.height <= image.height())) {
    std::ostringstream oss;
    oss << "Invalid ROI: roi=(x=" << roi.x << ", y=" << roi.y
        << ", width=" << roi.width << ", height=" << roi.height
        << ") does not fit within image bounds (" << image.width() << "x"
        << image.height() << ").";

    throw std::logic_error(oss.str());
  }
}

inline LookUpTable ComputeLut(const Histogram &histogram,
                              std::size_t total_pixels) {
  LookUpTable lut{};
  size_t cumulativeSum = 0;
  for (int i = 0; i < 256; ++i) {
    cumulativeSum += histogram[i];

    // using Equalization formula
    lut[i] = (cumulativeSum * 255) / total_pixels;
  }

  return lut;
}

inline void MergeHistograms(const std::vector<Histogram> &localHistograms,
                            Histogram &out) {
  out.fill(0);
  for (const auto &h : localHistograms) {
    for (int i = 0; i < 256; ++i) {
      out[i] += h[i];
    }
  }
}

// Implemented in a way to avoid false sharing on hist[x]
inline void buildHistogram(const uint8_t *Y, std::size_t n, Histogram &hist) {
  std::array<size_t, 256> h0{}, h1{}, h2{}, h3{};

  std::size_t i = 0;
  for (; i + 4 <= n; i += 4) {
    ++h0[Y[i + 0]];
    ++h1[Y[i + 1]];
    ++h2[Y[i + 2]];
    ++h3[Y[i + 3]];
  }
  for (; i < n; ++i)
    ++h0[Y[i]];

  for (int j = 0; j < 256; ++j)
    hist[j] += h0[j] + h1[j] + h2[j] + h3[j];
}

inline std::size_t ThreadCountForRows(std::size_t rows) {
  unsigned hw = std::thread::hardware_concurrency();
  if (hw == 0) {
    hw = 1;
  }
  return std::min<std::size_t>(static_cast<std::size_t>(hw), rows);
}

// Splits [start, start + count) into near-equal row ranges across threads.
inline std::pair<std::size_t, std::size_t>
RowRangeForThread(std::size_t roiY, std::size_t roiHeight,
                  std::size_t numThreads, std::size_t threadIdx) {
  std::size_t rowsPerThread = roiHeight / numThreads;
  std::size_t start = roiY + threadIdx * rowsPerThread;
  std::size_t end = (threadIdx + 1 == numThreads) ? (roiY + roiHeight)
                                                  : (start + rowsPerThread);
  return {start, end};
}

inline bool RoiHasPixels(const Image &image, const RegionOfInterest &roi,
                         std::size_t total_pixels) {
  if (total_pixels != 0) {
    return true;
  }
  std::cerr << "Error: Provided ROI has no pixels.\n";
  return false;
}

YcbcrPixels &AcquireYcbcrPixels(std::size_t total_pixels);

void TransformFullWidthBlock(Image &image, std::size_t base,
                             std::size_t pixelCount, YcbcrPixels &ycbcr_pixels,
                             Histogram &hist);

void ReconstructFullWidthBlock(Image &image, std::size_t base,
                               std::size_t pixelCount,
                               const YcbcrPixels &ycbcr_pixels,
                               const LookUpTable &lut);

void TransformRoiRows(Image &image, const RegionOfInterest &roi,
                      std::size_t startY, std::size_t endY,
                      YcbcrPixels &ycbcr_pixels, Histogram &hist);

void ReconstructRoiRows(Image &image, const RegionOfInterest &roi,
                        std::size_t startY, std::size_t endY,
                        const YcbcrPixels &ycbcr_pixels,
                        const LookUpTable &lut);
} // namespace image_processing_helpers
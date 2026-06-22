#include "ImageProcessingHelpers.hpp"

#include "Timer.h"
#include "Avx2Helpers.hpp"

namespace image_processing_helpers{

YcbcrPixels &AcquireYcbcrPixels(std::size_t total_pixels) {
  static YcbcrPixels ycbcr_pixels;
  ycbcr_pixels.Y.reset(new std::uint8_t[total_pixels]);
  ycbcr_pixels.Cb.reset(new std::int16_t[total_pixels]);
  ycbcr_pixels.Cr.reset(new std::int16_t[total_pixels]);
  return ycbcr_pixels;
}

void TransformFullWidthBlock(Image &image, std::size_t base,
                             std::size_t pixelCount, YcbcrPixels &ycbcr_pixels,
                             Histogram &hist) {
  std::uint8_t *R = image.rPlane();
  std::uint8_t *G = image.gPlane();
  std::uint8_t *B = image.bPlane();

  ScopeTimer timer("First phase");
  avx2_helpers::transformOnly_avx2(R + base, G + base, B + base, ycbcr_pixels.Y.get() + base,
                     ycbcr_pixels.Cb.get() + base, ycbcr_pixels.Cr.get() + base,
                     pixelCount);
  buildHistogram(ycbcr_pixels.Y.get() + base, pixelCount, hist);
}

void ReconstructFullWidthBlock(Image &image, std::size_t base,
                               std::size_t pixelCount,
                               const YcbcrPixels &ycbcr_pixels,
                               const LookUpTable &lut) {
  std::uint8_t *R = image.rPlane();
  std::uint8_t *G = image.gPlane();
  std::uint8_t *B = image.bPlane();

  ScopeTimer timer("Second phase");
  avx2_helpers::applyLutAndReconstruct_avx2_OPTIMAL(ycbcr_pixels.Y.get() + base,
                                      ycbcr_pixels.Cb.get() + base,
                                      ycbcr_pixels.Cr.get() + base, R + base,
                                      G + base, B + base, pixelCount, lut);
}

void TransformRoiRows(Image &image, const RegionOfInterest &roi,
                      std::size_t startY, std::size_t endY,
                      YcbcrPixels &ycbcr_pixels, Histogram &hist) {
  std::uint8_t *R = image.rPlane();
  std::uint8_t *G = image.gPlane();
  std::uint8_t *B = image.bPlane();

  for (std::size_t y = startY; y < endY; ++y) {
    std::size_t imageBase = y * image.width() + roi.x;
    std::size_t roiBase = (y - roi.y) * roi.width;

    avx2_helpers::transformAndHistogram_avx2_OPTIMAL(
        R + imageBase, G + imageBase, B + imageBase,
        ycbcr_pixels.Y.get() + roiBase, ycbcr_pixels.Cb.get() + roiBase,
        ycbcr_pixels.Cr.get() + roiBase, roi.width, hist);
  }
}

void ReconstructRoiRows(Image &image, const RegionOfInterest &roi,
                        std::size_t startY, std::size_t endY,
                        const YcbcrPixels &ycbcr_pixels,
                        const LookUpTable &lut) {
  std::uint8_t *R = image.rPlane();
  std::uint8_t *G = image.gPlane();
  std::uint8_t *B = image.bPlane();

  for (std::size_t y = startY; y < endY; ++y) {
    std::size_t imageBase = y * image.width() + roi.x;
    std::size_t roiBase = (y - roi.y) * roi.width;

    avx2_helpers::applyLutAndReconstruct_avx2_OPTIMAL(
        ycbcr_pixels.Y.get() + roiBase, ycbcr_pixels.Cb.get() + roiBase,
        ycbcr_pixels.Cr.get() + roiBase, R + imageBase, G + imageBase,
        B + imageBase, roi.width, lut);
  }
}

} // namespace image_processing_helpers
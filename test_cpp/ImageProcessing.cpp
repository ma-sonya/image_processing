

#include "ImageProcessing.h"
#include "ImageProcessingHelpers.hpp"
#include "MultithreadHelpers.hpp"

#include <cassert>
#include <cmath>
#include <cstring>
#include <immintrin.h>
#include <sys/mman.h>
#include <thread>
#include <vector>

namespace image_processing {

using namespace image_processing_helpers;

namespace {

struct WorkerContext {
  Image &image;
  RegionOfInterest roi;
  std::size_t numThreads;
  bool isFullWidthRoi;
  YcbcrPixels &ycbcr_pixels;
  LookUpTable &lut;
  std::vector<Histogram> &localHistograms;
  SimpleBarrier &barrier;
  std::vector<std::exception_ptr> &threadExceptions;
  std::atomic<bool> &anyFailed;
};

void EqualizeThreadRows(WorkerContext &ctx, std::size_t threadIdx) {
  try {
    std::size_t startY, endY;
    std::tie(startY, endY) =
        RowRangeForThread(ctx.roi.y, ctx.roi.height, ctx.numThreads, threadIdx);

    Histogram &hist = ctx.localHistograms[threadIdx];
    hist.fill(0);

    if (ctx.isFullWidthRoi) {
      std::size_t base = (startY - ctx.roi.y) * ctx.image.width();
      std::size_t pixelCount = (endY - startY) * ctx.image.width();

      TransformFullWidthBlock(ctx.image, base, pixelCount, ctx.ycbcr_pixels,
                              hist);
      ctx.barrier.arriveAndWait();
      ReconstructFullWidthBlock(ctx.image, base, pixelCount, ctx.ycbcr_pixels,
                                ctx.lut);
      return;
    }

    TransformRoiRows(ctx.image, ctx.roi, startY, endY, ctx.ycbcr_pixels, hist);
    ctx.barrier.arriveAndWait();
    ReconstructRoiRows(ctx.image, ctx.roi, startY, endY, ctx.ycbcr_pixels,
                       ctx.lut);
  } catch (...) {
    ctx.threadExceptions[threadIdx] = std::current_exception();
    ctx.anyFailed.store(true, std::memory_order_release);
  }
}

} // namespace

void doHistogramEqualization(Image &image, RegionOfInterest roi) {
  AssertRoiInBounds(image, roi);

  const size_t total_pixels = roi.width * roi.height;
  if (!RoiHasPixels(image, roi, total_pixels)) {
    return;
  }

  YcbcrPixels &ycbcr_pixels = AcquireYcbcrPixels(total_pixels);

  const std::size_t numThreads = ThreadCountForRows(roi.height);
  const bool isFullWidthRoi = (roi.x == 0) && (roi.width == image.width());

  std::vector<Histogram> localHistograms(numThreads);
  std::vector<std::exception_ptr> threadExceptions(numThreads, nullptr);
  Histogram histogram{};
  LookUpTable lut{};
  std::atomic<bool> anyFailed{false};

  SimpleBarrier barrier(
      numThreads,
      [&]() {
        if (!anyFailed.load(std::memory_order_acquire)) {
          MergeHistograms(localHistograms, histogram);
          lut = ComputeLut(histogram, total_pixels);
        }
      },
      anyFailed);

  WorkerContext ctx{image,           roi,          numThreads,
                    isFullWidthRoi,  ycbcr_pixels, lut,
                    localHistograms, barrier,      threadExceptions,
                    anyFailed};

  std::vector<std::thread> threads = multithread_helpers::SpawnWorkers(
      numThreads,
      [&ctx](std::size_t threadIdx) { EqualizeThreadRows(ctx, threadIdx); });

  multithread_helpers::JoinAndRethrow(threads, threadExceptions);
}

} // namespace image_processing
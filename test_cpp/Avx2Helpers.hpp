#pragma once

#include "ImageProcessing.h"
#include <cstdint>
#include <cstring>
#include <immintrin.h>

namespace avx2_helpers {

inline __m128i load64_zext(const void *p) {
  __m128i v = _mm_setzero_si128();
  std::memcpy(&v, p, 8);
  return v;
}

inline void store64(void *p, __m128i v) { std::memcpy(p, &v, 8); }

inline __m128i load128(const void *p) {
  __m128i v;
  std::memcpy(&v, p, 16);
  return v;
}

inline __m256i load256(const void *p) {
  __m256i v;
  std::memcpy(&v, p, 32);
  return v;
}

void applyLutAndReconstruct_avx2_OPTIMAL(
    const uint8_t *Y, const int16_t *Cb, const int16_t *Cr, uint8_t *outR,
    uint8_t *outG, uint8_t *outB, std::size_t n,
    const image_processing::LookUpTable &lut);

void transformAndHistogram_avx2_OPTIMAL(const uint8_t *R, const uint8_t *G,
                                        const uint8_t *B, uint8_t *Y,
                                        int16_t *Cb, int16_t *Cr, std::size_t n,
                                        image_processing::Histogram &hist);

void transformOnly_avx2(const uint8_t *R, const uint8_t *G, const uint8_t *B,
                        uint8_t *Y, int16_t *Cb, int16_t *Cr, std::size_t n);

} // namespace avx2_helpers
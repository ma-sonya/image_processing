#include "Avx2Helpers.hpp"
#include "ImageProcessing.h"
#include <algorithm>
#include <cstdint>

namespace avx2_helpers {

void applyLutAndReconstruct_avx2_OPTIMAL(
    const uint8_t *Y, const int16_t *Cb, const int16_t *Cr, uint8_t *outR,
    uint8_t *outG, uint8_t *outB, std::size_t n,
    const image_processing::LookUpTable &lut) {
  std::size_t i = 0;
  for (; i + 8 <= n; i += 8) {
    std::int32_t newY[8];
    for (int j = 0; j < 8; ++j) {
      newY[j] = lut[Y[i + j]];
    }
    __m256i newY32 = load256(newY);

    __m128i cb16 = load128(Cb + i);
    __m128i cr16 = load128(Cr + i);
    __m256i cb32 = _mm256_cvtepi16_epi32(cb16);
    __m256i cr32 = _mm256_cvtepi16_epi32(cr16);

    const __m256i half = _mm256_set1_epi32(32768);

    auto term = [&](__m256i c, __m256i k) {
      return _mm256_srai_epi32(_mm256_add_epi32(_mm256_mullo_epi32(c, k), half),
                               16);
    };

    __m256i r32 =
        _mm256_add_epi32(newY32, term(cr32, _mm256_set1_epi32(91881)));
    __m256i g32 = _mm256_sub_epi32(
        newY32, _mm256_srai_epi32(
                    _mm256_add_epi32(
                        _mm256_add_epi32(
                            _mm256_mullo_epi32(cb32, _mm256_set1_epi32(22554)),
                            _mm256_mullo_epi32(cr32, _mm256_set1_epi32(46802))),
                        half),
                    16));
    __m256i b32 =
        _mm256_add_epi32(newY32, term(cb32, _mm256_set1_epi32(116130)));

    auto packClamp = [](__m256i v32) {
      __m128i v16 = _mm_packs_epi32(_mm256_castsi256_si128(v32),
                                    _mm256_extracti128_si256(v32, 1));
      return _mm_packus_epi16(v16, v16);
    };

    store64(outR + i, packClamp(r32));
    store64(outG + i, packClamp(g32));
    store64(outB + i, packClamp(b32));
  }

  for (; i < n; ++i) {
    int newY = lut[Y[i]];
    int cb = Cb[i], cr = Cr[i];
    outR[i] = static_cast<uint8_t>(
        std::min(255, std::max(0, newY + ((91881 * cr + 32768) >> 16))));
    outG[i] = static_cast<uint8_t>(std::min(
        255, std::max(0, newY - ((22554 * cb + 46802 * cr + 32768) >> 16))));
    outB[i] = static_cast<uint8_t>(
        std::min(255, std::max(0, newY + ((116130 * cb + 32768) >> 16))));
  }
}

void transformAndHistogram_avx2_OPTIMAL(const uint8_t *R, const uint8_t *G,
                                        const uint8_t *B, uint8_t *Y,
                                        int16_t *Cb, int16_t *Cr, std::size_t n,
                                        image_processing::Histogram &hist) {
  const __m256i half = _mm256_set1_epi32(32768);

  std::size_t i = 0;
  for (; i + 8 <= n; i += 8) {
    __m128i r8 = load64_zext(R + i);
    __m128i g8 = load64_zext(G + i);
    __m128i b8 = load64_zext(B + i);

    __m256i r32 = _mm256_cvtepu8_epi32(r8);
    __m256i g32 = _mm256_cvtepu8_epi32(g8);
    __m256i b32 = _mm256_cvtepu8_epi32(b8);

    auto fma3 = [&](int cr, int cg, int cb) {
      __m256i s =
          _mm256_add_epi32(_mm256_mullo_epi32(r32, _mm256_set1_epi32(cr)),
                           _mm256_mullo_epi32(g32, _mm256_set1_epi32(cg)));
      s = _mm256_add_epi32(s, _mm256_mullo_epi32(b32, _mm256_set1_epi32(cb)));
      s = _mm256_add_epi32(s, half);
      return _mm256_srai_epi32(s, 16);
    };

    __m256i y32 = fma3(19595, 38470, 7471);
    __m256i cb32 = fma3(-11059, -21710, 32768);
    __m256i cr32 = fma3(32768, -27440, -5329);

    __m128i y16 = _mm_packs_epi32(_mm256_castsi256_si128(y32),
                                  _mm256_extracti128_si256(y32, 1));
    __m128i y8 = _mm_packus_epi16(y16, y16);
    store64(Y + i, y8);

    __m128i cb16 = _mm_packs_epi32(_mm256_castsi256_si128(cb32),
                                   _mm256_extracti128_si256(cb32, 1));
    std::memcpy(Cb + i, &cb16, 16); // 8 x int16_t = 16 байт, прямий memcpy

    __m128i cr16 = _mm_packs_epi32(_mm256_castsi256_si128(cr32),
                                   _mm256_extracti128_si256(cr32, 1));
    std::memcpy(Cr + i, &cr16, 16);

    uint8_t tmp[8];
    std::memcpy(tmp, &y8, 8);
    for (int j = 0; j < 8; ++j) {
      ++hist[tmp[j]];
    }
  }

  for (; i < n; ++i) {
    int r = R[i], g = G[i], b = B[i];
    int yv = (19595 * r + 38470 * g + 7471 * b + 32768) >> 16;
    Y[i] = static_cast<uint8_t>(yv);
    Cb[i] = static_cast<int16_t>((-11059 * r - 21710 * g + 32768 * b + 32768) >>
                                 16);
    Cr[i] =
        static_cast<int16_t>((32768 * r - 27440 * g - 5329 * b + 32768) >> 16);
    ++hist[yv];
  }
}

void transformOnly_avx2(const uint8_t *R, const uint8_t *G, const uint8_t *B,
                        uint8_t *Y, int16_t *Cb, int16_t *Cr, std::size_t n) {
  const __m256i half = _mm256_set1_epi32(32768);
  std::size_t i = 0;
  for (; i + 8 <= n; i += 8) {
    __m128i r8 = load64_zext(R + i);
    __m128i g8 = load64_zext(G + i);
    __m128i b8 = load64_zext(B + i);
    __m256i r32 = _mm256_cvtepu8_epi32(r8);
    __m256i g32 = _mm256_cvtepu8_epi32(g8);
    __m256i b32 = _mm256_cvtepu8_epi32(b8);

    auto fma3 = [&](int cr, int cg, int cb) {
      __m256i s =
          _mm256_add_epi32(_mm256_mullo_epi32(r32, _mm256_set1_epi32(cr)),
                           _mm256_mullo_epi32(g32, _mm256_set1_epi32(cg)));
      s = _mm256_add_epi32(s, _mm256_mullo_epi32(b32, _mm256_set1_epi32(cb)));
      return _mm256_srai_epi32(_mm256_add_epi32(s, half), 16);
    };

    __m256i y32 = fma3(19595, 38470, 7471);
    __m256i cb32 = fma3(-11059, -21710, 32768);
    __m256i cr32 = fma3(32768, -27440, -5329);

    __m128i y8 =
        _mm_packus_epi16(_mm_packs_epi32(_mm256_castsi256_si128(y32),
                                         _mm256_extracti128_si256(y32, 1)),
                         _mm_setzero_si128());
    store64(Y + i, y8);

    __m128i cb16 = _mm_packs_epi32(_mm256_castsi256_si128(cb32),
                                   _mm256_extracti128_si256(cb32, 1));
    __m128i cr16 = _mm_packs_epi32(_mm256_castsi256_si128(cr32),
                                   _mm256_extracti128_si256(cr32, 1));
    std::memcpy(Cb + i, &cb16, 16);
    std::memcpy(Cr + i, &cr16, 16);
  }
  for (; i < n; ++i) {
    int r = R[i], g = G[i], b = B[i];
    Y[i] = (19595 * r + 38470 * g + 7471 * b + 32768) >> 16;
    Cb[i] = (-11059 * r - 21710 * g + 32768 * b + 32768) >> 16;
    Cr[i] = (32768 * r - 27440 * g - 5329 * b + 32768) >> 16;
  }
}

} // namespace avx2_helpers
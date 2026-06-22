  #pragma once

  #include <cstdint>
  #include <string>
  #include <vector>

  struct PixelRGB {
    std::uint8_t _r_channel = 0, _g_channel = 0, _b_channel = 0;
  };

  class Image {
  public:
    Image(const std::string &path); // Support only jpeg format with baseline
                                    // encoding and ppm p6 binary format
    Image(size_t width, size_t height)
        : _width(width), _height(height), _r(width * height, 0)
          , _g(width * height, 0)
          , _b(width * height, 0) {}
    PixelRGB getPixel(size_t x, size_t y) const {
      size_t idx = _width * y + x;
          return PixelRGB{_r[idx], _g[idx], _b[idx]};
    }
    void setPixel(size_t x, size_t y, PixelRGB value) {
        size_t idx = _width * y + x;
        _r[idx] = value._r_channel;
        _g[idx] = value._g_channel;
        _b[idx] = value._b_channel;
    }
    size_t width() const { return _width; }
    size_t height() const { return _height; }
    size_t area() const { return _width * _height; }

      std::uint8_t* rPlane() { return _r.data(); }
      std::uint8_t* gPlane() { return _g.data(); }
      std::uint8_t* bPlane() { return _b.data(); }
      const std::uint8_t* rPlane() const { return _r.data(); }
      const std::uint8_t* gPlane() const { return _g.data(); }
      const std::uint8_t* bPlane() const { return _b.data(); }

    void
    writeToFile(const std::string &path); // Support only ppm p6 binary format

  private:
    size_t _width = 0, _height = 0;
    std::vector<std::uint8_t> _r, _g, _b;
  };

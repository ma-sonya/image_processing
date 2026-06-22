#include "Image.h"
#include "jpeg_decoder.h"

#include <algorithm>
#include <fstream>
#include <iostream>

Image::Image(const std::string &path) {
  auto getFileExtension = [](const std::string &path) -> std::string {
    auto dotPos = path.rfind(".");
    std::string result =
        dotPos == std::string::npos ? "" : path.substr(dotPos + 1);
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
  };

  std::string extension = getFileExtension(path);

  if (extension == "jpg" || extension == "jpeg") {
    std::ifstream f(path, std::ios::binary);
    if (!f) {
      printf("Error opening the input file.\n");
      return;
    }
    f.seekg(0, std::ios::end);
    size_t size = f.tellg();
    f.seekg(0, std::ios::beg);

    std::vector<unsigned char> buf(size);
    f.read(reinterpret_cast<char *>(buf.data()), size);

    Jpeg::Decoder decoder(buf.data(), size);
    if (decoder.GetResult() != Jpeg::Decoder::OK) {
      printf("Error decoding the input file\n");
      return;
    }

    if (decoder.IsColor()) {
      _width = decoder.GetWidth();
      _height = decoder.GetHeight();
      _r.assign(area(), 0);
      _g.assign(area(), 0);
      _b.assign(area(), 0);

      const unsigned char *src = decoder.GetImage();
      for (size_t i = 0; i < area(); ++i) {
        _r[i] = src[i * 3 + 0];
        _g[i] = src[i * 3 + 1];
        _b[i] = src[i * 3 + 2];
      }
    }
  } else if (extension == "ppm") {
    std::ifstream file(path, std::ifstream::binary);
    if (!file.is_open()) {
      std::cerr << "Error opening the input file \"" << path << "\""
                << std::endl;
      return;
    }
    char buf[8]{};
    file.read(buf, 3);
    if (std::string(buf) == "P6\n") {
      std::fill(std::begin(buf), std::end(buf), 0);
      size_t w{}, h{};
      file >> w;
      file.ignore(1);
      file >> h;
      file.ignore(2);

      _width = w;
      _height = h;
      _r.assign(area(), 0);
      _g.assign(area(), 0);
      _b.assign(area(), 0);

      std::vector<unsigned char> row(_width * 3);
      for (size_t y = 0; y < height(); ++y) {
        file.read(reinterpret_cast<char *>(row.data()), row.size());
        size_t rowBase = y * _width;
        for (size_t x = 0; x < width(); ++x) {
          _r[rowBase + x] = row[x * 3 + 0];
          _g[rowBase + x] = row[x * 3 + 1];
          _b[rowBase + x] = row[x * 3 + 2];
        }
      }
    }
  }
}

void Image::writeToFile(const std::string &path) {
  std::ofstream file(path, std::ofstream::binary | std::ofstream::trunc);
  if (!file.is_open()) {
    std::cerr << "Error opening the output file \"" << path << "\""
              << std::endl;
    return;
  }

  file << "P6\n"
       << static_cast<int>(width()) << " " << static_cast<int>(height()) << "\n"
       << "255\n";

  std::vector<unsigned char> row(width() * 3);
  for (size_t y = 0; y < height(); ++y) {
    size_t rowBase = y * width();
    for (size_t x = 0; x < width(); ++x) {
      size_t idx = rowBase + x;
      row[x * 3 + 0] = _r[idx];
      row[x * 3 + 1] = _g[idx];
      row[x * 3 + 2] = _b[idx];
    }
    file.write(reinterpret_cast<const char *>(row.data()), row.size());
  }
}

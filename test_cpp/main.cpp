#include "ImageProcessing.h"
#include "Test.h"
#include "Timer.h"

#include <iostream>

using namespace image_processing;

int main(int argc, const char *argv[]) {
  if (argc < 3) {
    std::cout << "Too few arguments. Input and output images names are required"
              << std::endl;
    return EXIT_FAILURE;
  }

  try {

    ScopeTimer overallTimer("Overall time");
    auto image = Image(argv[1]);
    {
      ScopeTimer timer("Histogram equalization time");
      RegionOfInterest roi{0, 0, image.width(), image.height()};
      doHistogramEqualization(image, roi);
    }

    image.writeToFile(argv[2]);
  } catch (const std::exception &e) {
    std::cerr << "Error: " << e.what() << '\n';
    return EXIT_FAILURE;
  }

  if (argc > 3 && argc <= 4) {
    compareTwoImages(argv[2], argv[3]);
  }

  return EXIT_SUCCESS;
}

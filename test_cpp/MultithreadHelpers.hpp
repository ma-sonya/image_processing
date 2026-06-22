#pragma once

#include <exception>
#include <thread>
#include <vector>

namespace multithread_helpers{

template <typename Worker>
inline std::vector<std::thread> SpawnWorkers(std::size_t numThreads,
                                             Worker worker) {
  std::vector<std::thread> threads;
  threads.reserve(numThreads);
  for (std::size_t t = 0; t < numThreads; ++t) {
    threads.emplace_back(worker, t);
  }
  return threads;
}

inline void
JoinAndRethrow(std::vector<std::thread> &threads,
               const std::vector<std::exception_ptr> &threadExceptions) {
  for (auto &th : threads) {
    th.join();
  }
  for (const auto &eptr : threadExceptions) {
    if (eptr) {
      std::rethrow_exception(eptr);
    }
  }
}

} // namespace multithread_helpers
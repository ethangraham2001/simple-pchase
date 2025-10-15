#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

const uint64_t cacheLineSize = 64;

struct Node {
  Node* next;
  uintptr_t pad[7];
} __attribute__((aligned(cacheLineSize)));

// Returns a random permutation of the first `n-1` integers.
const std::vector<int> permutation(int n) {
  std::vector<int> out(n);
  std::iota(out.begin(), out.end(), 0);
  std::random_device rd;
  std::mt19937 gen(rd());
  std::shuffle(out.begin(), out.end(), gen);
  return out;
}

const Node* generatePointerChain(int n) {
  const auto perm = permutation(n);
  Node* nodes = (Node*)malloc(n * sizeof(Node));
  for (auto i = 0; i < n - 1; i++)
    nodes[perm[i]].next = &nodes[perm[i + 1]];
  nodes[perm[n - 1]].next = &nodes[perm[0]];
  return nodes;
}

void access(const Node* n, uint64_t numIters) {
  volatile uintptr_t sink;
  for (auto i = 0; i < numIters; i++)
    n = n->next;
  sink = (uintptr_t)n;
}

uint64_t bytesToNumNodes(uint64_t bytes) {
  if (bytes % cacheLineSize)
    throw std::invalid_argument("bytes should be a multiple of cache line size");
  return bytes / cacheLineSize;
}

uint64_t runExperiment(uint64_t numIters, uint64_t numNodes) {
  const Node* nodes = generatePointerChain(numNodes);

  access(nodes, numIters);  // Warmup the cache.

  const auto start = std::chrono::high_resolution_clock::now();
  access(nodes, numIters);
  const auto end = std::chrono::high_resolution_clock::now();
  const auto dur = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

  free((void*)nodes);
  return dur.count();
}

const std::vector<std::pair<uint64_t, uint64_t>> runBenchmarks(uint64_t startBytes, uint64_t multiplier,
                                                               uint64_t numExperiments, uint64_t numIters) {
  std::vector<std::pair<uint64_t, uint64_t>> out;
  uint64_t numBytes = startBytes;
  for (int i = 0; i < numExperiments; i++) {
    uint64_t numNodes = bytesToNumNodes(numBytes);
    const auto nanos = runExperiment(numIters, numNodes);
    const auto nanosPerChase = nanos / numIters;

    out.push_back({numBytes, nanosPerChase});
    numBytes *= multiplier;
  }
  return out;
}

template <typename T>
void dispVec(const std::vector<T>& vec) {
  std::cout << "[ ";
  for (const auto& v : vec)
    std::cout << v << ", ";
  std::cout << "]\n";
}

void dispResult(const std::vector<std::pair<uint64_t, uint64_t>>& res) {
  std::cout << std::left << std::setw(15) << "Bytes" << std::setw(15) << "ns per chase" << "\n";
  std::cout << std::string(30, '-') << "\n";
  for (const auto& [bytes, time] : res) {
    std::cout << std::setw(15) << bytes << std::setw(15) << time << "\n";
  }
}

int main() {
  std::vector<std::pair<uint64_t, uint64_t>> result = runBenchmarks(131'072, 2, 15,1e6);
  dispResult(result);
}

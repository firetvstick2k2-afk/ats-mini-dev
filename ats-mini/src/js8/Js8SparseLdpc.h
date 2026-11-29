#pragma once

#include <stddef.h>
#include <stdint.h>

// Generic sparse binary LDPC decoder. It contains no JS8 parity matrix or
// protocol-derived lookup table; the caller must supply a legally sourced graph.
class Js8SparseLdpc {
public:
  static constexpr size_t kMaxVariables = 174;
  static constexpr size_t kMaxChecks = 87;
  static constexpr size_t kMaxEdges = 1024;

  struct Graph {
    const uint16_t* checkOffsets = nullptr; // checkCount + 1 entries
    const uint16_t* variableNodes = nullptr; // edgeCount entries
    uint16_t variableCount = 0;
    uint16_t checkCount = 0;
    uint16_t edgeCount = 0;
  };

  struct Workspace {
    float variableToCheck[kMaxEdges]{};
    float checkToVariable[kMaxEdges]{};
    uint16_t variableOffsets[kMaxVariables + 1]{};
    uint16_t variableEdges[kMaxEdges]{};
    uint8_t hardBits[kMaxVariables]{};
  };

  struct Result {
    bool validGraph = false;
    bool converged = false;
    uint8_t iterations = 0;
    uint16_t unsatisfiedChecks = 0;
  };

  // Input LLR convention: positive favors zero, negative favors one.
  static bool decode(const Graph& graph, const float* channelLlr,
                     uint8_t maxIterations, Workspace& workspace,
                     uint8_t* decodedBits, Result& result,
                     float normalization = 0.80f);
};

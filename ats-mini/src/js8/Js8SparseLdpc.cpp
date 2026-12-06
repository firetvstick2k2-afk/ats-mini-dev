#include "Js8BuildConfig.h"

#if ATS_ENABLE_JS8_NORMAL
#include "Js8SparseLdpc.h"

#include <math.h>
#include <string.h>

namespace {
bool validateGraph(const Js8SparseLdpc::Graph& graph) {
  if (!graph.checkOffsets || !graph.variableNodes ||
      !graph.variableCount || graph.variableCount > Js8SparseLdpc::kMaxVariables ||
      !graph.checkCount || graph.checkCount > Js8SparseLdpc::kMaxChecks ||
      !graph.edgeCount || graph.edgeCount > Js8SparseLdpc::kMaxEdges ||
      graph.checkOffsets[0] != 0 ||
      graph.checkOffsets[graph.checkCount] != graph.edgeCount) return false;
  for (uint16_t check = 0; check < graph.checkCount; ++check) {
    const uint16_t first = graph.checkOffsets[check];
    const uint16_t last = graph.checkOffsets[check + 1];
    if (last < first || last > graph.edgeCount || last - first < 2) return false;
  }
  for (uint16_t edge = 0; edge < graph.edgeCount; ++edge)
    if (graph.variableNodes[edge] >= graph.variableCount) return false;
  return true;
}

uint16_t countUnsatisfied(const Js8SparseLdpc::Graph& graph,
                          const uint8_t* bits) {
  uint16_t failures = 0;
  for (uint16_t check = 0; check < graph.checkCount; ++check) {
    uint8_t parity = 0;
    for (uint16_t edge = graph.checkOffsets[check];
         edge < graph.checkOffsets[check + 1]; ++edge)
      parity ^= bits[graph.variableNodes[edge]];
    if (parity) ++failures;
  }
  return failures;
}
}

bool Js8SparseLdpc::decode(const Graph& graph, const float* channelLlr,
                           uint8_t maxIterations, Workspace& workspace,
                           uint8_t* decodedBits, Result& result,
                           float normalization) {
  result = Result{};
  if (!channelLlr || !decodedBits || !maxIterations ||
      !isfinite(normalization) || normalization <= 0.0f ||
      normalization > 1.0f || !validateGraph(graph)) return false;

  memset(workspace.variableOffsets, 0, sizeof(workspace.variableOffsets));
  for (uint16_t edge = 0; edge < graph.edgeCount; ++edge)
    ++workspace.variableOffsets[graph.variableNodes[edge] + 1];
  for (uint16_t variable = 0; variable < graph.variableCount; ++variable)
    workspace.variableOffsets[variable + 1] += workspace.variableOffsets[variable];

  uint16_t cursor[kMaxVariables]{};
  for (uint16_t variable = 0; variable < graph.variableCount; ++variable)
    cursor[variable] = workspace.variableOffsets[variable];
  for (uint16_t edge = 0; edge < graph.edgeCount; ++edge) {
    const uint16_t variable = graph.variableNodes[edge];
    workspace.variableEdges[cursor[variable]++] = edge;
    workspace.variableToCheck[edge] = channelLlr[variable];
    workspace.checkToVariable[edge] = 0.0f;
  }

  result.validGraph = true;
  for (uint8_t iteration = 0; iteration < maxIterations; ++iteration) {
    // Check-node update: normalized min-sum, with sign and two smallest magnitudes.
    for (uint16_t check = 0; check < graph.checkCount; ++check) {
      const uint16_t first = graph.checkOffsets[check];
      const uint16_t last = graph.checkOffsets[check + 1];
      float min1 = INFINITY, min2 = INFINITY;
      uint16_t minEdge = first;
      int signProduct = 1;
      for (uint16_t edge = first; edge < last; ++edge) {
        const float value = workspace.variableToCheck[edge];
        const float magnitude = fabsf(value);
        if (value < 0.0f) signProduct = -signProduct;
        if (magnitude < min1) {
          min2 = min1;
          min1 = magnitude;
          minEdge = edge;
        } else if (magnitude < min2) {
          min2 = magnitude;
        }
      }
      for (uint16_t edge = first; edge < last; ++edge) {
        const float magnitude = (edge == minEdge ? min2 : min1) * normalization;
        const int outgoingSign = signProduct *
            (workspace.variableToCheck[edge] < 0.0f ? -1 : 1);
        workspace.checkToVariable[edge] = outgoingSign * magnitude;
      }
    }

    // Variable-node update and hard decision.
    for (uint16_t variable = 0; variable < graph.variableCount; ++variable) {
      float posterior = channelLlr[variable];
      for (uint16_t pos = workspace.variableOffsets[variable];
           pos < workspace.variableOffsets[variable + 1]; ++pos)
        posterior += workspace.checkToVariable[workspace.variableEdges[pos]];
      workspace.hardBits[variable] = posterior < 0.0f ? 1 : 0;
      for (uint16_t pos = workspace.variableOffsets[variable];
           pos < workspace.variableOffsets[variable + 1]; ++pos) {
        const uint16_t edge = workspace.variableEdges[pos];
        workspace.variableToCheck[edge] =
            posterior - workspace.checkToVariable[edge];
      }
    }

    result.iterations = static_cast<uint8_t>(iteration + 1);
    result.unsatisfiedChecks = countUnsatisfied(graph, workspace.hardBits);
    if (result.unsatisfiedChecks == 0) {
      result.converged = true;
      break;
    }
  }
  memcpy(decodedBits, workspace.hardBits, graph.variableCount);
  return true;
}

#endif // ATS_ENABLE_JS8_NORMAL

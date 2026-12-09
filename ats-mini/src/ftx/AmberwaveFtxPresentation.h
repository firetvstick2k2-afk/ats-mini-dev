#pragma once

#include <Arduino.h>
#include <string.h>

#include "FtxDecoderService.h"

// Presentation-only snapshot for the isolated Amberwave FT8 UI.
// This adapter never owns or changes decoder state; it copies published data
// from the selected FtxDecoderService on the main/UI task.
class AmberwaveFtxPresentation {
public:
  static constexpr uint16_t kWaterfallRows = 96;
  static constexpr uint16_t kWaterfallBins = 160;
  static constexpr size_t kMessageCapacity = FtxDecoderService::kResultCapacity;

  struct Message {
    char text[FTX_MAX_MESSAGE_LENGTH + 1]{};
    float audioFrequencyHz = 0.0f;
    float snrDb = -30.0f;
    uint16_t syncScore = 0;
    int ldpcErrors = 0;
    time_t slotUtc = 0;
    float slotOffsetSeconds = 0.0f;
    bool utcValid = false;
  };

  struct Snapshot {
    Message messages[kMessageCapacity]{};
    size_t messageCount = 0;
    char qthLocator[7] = "JO31TV";
    uint8_t waterfall[kWaterfallRows * kWaterfallBins]{};
    uint16_t waterfallRows = 0;
    uint16_t waterfallBins = 0;
    uint16_t audioLevel = 0;
    uint32_t completedSlots = 0;
    uint32_t decodedSlots = 0;
    uint32_t receivedBlocks = 0;
    uint32_t droppedBlocks = 0;
    uint32_t symbolsCollected = 0;
    uint32_t symbolsMaximum = 0;
    bool collecting = false;
    bool decoding = false;
  };

  // Call from the UI/main task only. The service protects published messages
  // with its result mutex; waterfall access is copied through its public API.
  bool capture(FtxDecoderService& service, Snapshot& out) {
    memset(&out, 0, sizeof(out));
    FtxDecodedMessage decoded[kMessageCapacity]{};
    out.messageCount = service.copyResults(decoded, kMessageCapacity);
    for (size_t i = 0; i < out.messageCount; ++i) {
      Message& target = out.messages[i];
      strncpy(target.text, decoded[i].text, sizeof(target.text) - 1);
      target.audioFrequencyHz = decoded[i].audioFrequencyHz;
      target.snrDb = decoded[i].snrDb;
      target.syncScore = decoded[i].syncScore;
      target.ldpcErrors = decoded[i].ldpcErrors;
      target.slotUtc = decoded[i].slotUtc;
      target.slotOffsetSeconds = decoded[i].slotOffsetSeconds;
      target.utcValid = decoded[i].utcValid;
    }

    service.copyWaterfall(out.waterfall, kWaterfallRows, kWaterfallBins,
                          out.waterfallRows, out.waterfallBins);
    out.audioLevel = service.audioLevel();
    out.completedSlots = service.completedSlots();
    out.decodedSlots = service.decodedSlots();
    out.receivedBlocks = service.receivedBlocks();
    out.droppedBlocks = service.droppedBlocks();
    out.symbolsCollected = service.decoderBlocks();
    out.symbolsMaximum = service.decoderMaxBlocks();
    out.collecting = service.decoderCollecting();
    out.decoding = service.active() && out.collecting;
    return service.active();
  }
};

#pragma once
#include <Arduino.h>
#include <freertos/semphr.h>

class BandOpeningService {
public:
  enum class Status : uint8_t { Unknown = 0, Poor, Fair, Good };
  static constexpr uint8_t kBandsPerPage = 2;
  static constexpr uint8_t kBandCount = 29;
  static constexpr uint8_t kPageCount = (kBandCount + kBandsPerPage - 1) / kBandsPerPage;
  struct Band {
    const char* name;
    const char* type;
    uint32_t minimumKHz;
    uint32_t maximumKHz;
    uint16_t bandMeters; // zero means no directly comparable Map For HAM band value
  };
  struct Row {
    Status day = Status::Unknown;
    Status night = Status::Unknown;
  };
  struct Snapshot {
    Row rows[kBandCount]{};
    uint32_t updatedAtMs = 0;
    char sourceUpdated[32] = {};
    bool valid = false;
    bool stale = true;
    bool fetching = false;
    bool waitingForWifi = true;
    bool fetchFailed = false;
    uint32_t vhf2mUpdatedAtMs = 0;
    uint32_t vhf70cmUpdatedAtMs = 0;
    uint32_t wsprUpdatedAtMs = 0;
  };
  bool begin();
  void stop();
  void update(bool wifiConnected);
  void requestRefresh();
  Snapshot snapshot() const;
  static const Band& band(uint8_t index);
  static const char* statusText(Status status);
private:
  static void taskEntry(void* context);
  void taskLoop();
  bool fetchConditions(Snapshot& result);
  bool fetchVhfConditions(Snapshot& result);
  bool fetchWsprConditions(Snapshot& result);
  void publish(const Snapshot& value);
  volatile bool wifiConnected_ = false;
  volatile bool refreshRequested_ = false;
  uint32_t lastAttemptMs_ = 0;
  uint32_t lastVhfAttemptMs_ = 0;
  uint32_t lastWsprAttemptMs_ = 0;
  TaskHandle_t taskHandle_ = nullptr;
  SemaphoreHandle_t workerStopped_ = nullptr;
  volatile bool stopRequested_ = false;
  mutable portMUX_TYPE snapshotMux_ = portMUX_INITIALIZER_UNLOCKED;
  Snapshot snapshot_{};
};

extern BandOpeningService bandOpeningService;

void bandOpeningUiOpen();
void bandOpeningUiExit();
void bandOpeningUiRotate(int16_t delta);
void bandOpeningUiClick();
extern uint8_t bandOpeningPage;

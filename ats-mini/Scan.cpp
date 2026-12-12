#include "Common.h"
#include "Utils.h"
#include "Menu.h"

// Web diagnostics log is implemented in Network.cpp.
void webDiagLog(const char *event);

// Tuning delays after rx.setFrequency()
#define TUNE_DELAY_DEFAULT 30
#define TUNE_DELAY_FM      60
#define TUNE_DELAY_AM_SSB  80

#define SCAN_POLL_TIME    10 // Tuning status polling interval (msecs)
#define SCAN_POINTS      256 // Number of frequencies to scan

#define SCAN_OFF    0   // Scanner off, no data
#define SCAN_RUN    1   // Scanner running
#define SCAN_DONE   2   // Scanner done, valid data in scanData[]

struct ScanPoint
{
  uint8_t rssi;
  uint8_t snr;
};

static ScanPoint *scanData = nullptr;

static uint32_t scanTime = millis();
static uint32_t scanTuneWaitStart = 0;
static uint8_t  scanStatus = SCAN_OFF;

static uint16_t scanStartFreq;
static uint16_t scanEndFreq;
static uint16_t scanStep;
static uint16_t scanCount;
static uint8_t  scanMinRSSI;
static uint8_t  scanMaxRSSI;
static uint8_t  scanMinSNR;
static uint8_t  scanMaxSNR;

static inline uint8_t min(uint8_t a, uint8_t b) { return(a<b? a:b); }
static inline uint8_t max(uint8_t a, uint8_t b) { return(a>b? a:b); }

// Read the latest completed sweep for the local web spectrum.
bool scanGetPoint(uint16_t index, uint16_t *freq, uint8_t *rssi, uint8_t *snr)
{
  if(scanStatus != SCAN_DONE || index >= scanCount || !scanData) return false;
  if(freq) *freq = scanStartFreq + scanStep * index;
  if(rssi) *rssi = scanData[index].rssi;
  if(snr) *snr = scanData[index].snr;
  return true;
}

uint16_t scanGetCount() { return scanStatus == SCAN_DONE ? scanCount : 0; }

float scanGetRSSI(uint16_t freq)
{
  // Input frequency must be in range of existing data
  if((scanStatus!=SCAN_DONE) || (freq<scanStartFreq) || (freq>=scanStartFreq+scanStep*scanCount))
    return(0.0);

  uint8_t result = scanData[(freq - scanStartFreq) / scanStep].rssi;
  return((result - scanMinRSSI) / (float)(scanMaxRSSI - scanMinRSSI + 1));
}

float scanGetSNR(uint16_t freq)
{
  // Input frequency must be in range of existing data
  if((scanStatus!=SCAN_DONE) || (freq<scanStartFreq) || (freq>=scanStartFreq+scanStep*scanCount))
    return(0.0);

  uint8_t result = scanData[(freq - scanStartFreq) / scanStep].snr;
  return((result - scanMinSNR) / (float)(scanMaxSNR - scanMinSNR + 1));
}

static void scanInitRange(uint16_t startFreq, uint16_t endFreq, uint16_t step)
{
  scanStep    = step;
  scanCount   = 0;
  scanMinRSSI = 255;
  scanMaxRSSI = 0;
  scanMinSNR  = 255;
  scanMaxSNR  = 0;
  scanStatus  = SCAN_RUN;
  scanTime    = millis();
  scanTuneWaitStart = millis();
  scanStartFreq = startFreq;
  scanEndFreq = endFreq;
  // Keep the requested start frequency exact and clear the retained sample buffer.
  memset(scanData, 0, SCAN_POINTS * sizeof(*scanData));
}

static bool scanTickTime()
{
  // Scan must be on
  if((scanStatus!=SCAN_RUN) || (scanCount>=SCAN_POINTS)) return(false);

  // Check abort requests on every polling pass, including while the receiver
  // is still tuning. This keeps encoder/button/BLE/serial abort latency short.
  if(consumeAbortPending())
  {
    scanStatus = SCAN_DONE;
    return(false);
  }

  // Wait for the right time
  if(millis() - scanTime < SCAN_POLL_TIME) return(true);

  // This is our current frequency to scan
  uint16_t freq = scanStartFreq + scanStep * scanCount;

  // Clear the previous tune-complete flag BEFORE issuing a new tune.
  // Polling with INTACK=0 below can then detect this frequency's own event.
  if(rx.getCurrentFrequency() != freq)
  {
    rx.getStatus(1, 0);
    rx.setFrequency(freq); // Implies tuning delay
    scanTuneWaitStart = millis();
    scanTime = millis() - SCAN_POLL_TIME;
    return(true);
  }

  // Read status without acknowledging it, so the completion flag remains
  // visible for this check. The stale flag was cleared before setFrequency().
  rx.getStatus(0, 0);
  if(!rx.getTuneCompleteTriggered() &&
     millis() - scanTuneWaitStart < 350)
  {
    scanTime = millis();
    return(true);
  }

  // Measure RSSI/SNR values
  // Use the explicit INTACK overload for AM/SSB as well as FM.
  // INTACK=0 preserves RSQ interrupt flags while requesting fresh signal-quality data.
  rx.getCurrentReceivedSignalQuality(0);
  scanData[scanCount].rssi = rx.getCurrentRSSI();
  scanData[scanCount].snr  = rx.getCurrentSNR();

  // Keep the diagnostic log small: record only the first three raw samples.
  if(scanCount < 3)
  {
    char diag[96];
    snprintf(diag, sizeof(diag), "SPECTRUM SAMPLE idx=%u freq=%u rssi=%u snr=%u",
             (unsigned)scanCount, (unsigned)freq,
             (unsigned)scanData[scanCount].rssi, (unsigned)scanData[scanCount].snr);
    webDiagLog(diag);
  }

  // Measure range of values
  scanMinRSSI = min(scanData[scanCount].rssi, scanMinRSSI);
  scanMaxRSSI = max(scanData[scanCount].rssi, scanMaxRSSI);
  scanMinSNR  = min(scanData[scanCount].snr, scanMinSNR);
  scanMaxSNR  = max(scanData[scanCount].snr, scanMaxSNR);

  // Next frequency to scan
  freq += scanStep;

  // Set next frequency to scan or expire scan
  if((++scanCount >= SCAN_POINTS) || freq > scanEndFreq || consumeAbortPending())
    scanStatus = SCAN_DONE;
  else
  {
    // Clear this point's completion event before starting the next tune.
    rx.getStatus(1, 0);
    rx.setFrequency(freq); // Implies tuning delay
    scanTuneWaitStart = millis();
  }

  // Save last scan time
  scanTime = millis() - SCAN_POLL_TIME;

  // Return current scan status
  return(scanStatus==SCAN_RUN);
}

//
// Run entire scan once
//
static void scanRunRangeInternal(uint16_t startFreq, uint16_t endFreq, uint16_t step)
{
  // Allocate once and retain the samples for drawing after the scan.
  if(!scanData)
  {
    scanData = static_cast<ScanPoint *>(ps_malloc(SCAN_POINTS * sizeof(*scanData)));
    if(!scanData) return;
  }

  if(!step || endFreq < startFreq) return;
  uint32_t points = ((uint32_t)endFreq - startFreq) / step + 1;
  if(points > SCAN_POINTS) endFreq = startFreq + step * (SCAN_POINTS - 1);

  rx.setMaxDelaySetFrequency(currentMode == FM ? TUNE_DELAY_FM : TUNE_DELAY_AM_SSB);
  muteOn(MUTE_TEMP, true);
  seekStop = false;
  // Preserve the software-tracked frequency instead of calling the
  // blocking SI4735 getFrequency() read before the sweep. This scan is
  // executed in the main loop and must not hang the whole radio here.
  uint16_t curFreq = currentFrequency;
  const bool ssbScan = isSSB();
  const int16_t savedBFO = currentBFO;

  // A scan measures the dial frequency itself, not the SSB audio offset.
  // Temporarily remove both the user BFO and band calibration offset;
  // updateBFO() restores the complete configured SSB offset afterward.
  if(ssbScan) rx.setSSBBfo(0);

  for(scanInitRange(startFreq, endFreq, step); scanTickTime(););
  {
    char diag[112];
    snprintf(diag, sizeof(diag), "SPECTRUM SAMPLE SUMMARY count=%u rssi=%u..%u snr=%u..%u",
             (unsigned)scanCount, (unsigned)scanMinRSSI, (unsigned)scanMaxRSSI,
             (unsigned)scanMinSNR, (unsigned)scanMaxSNR);
    webDiagLog(diag);
  }
  rx.setFrequency(curFreq);
  if(ssbScan) updateBFO(savedBFO, true);
  muteOn(MUTE_TEMP, false);
  rx.setMaxDelaySetFrequency(TUNE_DELAY_DEFAULT);
}

void scanRun(uint16_t centerFreq, uint16_t step)
{
  const Band *band = getCurrentBand();
  if(!band || !step) return;
  int32_t start = (int32_t)step * ((int32_t)(centerFreq / step) - SCAN_POINTS / 2);
  int32_t end = start + (int32_t)step * (SCAN_POINTS - 1);
  if(start < band->minimumFreq) { start = band->minimumFreq; end = start + (int32_t)step * (SCAN_POINTS - 1); }
  if(end > band->maximumFreq) { end = band->maximumFreq; start = end - (int32_t)step * (SCAN_POINTS - 1); }
  if(start < band->minimumFreq) start = band->minimumFreq;
  scanRunRangeInternal((uint16_t)start, (uint16_t)end, step);
}

void scanRunRange(uint16_t startFreq, uint16_t endFreq, uint16_t step)
{
  // Custom web scans intentionally span the receiver's full supported range,
  // not just the currently selected preset band.
  if(!step || endFreq < startFreq) return;
  scanRunRangeInternal(startFreq, endFreq, step);
}

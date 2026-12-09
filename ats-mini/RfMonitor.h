#ifndef RF_MONITOR_H
#define RF_MONITOR_H

#include <stdint.h>

enum RfMonitorTool : uint8_t
{
  RF_MONITOR_WATERFALL = 0,
  RF_MONITOR_HISTORY,
  RF_MONITOR_BAND
};

void rfMonitorOpen(RfMonitorTool tool);
bool rfMonitorActive();
bool rfMonitorTick(uint32_t now);
bool rfMonitorRotate(int16_t encoder);
bool rfMonitorClick(bool shortPress);
void rfMonitorDraw();
void rfMonitorClose();

#endif

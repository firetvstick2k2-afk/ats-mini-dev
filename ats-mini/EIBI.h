#ifndef EIBI_H
#define EIBI_H

struct BandLabel
{
  uint16_t freq_start;
  uint16_t freq_end;
  const char *name;
};

struct StationSchedule
{
  uint16_t freq;        // Frequency in kHz
  int8_t start_h;       // Starting hour (0..23, -1 = any)
  int8_t start_m;
  int8_t end_h;         // Ending hour (0..24, 24:00 allowed)
  int8_t end_m;
  char name[32];        // Station name, ASCII transliteration for the display
  uint8_t days;         // Monday=bit 0 ... Sunday=bit 6
  char itu[4];          // ITU country code
  char lang[4];         // EiBi language code
};

bool eibiAvailable();
bool eibiLoadSchedule();
const char *getBandLabelForFrequency(uint16_t freq);
size_t eibiCount();
bool eibiRead(size_t index, StationSchedule &entry);
bool eibiForEach(bool (*fn)(size_t index, const StationSchedule &entry, void *ctx), void *ctx);
// UTC day: Monday=0 ... Sunday=6; minuteOfDay: 0..1439.
bool eibiGetUtcNow(uint8_t &day, uint16_t &minuteOfDay);
size_t eibiOnAirCount(uint8_t day, uint16_t minuteOfDay, uint16_t minFreq=0, uint16_t maxFreq=65535, const char *language=nullptr);
bool eibiOnAirRead(size_t ordinal, uint8_t day, uint16_t minuteOfDay, StationSchedule &entry, uint16_t minFreq=0, uint16_t maxFreq=65535, const char *language=nullptr);
size_t eibiLanguageCount();
bool eibiLanguageRead(size_t ordinal, char language[4]);
const StationSchedule *eibiLookup(uint16_t freq, uint8_t hour, uint8_t minute, size_t *offset=NULL);
const StationSchedule *eibiPrev(uint16_t freq, uint8_t hour, uint8_t minute, size_t *offset);
const StationSchedule *eibiNext(uint16_t freq, uint8_t hour, uint8_t minute, size_t *offset);
const StationSchedule *eibiAtSameFreq(uint8_t hour, uint8_t minute, size_t *offset, bool same);

#endif // EIBI_H

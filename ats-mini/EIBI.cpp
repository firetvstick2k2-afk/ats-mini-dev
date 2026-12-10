#include "Common.h"
#include "Draw.h"
#include "Utils.h"
#include "EIBI.h"
#include "EibiTime.h"
#include "Button.h"

#include <HTTPClient.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <FS.h>

#include <ctype.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#define EIBI_PATH "/sked2.bin"
#define EIBI_OLD_PATH "/schedules.bin"
#define TEMP_PATH "/schedules.tmp"
#ifndef EIBI_URL
#define EIBI_URL  "http://eibispace.de/dx/sked-b26.csv"
#endif

extern ButtonTracker pb1;

const BandLabel bandLabels[] =
{
  {  472,   479,  "630m (CW)"     },
  {  500,   518,  "NAVTEX"        },
  {  525,  1705,  "MW Broadcast"  },
  { 1600,  1800,  "Top Band"      },
  { 2300,  2495,  "120m BC"       },
  { 3200,  3400,  "90m BC"        },
  { 3500,  3800,  "80m (Amateur)" },
  { 3700,  3800,  "80m (SSB)"     },
  { 3900,  4000,  "75m BC"        },
  { 4720,  4750,  "60m (Amateur)" },
  { 4750,  4995,  "60m BC"        },
  { 5900,  6200,  "49m BC"        },
  { 7000,  7040,  "40m (CW)"      },
  { 7040,  7100,  "40m (DIGI)"    },
  { 7100,  7200,  "40m (SSB)"     },
  { 7200,  7600,  "41m BC"        },
  { 9400,  9900,  "31m BC"        },
  {10100, 10140,  "30m (CW)"      },
  {10136, 10140,  "30m (FT8)"     },
  {10140, 10150,  "30m (DIGI)"    },
  {11600, 12100,  "25m BC"        },
  {14000, 14070,  "20m (CW)"      },
  {14070, 14100,  "20m (DIGI/FT8)"},
  {14100, 14350,  "20m (SSB)"     },
  {15100, 15800,  "19m BC"        },
  {18068, 18110,  "17m (CW)"      },
  {18100, 18110,  "17m (FT8)"     },
  {18110, 18168,  "17m (SSB)"     },
  {17480, 17900,  "16m BC"        },
  {21000, 21070,  "15m (CW)"      },
  {21070, 21100,  "15m (DIGI/FT8)"},
  {21100, 21450,  "15m (SSB)"     },
  {21450, 21850,  "13m BC"        },
  {24890, 24915,  "12m (CW)"      },
  {24915, 24925,  "12m (FT8)"     },
  {24925, 24990,  "12m (SSB)"     },
  {26960, 27410,  "11m (CB)"      },
  {25670, 26100,  "11m BC"        },
  {28000, 28120,  "10m (CW)"      },
  {28120, 28190,  "10m (DIGI/FT8)"},
  {28200, 29700,  "10m (SSB/FM)"  },
  {26100, 26500,  "11m BC"        },
  {29600, 30000,  "9m BC"         }
};

// Return the most specific band label for a dial frequency in kHz.
// Narrower overlapping ranges (for example 30m FT8 inside 30m CW) win.
const char *getBandLabelForFrequency(uint16_t freq)
{
  const BandLabel *match = nullptr;
  uint16_t bestWidth = UINT16_MAX;
  for(size_t i = 0; i < ITEM_COUNT(bandLabels); ++i)
  {
    const BandLabel &candidate = bandLabels[i];
    if(freq < candidate.freq_start || freq > candidate.freq_end) continue;
    const uint16_t width = candidate.freq_end - candidate.freq_start;
    if(!match || width <= bestWidth)
    {
      match = &candidate;
      bestWidth = width;
    }
  }
  return match ? match->name : nullptr;
}

// FIXME: this might be slow
bool eibiAvailable()
{
  return(LittleFS.exists(EIBI_PATH));
}

static bool entryIsNow(const StationSchedule *entry, int now)
{
  // Check if entry applies to all hours
  if(entry->start_h < 0 || entry->end_h < 0) return(true);

  // These are starting/ending times in minutes
  int start = entry->start_h * 60 + entry->start_m;
  int end   = entry->end_h * 60 + entry->end_m;

  // Check for inclusive schedule
  if(start <= end && now >= start && now <= end) return(true);

  // Check for exclusive schedule
  if(start > end && (now >= start || now <= end)) return(true);

  // Nope
  return(false);
}

const StationSchedule *eibiNext(uint16_t freq, uint8_t hour, uint8_t minute, size_t *offset)
{
  // Will return this static entry
  static StationSchedule entry;

  // Must have valid offset
  if(!offset) return(NULL);

  // If no valid offset yet, find some
  if(*offset==(size_t)-1) eibiLookup(freq, hour, minute, offset);

  // Open file with EIBI data
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(NULL);

  StationSchedule *result = NULL;
  int now = hour * 60 + minute;

  // Go to the starting offset
  if(!file.seek(*offset, fs::SeekSet))
  {
    file.close();
    return(NULL);
  }

  while(file.read((uint8_t*)&entry, sizeof(entry)) == sizeof(entry))
  {
    if((entry.freq>freq) && entryIsNow(&entry, now))
    {
      *offset = file.position() - sizeof(entry);
      result = &entry;
      break;
    }
  }

  file.close();
  return(result);
}

const StationSchedule *eibiPrev(uint16_t freq, uint8_t hour, uint8_t minute, size_t *offset)
{
  // Will return this static entry
  static StationSchedule entry;

  // Must have valid offset
  if(!offset) return(NULL);

  // If no valid offset yet, find some
  if(*offset==(size_t)-1) eibiLookup(freq, hour, minute, offset);

  // Open file with EIBI data
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(NULL);

  StationSchedule *result = NULL;
  int now = hour * 60 + minute;

  for(size_t pos = *offset; file.seek(pos, fs::SeekSet) ; pos -= sizeof(entry))
  {
    if(file.read((uint8_t*)&entry, sizeof(entry)) != sizeof(entry)) break;

    if((entry.freq<freq) && entryIsNow(&entry, now))
    {
      *offset = pos;
      result = &entry;
      break;
    }
  }

  file.close();
  return(result);
}

const StationSchedule *eibiAtSameFreq(uint8_t hour, uint8_t minute, size_t *offset, bool same)
{
  // Will return this static entry
  static StationSchedule entry;

  // Must have valid offset
  if(!offset) return(NULL);

  // Open file with EIBI data
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(NULL);

  // Read current entry to get frequency
  StationSchedule e0;
  if(!file.seek(*offset, fs::SeekSet) || file.read((uint8_t*)&e0, sizeof(e0)) != sizeof(e0))
  {
    file.close();
    return(NULL);
  }

  StationSchedule *result = NULL;
  int now = hour * 60 + minute;

  if(same && entryIsNow(&e0, now))
  {
    entry = e0;
    result = &entry;
    file.close();
    return(result);
  }

  while(file.read((uint8_t*)&entry, sizeof(entry)) == sizeof(entry))
  {
    if(entry.freq != e0.freq)
      break;
    else if(entryIsNow(&entry, now))
    {
      *offset = file.position() - sizeof(entry);
      result = &entry;
      break;
    }
  }

  file.close();
  return(result);
}

const StationSchedule *eibiLookup(uint16_t freq, uint8_t hour, uint8_t minute, size_t *offset)
{
  // Will return this static entry
  static StationSchedule entry;

  // Open file with EIBI data
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(NULL);

  // Set up binary search
  ssize_t total = file.size() / sizeof(entry);
  ssize_t left  = 0;
  ssize_t right = total;
  ssize_t match = -1;
  ssize_t mid;

  // Search for the frequency
  while(left <= right)
  {
    // Go to the middle entry
    mid = (left + right) / 2;

    // Save current offset, correcting for file size
    if(offset) *offset = (mid<0? 0 : mid>=total? total-1 : mid) * sizeof(entry);

    // Go to the middle entry
    if(!file.seek(mid * sizeof(entry), fs::SeekSet))
    {
      file.close();
      return(NULL);
    }

    // Read middle entry
    if(file.read((uint8_t*)&entry, sizeof(entry)) != sizeof(entry))
    {
      file.close();
      return(NULL);
    }

    // Compare frequency
    if(entry.freq < freq)
      left = mid + 1;
    else if(entry.freq > freq)
      right = mid - 1;
    else
    {
      match = mid;
      right = mid - 1;
    }
  }

  // Drop out if not found
  if(match < 0)
  {
    file.close();
    return(NULL);
  }

  // If found entry is not the same as the last read entry...
  if(match != mid)
  {
    // Read the right entry
    if(file.seek(match * sizeof(entry), fs::SeekSet))
      if(file.read((uint8_t*)&entry, sizeof(entry)) == sizeof(entry))
        mid = match;

    // Drop out if failed to read
    if(match != mid)
    {
      file.close();
      return(NULL);
    }
  }

  // This is our current time in minutes
  int now = hour * 60 + minute;

  // Keep reading entries from file
  do
  {
    // Report offset within the file
    if(offset) *offset = file.position() - sizeof(entry);

    // Match frequency
    if(entry.freq != freq) break;

    // Match time
    if(entryIsNow(&entry, now))
    {
      file.close();
      return(&entry);
    }
  }
  while(file.read((uint8_t*)&entry, sizeof(entry)) == sizeof(entry));

  // Not found
  file.close();
  return(NULL);
}

char replace_accented_char(char c)
{
  switch((unsigned char)c)
  {
    // Lowercase vowels with accents
    case 0xE1: case 0xE0: case 0xE2: case 0xE3: case 0xE4: return 'a'; // á, à, â, ã, ä
    case 0xE9: case 0xE8: case 0xEA: case 0xEB: return 'e';             // é, è, ê, ë
    case 0xED: case 0xEC: case 0xEE: case 0xEF: return 'i';            // í, ì, î, ï
    case 0xF3: case 0xF2: case 0xF4: case 0xF5: case 0xF6: return 'o';  // ó, ò, ô, õ, ö
    case 0xFA: case 0xF9: case 0xFB: case 0xFC: return 'u';             // ú, ù, û, ü
    // Uppercase vowels with accents
    case 0xC1: case 0xC0: case 0xC2: case 0xC3: case 0xC4: return 'A';  // Á, À, Â, Ã, Ä
    case 0xC9: case 0xC8: case 0xCA: case 0xCB: return 'E';             // É, È, Ê, Ë
    case 0xCD: case 0xCC: case 0xCE: case 0xCF: return 'I';             // Í, Ì, Î, Ï
    case 0xD3: case 0xD2: case 0xD4: case 0xD5: case 0xD6: return 'O';  // Ó, Ò, Ô, Õ, Ö
    case 0xDA: case 0xD9: case 0xDB: case 0xDC: return 'U';             // Ú, Ù, Û, Ü
    // Other special chars
    case 0xF1: return 'n';  // ñ
    case 0xD1: return 'N';  // Ñ
    case 0xE7: return 'c';  // ç
    case 0xC7: return 'C';  // Ç
    default: return c;      // No change
  }
}

// Copy a trimmed EiBi CSV field into a bounded destination.
static void copyEibiField(const char *begin, const char *end, char *out, size_t size)
{
  while(begin < end && (*begin == ' ' || *begin == '\t')) ++begin;
  while(end > begin && (end[-1] == ' ' || end[-1] == '\t')) --end;
  size_t len = 0;
  while(begin < end && len + 1 < size)
  {
    unsigned char ch = (unsigned char)*begin++;
    out[len++] = ch >= 0x20 && ch < 0x7F ? (char)ch : '?';
  }
  out[len] = '\0';
}

// EiBi season CSV: kHz;Time(UTC);Days;ITU;Station;...;Language.
static bool eibiParseLine(const char *line, StationSchedule &entry)
{
  const char *field[8] = {};
  int fields = 0;
  const char *p = line;
  field[fields++] = p;
  while(*p && fields < 8)
  {
    if(*p == ';') { field[fields++] = p + 1; }
    ++p;
  }
  if(fields < 5) return(false);

  memset(&entry, 0, sizeof(entry));
  entry.start_h = entry.end_h = -1;
  entry.freq = (uint16_t)atof(field[0]);
  if(!entry.freq) return(false);

  int sh, sm, eh, em;
  if(sscanf(field[1], "%2d%2d-%2d%2d", &sh, &sm, &eh, &em) != 4) return(false);
  if(sh < 0 || sh > 23 || sm < 0 || sm > 59 || eh < 0 || eh > 24 || em < 0 || em > 59) return(false);
  entry.start_h = sh;
  entry.start_m = sm;
  entry.end_h = eh;
  entry.end_m = em;

  const char *daysEnd = field[3] - 1;
  char days[24];
  copyEibiField(field[2], daysEnd, days, sizeof(days));
  entry.days = eibiParseDays(days);

  copyEibiField(field[3], field[4] - 1, entry.itu, sizeof(entry.itu));
  const char *stationEnd = fields > 5 ? field[5] - 1 : field[4] + strlen(field[4]);
  copyEibiField(field[4], stationEnd, entry.name, sizeof(entry.name));

  if(fields >= 7)
  {
    const char *langEnd = field[6] - 1;
    copyEibiField(field[5], langEnd, entry.lang, sizeof(entry.lang));
  }
  return(entry.name[0] && !strstr(entry.name, "Jammer"));
}

bool eibiLoadSchedule()
{
  static const char *eibiMessage = "Loading EiBi Schedule";
  HTTPClient http;

  // Need to be connected to the network
  consumeAbortPending();
  if(getWiFiStatus() < 2)
    return(false);

  statusShow(eibiMessage, "Connecting...", 0);
  drawScreen();

  // Open HTTP connection to EiBi site
  http.begin(EIBI_URL);
  if(http.GET() != HTTP_CODE_OK)
  {
    statusShow(eibiMessage, "Failed connecting to EiBi!");
    http.end();
    return(false);
  }

  // Open file in the local flash file system
  fs::File file = LittleFS.open(TEMP_PATH, "wb");
  if(!file)
  {
    statusShow(eibiMessage, "Failed opening local storage!");
    http.end();
    return(false);
  }

  // Start loading data
  WiFiClient *stream = http.getStreamPtr();
  int totalLen = http.getSize();
  int byteCnt, lineCnt, charCnt;
  char charBuf[200];

  for(byteCnt = charCnt = lineCnt = 0 ; http.connected() && (totalLen<0 || byteCnt<totalLen) ; )
  {
    if(consumeAbortPending())
    {
      file.close();
      http.end();
      LittleFS.remove(TEMP_PATH);
      statusShow(eibiMessage, "CANCELED!");
      return(false);
    }

    if(!stream->available()) delay(1);
    else
    {
      char c = stream->read();
      byteCnt++;

      if(c!='\n' && charCnt<sizeof(charBuf)-1) charBuf[charCnt++] = c;
      else
      {
        char *p, *t;

        // Remove whitespace
        charBuf[charCnt] = '\0';
        for(p = charBuf ; *p && *p<=' ' ; ++p);
        for(t = charBuf + charCnt - 1 ; t>=p && *t<=' ' ; *t--='\0');

        // If valid non-empty schedule line...
        if(t-p+1>0 && isdigit(*p))
        {
          // Remove LFs
          for(t = p ; *t ; ++t)
            if(*t=='\r') *t = ' ';

          // If parsed a new entry...
          StationSchedule entry;
          if(eibiParseLine(p, entry))
          {
            // Write it to the output file
            file.write((uint8_t*)&entry, sizeof(entry));
            lineCnt++;

            if(!(lineCnt & 31))
            {
              char statusMessage[64];
              sprintf(statusMessage, "... %d bytes, %d entries ...", byteCnt, lineCnt);
              statusShow(eibiMessage, statusMessage, 0);
              drawScreen();
            }
          }
        }

        // Done with the current buffer, start a new one
        charCnt = 0;
        if(c!='\n') charBuf[charCnt++] = c;
      }
    }
  }

  // Done with file and HTTP connection
  file.close();
  http.end();

  // Publish only the new format; the old fixed-size records must never be re-read.
  LittleFS.remove(EIBI_OLD_PATH);
  LittleFS.remove(EIBI_PATH);
  LittleFS.rename(TEMP_PATH, EIBI_PATH);

  // Success
  identifyFrequency(currentFrequency + currentBFO / 1000);
  statusShow(eibiMessage, "DONE!");
  return(true);
}

size_t eibiCount()
{
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(0);
  size_t count = file.size() / sizeof(StationSchedule);
  file.close();
  return(count);
}

bool eibiRead(size_t index, StationSchedule &entry)
{
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(false);
  bool ok = file.seek(index * sizeof(entry), fs::SeekSet) &&
            file.read((uint8_t*)&entry, sizeof(entry)) == sizeof(entry);
  file.close();
  return(ok);
}

bool eibiForEach(bool (*fn)(size_t index, const StationSchedule &entry, void *ctx), void *ctx)
{
  if(!fn) return(false);
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(false);
  StationSchedule entry;
  bool ok = true;
  for(size_t index = 0; file.read((uint8_t*)&entry, sizeof(entry)) == sizeof(entry); ++index)
    if(!fn(index, entry, ctx)) break;
  file.close();
  return(ok);
}


// Read the current UTC weekday and minute from the system clock.
bool eibiGetUtcNow(uint8_t &day, uint16_t &minuteOfDay)
{
  const time_t now = time(nullptr);
  if(now < 100000) return(false);
  struct tm utc = {};
  if(!gmtime_r(&now, &utc)) return(false);
  day = static_cast<uint8_t>((utc.tm_wday + 6) % 7);
  minuteOfDay = static_cast<uint16_t>(utc.tm_hour * 60 + utc.tm_min);
  return(true);
}

static bool eibiMatchesOnAir(const StationSchedule &entry, uint8_t day, uint16_t minuteOfDay,
                             uint16_t minFreq, uint16_t maxFreq, const char *language)
{
  if(entry.freq < minFreq || entry.freq > maxFreq) return(false);
  if(language && *language && strcasecmp(entry.lang, language) != 0) return(false);
  return eibiOnAir(entry.days, entry.start_h, entry.start_m, entry.end_h, entry.end_m,
                   day, minuteOfDay);
}

size_t eibiOnAirCount(uint8_t day, uint16_t minuteOfDay, uint16_t minFreq, uint16_t maxFreq,
                      const char *language)
{
  if(day > 6 || minuteOfDay >= 1440 || minFreq > maxFreq) return(0);
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(0);
  size_t count = 0;
  StationSchedule entry;
  while(file.read(reinterpret_cast<uint8_t*>(&entry), sizeof(entry)) == sizeof(entry))
    if(eibiMatchesOnAir(entry, day, minuteOfDay, minFreq, maxFreq, language)) ++count;
  file.close();
  return(count);
}

bool eibiOnAirRead(size_t ordinal, uint8_t day, uint16_t minuteOfDay, StationSchedule &entry,
                   uint16_t minFreq, uint16_t maxFreq, const char *language)
{
  if(day > 6 || minuteOfDay >= 1440 || minFreq > maxFreq) return(false);
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(false);
  bool found = false;
  StationSchedule candidate;
  while(file.read(reinterpret_cast<uint8_t*>(&candidate), sizeof(candidate)) == sizeof(candidate))
  {
    if(!eibiMatchesOnAir(candidate, day, minuteOfDay, minFreq, maxFreq, language)) continue;
    if(!ordinal--) { entry = candidate; found = true; break; }
  }
  file.close();
  return(found);
}

// EiBi language codes are collected from the actual schedule, not a fixed UI list.
// A small bounded set avoids allocating memory proportional to the CSV size.
size_t eibiLanguageCount()
{
  char codes[64][4] = {};
  size_t count = 0;
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(0);
  StationSchedule entry;
  while(file.read(reinterpret_cast<uint8_t*>(&entry), sizeof(entry)) == sizeof(entry))
  {
    if(!entry.lang[0]) continue;
    bool known = false;
    for(size_t i = 0; i < count; ++i)
      if(strcasecmp(codes[i], entry.lang) == 0) { known = true; break; }
    if(!known && count < ITEM_COUNT(codes)) strlcpy(codes[count++], entry.lang, sizeof(codes[0]));
  }
  file.close();
  return(count);
}

bool eibiLanguageRead(size_t ordinal, char language[4])
{
  if(!language) return(false);
  char codes[64][4] = {};
  size_t count = 0;
  fs::File file = LittleFS.open(EIBI_PATH, "rb");
  if(!file) return(false);
  StationSchedule entry;
  while(file.read(reinterpret_cast<uint8_t*>(&entry), sizeof(entry)) == sizeof(entry))
  {
    if(!entry.lang[0]) continue;
    bool known = false;
    for(size_t i = 0; i < count; ++i)
      if(strcasecmp(codes[i], entry.lang) == 0) { known = true; break; }
    if(known) continue;
    if(count < ITEM_COUNT(codes)) strlcpy(codes[count++], entry.lang, sizeof(codes[0]));
    if(count > ordinal) { strlcpy(language, codes[ordinal], 4); file.close(); return(true); }
  }
  file.close();
  return(false);
}

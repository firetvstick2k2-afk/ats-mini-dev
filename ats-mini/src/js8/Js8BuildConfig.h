#pragma once

// phys1cs.com RADIO r0.13 port-test switch.
// JS8 NORMAL stays excluded by default during this port. Preserve all sources;
// enable again explicitly with -DATS_ENABLE_JS8_NORMAL=1 when port testing ends.
#ifndef ATS_ENABLE_JS8_NORMAL
#define ATS_ENABLE_JS8_NORMAL 0
#endif

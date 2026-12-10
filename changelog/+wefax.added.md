Port the Amberwave 2.41-beta.4 WEFAX IOC 576 / 120 LPM decoder to the
ATS Mini ESP32-S3 audio capture path. Add the WEFAX image page, Actions menu,
slant correction, and USB dial-frequency presets with BFO fine offsets. A dedicated
6 kHz ADC capture on GPIO 11 feeds the decoder directly. Reception remains
experimental pending hardware verification.

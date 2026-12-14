The Moon calendar is ported from MiniOS into ATS Mini as an on-demand, local-only screen.

It shows the current lunar phase, Moon age, illuminated percentage, and the next full Moon and new Moon with local date/time. The original synodic-month calculation and phase model are retained.

Date correction: if the next calculated full Moon or new Moon falls on the current local calendar day, that event is treated as today's event and is skipped in the "next" date. The comparison and display use the receiver's configured UTC offset. The calculation runs only when the screen is opened or refreshed; no background worker is created.

Translations: German, English and Italian. Firmware build and ATS Mini V4 hardware validation are pending.

# Changelog

Library versions of fractonica-core. Before 1.0 a minor version may change
the API (docs/GUIDE.md, "Versioning"); every change of a text or a layout is
listed here so that a client can follow it.

## Unreleased

Implements SPEC 3.0.0 (0.2.0 implements 2.2.0). The release that carries this
is 0.3.0 (docs/GUIDE.md, "Versioning"); until then `FRC_VERSION` stays "0.2.0"
and `FRC_SPEC_VERSION` is "3.0.0". SPEC 3.0.0 includes 2.3.0 (SPEC 15.7, the
names of the 77 Helions of a Nuclide).

### The factor sequence (SPEC 3.0.0)

SPEC 3.1 changes S from [5, 13, 5, 5, 7, 11, 9, 4] to [5, 5, 5, 13, 7, 11, 9, 4]:
a Beta holds 5 Gammas and a Delta 13 Nuclides; repeating, a kappa holds 5
Flavons and a mu 13 Blinks, so a Preon is 25 Flavons and a Flavon 65 Blinks.
THIS CHANGES CLOCK READINGS.

- `frc_factor` changes at the levels L mod 8 = 1 and 3, `frc_siblings` at
  L mod 8 = 2 and 4, and `frc_prefix` (P) at L mod 8 = 2 and 3: levels 2, 3,
  10, 11, 18, 19 and every eighth level after them (P(2) 65 -> 25, P(3)
  325 -> 125, P(10) 292 792 500 -> 112 612 500, P(11) 1 463 962 500 ->
  563 062 500, P(18), P(19)). Every other P is unchanged, and with it every
  cycle, phase, glyph, odometer, threshold, sync and Pentad of the other
  levels; at the changed levels all of those differ.
- Dates (`frc_date_t`, the mixed radix of SPEC 15.3): `gamma` 1..5 (was
  1..13), `epsilon` 1..13 (was 1..5), `lambda` 0..24 (was 0..64), `nu` 0..64
  (was 0..24). The same instant has another date. `frc_date_to_time` and
  `frc_parse_date` take the new ranges: gamma 6..13 and lambda 25..64 are now
  `FRC_ERR_ARG`, epsilon 6..13 and nu 25..64 are valid.
- Units: `frc_unit_parts` is 5, 5, 5, 13, 77, 36, 25, 65 (was 5, 13, 5, 5,
  77, 36, 65, 25); `frc_unit_blinks` of the Gamma is 292 792 500 (was
  112 612 500), of the Delta 58 558 500 (was 22 522 500), of the Flavon 65
  (was 25). `frc_count_at` totals follow: 25 Flavons in a Preon, 65 Blinks in
  a Flavon.
- Rate presets (SPEC 15.5): 1 is 13ν (13×, was 5ν, 5×), 2 is λ (65×, was
  25×), 3 is 5λ (325×, was 13λ), 9 and 10 (δ, γ per Blink) are 58 558 500×
  and 292 792 500× (were 22 522 500× and 112 612 500×).
- `frc_level_per_blink` at the levels whose ratio P(L) / P(12) holds one of
  the moved factors once: level 18 is 69 300 (was 180 180), 19 is 346 500
  (was 900 900), 35 is 7 030 665 266 625 000 000 (was 18 279 729 693 225 000 000);
  level 35 is still the last that fits 64 bits.
- The spectral ladder (SPEC 16.1): period, frequency and length of the rungs
  2, 3, 10, 11, 18, 19, 26, 27, 34, 35, 42, 43, 50, 51, 58, 59. The Gamma is
  2.885 y, the Delta 210.7 d, the Flavon 20.21 s, mu 4.042 s. Rung 35 (μ1)
  is now in the X-ray band (`frc_band` gives `FRC_BAND_XRAY`, was
  `FRC_BAND_GAMMA`): the gamma-ray band begins at rung 36.

No function, type, field or layout was added or removed by this change: the
API and the ABI are those of 0.2.0 with the additions below. A client that
holds its own copy of a range (13 Gammas, 5 Nuclides, 65 Flavons, 25 Blinks),
of a preset or of a reading must follow.

The test vectors are taken from the frozen reference read with the sequence
of 3.0.0 (`tools/oracle/reference.mjs` changes the reference in memory, in
the few places that spell the sequence out; the reference itself is not
touched).

### API additions

Clock: `frc_count_at` (and `frc_count_t`): the running cycle of a level counted
inside any coarser cycle, numbered as SPEC 15.3 numbers the units.

Notation: `frc_format_helion_name` (and `FRC_HELION_NAME_SIZE`, 14): the name
of the Helion numbered 1..77 in its Nuclide, SPEC 15.7: "Adam" (1) ..
"Jesus" (77), the generations of Luke 3:23-38 read forward; a name Luke
repeats carries a Roman numeral ("Joseph I", "Joseph II", "Joseph III").

Wave digits (SPEC 17, a new section of SPEC 3.0.0; new file `src/frc_wave.c`):
a glyph state read as an amplitude with the sign of its derivative, and its
arithmetic, for any extreme M up to `FRC_WAVE_MAX_EXTREME` (2^30 - 1).
Types `frc_wave_t`, `frc_bounce_t`, `frc_wave_sum_t`,
`frc_wave_interference_t`, `frc_wave_scale_t`, `frc_wave_pair_t`; functions
`frc_wave_phase`, `frc_wave_at_phase`, `frc_wave_signed_phase`,
`frc_wave_reflect`, `frc_wave_negate`, `frc_wave_add`, `frc_wave_subtract`,
`frc_wave_interfere`, `frc_wave_scale`, `frc_wave_pair`, `frc_format_wave`
("9̇", "−9̇", "−12") and `frc_parse_wave`. Integer only, no table.

### Changed texts (0.2.0 -> 0.3.0)

Every text that writes a date, a cycle name, a span with a λ or ν count, a
rate of a moved rung or a period of one changes with the readings. The
examples of `fractonica.h` and SPEC:

| Function | 0.2.0 | 0.3.0 |
|---|---|---|
| `frc_format_date` at SPEC vector A (2026-10-08T12:00:00Z), `FRC_DATE_LETTERS` to the Blink | `α#6 β#4 γ#9 δ#3 ε#5 34η 29ι 21λ 3ν` | `α#6 β#4 γ#4 δ#2 ε#7 34η 29ι 8λ 8ν` |
| `frc_format_date` at A, `FRC_DATE_FULL` to the Preon | `Alpha Hexafracton Valley, Beta Tetrafracton Valley, Gamma Nonafracton Valley, Delta Trifracton End, ε#5 34η 29ι` | `Alpha Hexafracton Valley, Beta Tetrafracton Valley, Gamma Tetrafracton Node, Delta Difracton Node, ε#7 34η 29ι` |
| `frc_format_span` from A to the end of its Helion (SPEC 15.6) | `6ι 43λ` | `6ι 16λ` |
| `frc_format_span(frc_span_of_level(9))`, `(11)` (κ, μ) | `13λ`, `5ν` | `5λ`, `13ν` |
| `frc_format_rate`, presets 1 and 3 | `5ν per Blink`, `13λ per Blink` | `13ν per Blink`, `5λ per Blink` |
| `frc_format_level_rate` level 10 (the Flavon), 11 (mu) | `1 per 25 Blinks`, `1 per 5 Blinks` | `1 per 65 Blinks`, `1 per 13 Blinks` |
| `frc_format_level_rate` level 18, 19 | `180 180 pB`, `900 900 pB` | `69 300 pB`, `346 500 pB` |
| `frc_format_level_in_unit(6, FRC_UNIT_FLAVON)` | `2 340λ` | `900λ` |
| `frc_format_unit_in_parent` of the Gamma, Nuclide, Flavon, Blink | `13 in β`, `5 in δ`, `65 in ι`, `25 in λ` | `5 in β`, `13 in δ`, `25 in ι`, `65 in λ` |
| `frc_format_level_children` level 1, 3 (and every eighth) | `13 γ`, `5 ε` | `5 γ`, `13 ε` |
| `frc_format_level_in_parent` level 2, 4 (and every eighth) | `13 in β`, `5 in δ` | `5 in β`, `13 in δ` |
| `frc_format_prefix_factors` level 6 (every level from 2) | `125 125 = 5 · 13 · 5 · 5 · 7 · 11` | `125 125 = 5 · 5 · 5 · 13 · 7 · 11` |
| `frc_format_light_span(6, bounded medium)` | `24ι 1λ` | `24ι 26ν` |
| `frc_format_light_span(12, diamond)` | `10.8τ` | `4.16τ` |
| `frc_format_period` / `frc_format_frequency` / `frc_format_length`, level 10 | `7.773 s`, `128.6 mHz`, `2.330 Gm` | `20.21 s`, `49.48 mHz`, `6.059 Gm` |
| `frc_format_band` of rung 35 at the reference interval | `gamma ray` | `X-ray` |
| `frc_format_cycle_name` of a sub-Blink cycle that starts 0.9996 into the last Blink of a Flavon | `… 25ν` | `… 65ν` |
| `frc_to_ascii` of U+0307 COMBINING DOT ABOVE (the dot of a falling wave digit, SPEC 17.7) | `?` | `^` |

## 0.2.0

Implements SPEC 2.2.0, as 0.1.0 did. No clock reading changed: every cycle,
glyph, odometer, sync, date and instant is what 0.1.0 gave.

### API additions

Pure wording (`frc_pure.c`): `frc_format_level_kind`, `frc_format_count_signed`,
`frc_format_cycle_place`, `frc_format_level_children`,
`frc_format_level_in_parent`, `frc_format_unit_in_parent`,
`frc_format_prefix_factors` (and `FRC_PREFIX_FACTORS_SIZE`, 429, the buffer
that holds every level), `frc_format_light_word`.

Notation and spans: `frc_format_date_term`, `frc_format_span_signed`,
`frc_format_span_in_unit`, `frc_span_next_change` (when a countdown's text
changes), `frc_span_next_change_since` (the same for a span that grows: an
elapsed time, or a signed span past its zero), `FRC_PENTAD_NUMERAL` (a
`frc_pentad_form_t`).

Clock: `frc_time_at_phase` (the instant a cycle reaches a phase),
`frc_time_at_sync_phase` (the instant a sync reaches a phase),
`frc_glyph_at_quarter` (the glyph at a threshold).

Ladder: `frc_band_edges`.

Earth wording (new source `src/frc_earth.c`): `frc_format_civil_text` with
`frc_civil_form_t` (14 forms), `frc_format_duration`, `frc_civil_validate`,
`frc_parse_civil`.

### ABI changes

- `frc_sync_t.helion` (`uint8_t`, 0..18, after `quarter`): the running
  Helion's place in the sync.
- `frc_pentad_t.first` (`uint8_t`, 0 5 10 15, after `helions`): the place in
  the sync of the Pentad's first Helion.
- Where `int64_t` is 8-aligned (64-bit hosts, wasm32, ESP32, ARM EABI) both
  fill what was padding: no other offset and neither size changed (64 and 24
  bytes). Where it is 1-aligned (AVR) every later field moved by one byte
  (`frc_sync_t.phase` and after; `frc_pentad_t.start` from 7 to 8): rebuild
  everything built on 0.1.0 there.

### Changed texts (0.1.0 -> 0.2.0)

| Function | 0.1.0 | 0.2.0 |
|---|---|---|
| `frc_format_per_blink(num, den)` with num < den and num dividing den (design ruling 3) | `0.5 pB` (1/2), `0.2 pB` (1/5), `0.1 pB` (1/10), `0.04 pB` (1/25), `0.333 pB` (1/3) ... | `1 per 2 Blinks`, `1 per 5 Blinks`, `1 per 10 Blinks`, `1 per 25 Blinks`, `1 per 3 Blinks` ... (N = den / num exactly, grouped) |
| `frc_format_level_rate` level 10 (the Flavon), any `digits` | `0.04 pB` | `1 per 25 Blinks` |
| `frc_format_level_rate` level 11 (mu), any `digits` | `0.2 pB` | `1 per 5 Blinks` |
| `frc_format_span` (and every text that writes a span) of a non-zero span below 1/10000 Blink | `0ν` | `<0.001ν` |
| `frc_format_span` of a negative span from 1/10000 to 1/1000 Blink | `−<0.001ν` | `<0.001ν` (no sign before a text that shows no digit) |
| `frc_format_band(FRC_BAND_NONE)` | `—` (U+2014) | `no band` (design ruling 4) |

`0ν` is now the zero span alone; `frc_span_of_level` still gives the zero span
from level 24 on.

Texts of functions that are new in 0.2.0 but changed after the first
unverified draft of this release (for clients that followed that draft):

| Function | draft | 0.2.0 |
|---|---|---|
| `frc_format_civil_text`, every form that shows a year but `FRC_CIVIL_ISO_DATE`, a year below 0 | `15 MAR -0044` (ASCII hyphen-minus) | `15 MAR −0044` (U+2212); `FRC_CIVIL_ISO_DATE` stays `-0044-03-15` (ISO 8601) |
| `frc_format_civil_text(FRC_CIVIL_OFFSET)` with \|offset\| >= 86400 s | `UTC+24`, `UTC−596523:14` | `FRC_ERR_ARG` and `""` (the offsets `frc_parse_civil` reads back) |
| `frc_parse_civil` | a tab read as a space; `THU8 OCT 2026` and `8 OCT 2026T12:00` accepted; `THU , 8 OCT 2026` refused | spaces are ASCII spaces only; a weekday needs a separator (spaces, a `,` or both, spaces on either side of the `,`); `T` only after an ISO date |

The longest text of `frc_format_civil_text` is now 32 bytes + NUL (it was 30).

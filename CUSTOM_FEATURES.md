# Custom Firmware Features

Chad's additions to Meshtastic, on branch `custom/heltec-v3-stable` of the fork `chadbone360/firmware`.
The branch sits on upstream 2.7.26 (`54e0d8d0a`). This file lists what each custom build adds, which radio runs
which build, and what goes into the next flash. Node inventory and Home Assistant notes live in
[`../meshtastic/README.md`](../meshtastic/README.md).

## Features in the Firmware

| Feature | Added | Commit | Code | Turned on by |
| --- | --- | --- | --- | --- |
| **Echo reply.** A text that starts with `echo` in any case (`echo`, `Echo`, `ECHO`; then a space or the end) gets `received = <text>` back. A FamBam message is answered on FamBam, and a DM is answered by DM. "Chad: echo test" is ignored. Reply sent without ack. | 2026-09-15; any case 2026-12-13 | `e9e82fa37`, `d6451db9f` | `src/modules/EchoReply.h`, `ReplyBotModule.cpp`; test `test/test_echo_reply` | `-D MESHTASTIC_EXCLUDE_REPLYBOT=0` (the `*-echo` envs) |
| **Location echo.** `loc` or `gps` in any case (`LOC`, `Gps`, ...), alone or followed by the radio's short name or last four hex digits of its node number (`loc mel`, `gps d068`: only that radio answers), gets one text back, for example `Mel 7BD8 @ 38.81234,-91.23915 alt 182 m | 3D fix, 9 sats, HDOP 1.2 | 2 min ago | 34 mph NE | batt 87%`. Without a GPS lock: sats in view and the last fix with its age (kept by the module, because the firmware clears its own position when lock is lost). A fixed or phone-supplied position is labelled as such. **Family only:** a favorite, anyone asking on a private channel (FamBam), or a DM from a node last heard on a private channel. **Private only:** never answered on a channel with a well-known key (LongFast); a PKI DM is answered by PKI DM or not at all. | 2026-12-13 | `6e715011b` (P16), then the family rule, `gps` and last-fix memory (the 54, `69a7350b4`), then any case (`d6451db9f`) | `src/modules/LocationReply.h`, `ReplyBotModule.*`; test `test/test_location_reply` | `-D LOCATION_ECHO=1`: `heltec-v3-echo`, `heltec-v4-mel` |
| **Position DM to Gate.** With a GPS lock, sends a `Position` protobuf on `PRIVATE_APP` (256) as a PKI DM to `POSITION_DM_DEST`: once at boot, then after moving 200 m (at most every 2 min), or every 30 min while parked. No ack, background priority. It waits until it has the destination's public key. An MQTT gateway without the FamBam key still uploads a PKI DM, so the position can reach Home Assistant through MeshSTL gateways. | 2026-12-12 | `a8dc773a8` | `src/modules/PositionDmModule.*`, `PositionDmPolicy.h`; test `test/test_position_dm` | `-D POSITION_DM_DEST=0x0810487c` (tuning: `POSITION_DM_MIN_SECS`, `POSITION_DM_MAX_SECS`, `POSITION_DM_MIN_METERS`) |

Build environments (all `board_level = extra`):

| Env | Variant file | Adds |
| --- | --- | --- |
| `heltec-v3-echo` (the default env) | `variants/esp32s3/heltec_v3/platformio.ini` | Echo + location echo |
| `heltec-v4-echo` | `variants/esp32s3/heltec_v4/platformio.ini` | Echo |
| `heltec-v4-mel` | same | Echo + location echo + position DM to Gate |
| `rak11200-echo` | `variants/esp32/rak11200/platformio.ini` | Echo (built for Gate, not flashed) |

## What Each Radio Runs

| Radio | Node ID | Build | Flashed | Backup before flash |
| --- | --- | --- | --- | --- |
| Com1 (Heltec V3) | `!0408d068` | `heltec-v3-echo` @ `d6451db9f` (reports `2.7.26.d6451db`) | 2026-12-13 17:00, USB on the P16 (app0 only; partition table unchanged) | `meshtastic-device-backups/heltec-v3-0408d068-com1-2026-12-13-pre-case-fullflash.bin` (sha256 `d95496de…`, on the P16; held `6e715011b`) |
| Com2 (Heltec V3) | `!0408ede4` | `heltec-v3-echo` @ `d6451db9f` (reports `2.7.26.d6451db`) | 2026-12-13, USB on the 54 (app0 only; settings, channels, favorites unchanged) | `~/backups/meshtastic/heltec_v3_com2_ede4_20261213_164235/` on the 54 (full flash, sha256 `bd5e72d7…`, held `54e0d8d`; `--info` before and after). Before that: `meshtastic-device-backups/heltec-v3-0408ede4-pre-echo-2026-08-07-fullflash.bin` |
| Mel (Heltec V4, car) | `!49b57bd8` | `heltec-v4-mel` @ `69a7350b4` (built just before that commit, so it reports `2.7.26.0c999ad`). **Commands are still case-sensitive** (see Next Upload) | 2026-12-13, USB on the 54 (app0 only; settings, keys, channels unchanged) | `~/backups/meshtastic/heltec_v4_mel_7bd8_20261213_154914/` on the 54 (image, flash log, `--info` before and after). Before that: `heltec_v4_mel_7bd8_20261212_204717/` |

All other radios run stock firmware. The T-Deck is stock 2.7.26 MUI.

## Next Upload

Add these before the next flash. Tick each one off and move it to the table above once it runs on a radio.

### 1. Mel: reflash for commands in any case

Mel (`heltec-v4-mel`) runs `69a7350b4`, so it still answers only `echo`/`Echo` and `loc`, `Loc`, `gps`, `Gps`, `GPS`.
At its next USB visit to the 54, build `heltec-v4-mel` from `d6451db9f` or later and flash app0 only (0x10000), after a
full flash backup. Then test `ECHO`, `LOC` and `gPs` from Gate by PKI DM.

Com1 and Com2 got the any-case build on 2026-12-13. Com2 was tested on air from Gate by PKI DM: `ECHO case test` gave
`received = case test | pki` and `LOC` gave `Com2 EDE4: no position | batt 63% | pki`. Com1 boots `2.7.26.d6451db` on
the P16 and hears the mesh, but a DM from Gate did not reach it in the office that afternoon, so it has not been
tested on air yet. The Truck is on stock firmware; a `tbeam-s3-core` echo env would be needed. Mel was tested on air
from Gate by PKI DM (`loc`, `gps`, `loc mel`), indoors with 0 sats, so only the no-fix text has been seen from it.

### 2. Housekeeping before the next flash

- **Test the position DM on air.** Mel had no GPS fix indoors on 2026-12-12, so it has never sent one. Home
  Assistant's MeshSTL listener (`device_tracker.meshstl_49b57bd8`) has not received one yet either.
- Take a full flash backup of each radio before flashing it, and record it in the table above.

# `gatelink` — session handoff

**Written 2026-12-26 by the wind-down session** (WD-8 and WD-9 of the
[wind-down plan](../shared/LRAN-Wind-Down-Plan.md)). It replaces the previous file wholesale. The earlier text, with a
summary of every session from 2026-10-24 to 2026-11-24, is at `git show 8b960be:docs/gatelink/HANDOFF.md`.

> **This file goes stale, and it is rewritten rather than annotated.** It records *session
> state and next actions*, nothing else. That is what separates it from the engineering
> log, which is a dated record and is only ever appended to. Where this file disagrees with
> the documents below, they win. GateLink's is [`engineering-log.md`](./engineering-log.md).

## Start here

**GateLink's development is dormant from 2026-12-26, and the node is in service at the gate.** It has run there since
17:06 EST on 2026-12-03, on the v2.0 expansion and input boards, with firmware `41658f4`. The operator accepted GL6, GL7
and GL8 on that run, with exceptions (wind-down plan, WD-3). No session is queued.

**No firmware change is planned.** Three things can bring a session back:

| Reason | Open with | Read |
|---|---|---|
| **The gate visit** for the keypad fire code and a hard shutdown | `Continue from docs/shared/LRAN-Wind-Down-Plan.md: WD-24.` | WD-24; *Watch at the gate* here |
| **Something seen in use**: an alert, a missed crossing, a reset | `Continue from docs/gatelink/HANDOFF.md: <what was seen>.` | *Watch at the gate* here; the engineering log's entries of 2026-12-26 |
| **A new firmware image** | `Continue from docs/gatelink/HANDOFF.md: <the change>.` | *To resume firmware work* here; *Defects* here |

### To resume firmware work

1. Run the commands in *Git state*, then read the most recent weekly CI run. A library withdrawn from the registry shows
   there first (WD-17 and WD-18).
2. Run `python3 tools/checks/run_ci_local.py --job native`, then build `pio run -d firmware/gatelink -e gatelink`.
3. Take every item under *Defects* into the new image, or say why not. **GateLink has no OTA**, so each image
   is a USB flash (step 4).
4. **Bring the GateLink module to the bench, or flash it at the gate with a laptop.** All its cabling is on removable
   connectors, so the module comes out easily. This was always the operator's plan for firmware work. The gate runs on
   its own 1050 meanwhile, without LRAN's control or monitoring.
5. Before the reflash, take `/bms.log`, `/log/fault.txt`, `/ved.log` and `/bms8d.log` off the card with
   `bench.py attach` (`tools/bench/README.md`).

**A change to a config row's range or default changes both images**, because the bridge clamps against the same table.

## Read these, in this order

| # | Document | Why |
|---|---|---|
| 1 | **this file** | where things stand, and what could bring a session back |
| 2 | [`engineering-log.md`](./engineering-log.md), the three entries of 2026-12-26 | what the gate run has shown |
| 3 | [`LRAN-GateLink_Node-Implementation-Plan`](./LRAN-GateLink_Node-Implementation-Plan.md) §5 and §8 | the architecture and the task list. Read §2–§4 only for a hardware or interface task |
| 4 | [`LRAN-Expansion-Board-v2.0-Brief`](./LRAN-Expansion-Board-v2.0-Brief.md) and [`LRAN-Input-Board-v2.0-Brief`](./LRAN-Input-Board-v2.0-Brief.md) | the two boards fitted at the gate |
| 5 | [`gatelink-expansion-board`](./gatelink-expansion-board.md) | the pin map, and the design v2.0 came from |
| 6 | [`LRAN-GateLink_Node-PRD`](./LRAN-GateLink_Node-PRD.md) | requirements by identifier, when a task cites one |

## Where things stand

| | |
|---|---|
| Branch and merge state | **Not written here — it cannot be kept true.** Run the commands in *Git state* |
| Done | L1 to L7, GL0, GL1, GL3 and GL4. The BMS, VE.Direct, charge inhibit and D93's charger control all run at the gate |
| Accepted with exceptions | GL6, GL7 and GL8, by the operator on 2026-12-26 (wind-down plan, WD-3) |
| Not accepted | GL2: `1050-config.md` is unwritten, and the 1050's board has been replaced since the plan was written. GL5: `0x8D` is not decoded. GL9 |

```bash
pio test -d firmware/gatelink -e native       # task table, boot page, pulse, sequencer, GateLinkApp, VedLink, BMS block, config store, gate state, detection, injection
python3 tools/checks/io_task_never_blocks.py  # R-5.2a (L6)
pio test -d firmware/simnode -e native        # L1's regression suite; must stay green
pio test -d lib/lran-node -e native           # the node engine (L1), split readback
pio test -d lib/lran-protocol -e native       # codec, CommandGate, schemas
pio test -d lib/lran-config -e native         # parameter table and Store (L4)
python3 tools/checks/config_doc.py            # gatelink-config.md against the table (L4)
python3 tools/provision/node_key.py --self-test   # node key derivation (L5)
pio test -d lib/vedirect -e native            # HEX codec, text parser, the captured blocks (L3, GL4)
pio test -d lib/bms-ble -e native            # 22 TDT protocol tests (L2, L7)
python3 tools/checks/run_ci_local.py          # CI's checks job
```

## Git state — ask git, do not read it here

```bash
git fetch origin -p                            # prune deleted remote branches first
git log --oneline -1 origin/main                # where main actually is
gh pr list --state open                         # what is open, if anything
git log --branches --not --remotes --oneline    # local-only work; empty is good
```

**Run `git fetch` before trusting any of it.** Two machines push to this repository.

## Hardware state

| Device | Called here | Told apart by | Firmware | Current state |
|---|---|---|---|---|
| M5Stack StamPLC (K141), the production unit | **GateLink** | MAC `50:78:7d:cd:c9:94` | `firmware/gatelink -e gatelink` at `41658f4`, flashed over USB on 2026-12-03 | At the gate, in its enclosure inside the 1050's steel enclosure. It carries the v2.0 expansion and input boards, a Wio-SX1262 header board and the microSD card. Its LoRa antenna is an ALFA AOA-915-5ACM on N and SMA adapters |
| M5Stack StamPLC (K141), the second unit | — | MAC `ac:a7:04:03:52:0c` | No longer LRAN's | Built into the AquaLink system (operator, 2026-12-26) |
| MPPT SmartSolar 75/15 rev2 (PID `0xA075`), WattCycle pack, Nice/Apollo 1050 | the installation | At the gate | Charger settings: [`mppt-config.md`](./mppt-config.md) | In service. The 1050's settings are not recorded |
| The v1 boards: rev 0.3 expansion board and v1.1 input board | the perfboards | Hand-built | — | Replaced by v2.0. In a parts bin at the bench (operator, 2026-12-26) |

The simnode boards and the bridge are in the [bridge handoff](../bridge/HANDOFF.md)'s *Hardware state*.

**One image serves either StamPLC.** The node key is derived from the master and node ID `0x01`, not from the MAC.
So don't power a second StamPLC with a production image while GateLink is in service: both would answer as `0x01`.

**A wrong module selection is silent.** A pin table taken from the XIAO Kit produces a carrier
that looks configured and never answers. The Kit's control lines are GPIO 38–42; the header
board's are its D-pads (expansion board §6.1).

## Decisions taken 2026-10-01, by the operator

| Decision | Recorded in |
|---|---|
| The carrier is `gatelink-expansion-board` rev 0.3; the plan defers to it | Plan header, §2–§3 |
| Extract `lib/lran-node/` from the simnode; GateLink and the simnode both consume it | Plan §5.4, L1 |
| A firmware-local board layer, not `/lib/lran-platform/` | Plan §5.3. **Contradicts System PRD §3.5's SHALL** — `doc-findings` 9 |
| Move `bms_ble` to `lib/bms-ble/` under repo conventions | Plan §4.3, L2. Built 2026-10-02 |
| GateLink milestones are `GL0`–`GL9`, renamed from `M0`–`M9` | Plan §8.2. Dated records still say "GateLink M*n*" and mean `GL`*n* |
| L4 declares four unnamed rows: `relay_min_spacing_ms`, `vedirect_stale_s`, `inject_spacing_ms`, `buzzer_enable` | Plan §6.4, the table |
| R-4.3i's gain and envelope rows stay out of L4; finding 2 is settled by renaming | PRD v0.14 changelog |
| The bridge's `kMaxPayloadLen` rises to 2048 | Bridge engineering log, 2026-10-01 |

## Behaviour that changed, and will make older artifacts read differently

- **A crossing holds off the next detection** for `detect_sequence_idle_ms` of clear sensors
  (R-3.2.3f, 2026-11-02). Older logs show a second pulse after a crossing as a new partial.
- **Milestone names.** Before plan v0.18, GateLink milestones were `M0`–`M9`, which the
  specification, the Decision Register and dated briefs still use. `GL`*n* is the old `M`*n*.
  A bare `M`*n* in a GateLink document written from v0.18 on is a measurement.
- **The carrier.** Plan revisions before v0.18 describe an LDO on `EXT_5V`, radio reset on
  G14, and VE.Direct on PORT.A. They were correct for the design of their time and do not
  describe rev 0.3. Any harness or header made to them is wrong.

## Traps that cost real time here

- **A StamPLC on its 12 V supply never appears on a USB-C host port.** It backfeeds 5 V
  onto VBUS. A USB 2.0 hub with USB-A ports works (engineering log, 2026-10-05 and
  2026-10-06).
- **A bridge restart leaves GateLink silent while its `deployed` lever is 0.** The bridge
  then sends no boot `POLL` to 0x01, so it never learns GateLink's `ctx_id` or rolls it, and
  GateLink transmits nothing until an input changes or it restarts. The bench bridge has
  `deployed` = 1 for GateLink since 2026-10-28. Set it again after any `restore_defaults`
  or bridge NVS erase (engineering log, 2026-10-28, *The silence after a bridge restart*).
- **A microSD card over 32 GB will not mount.** The core builds FatFs without exFAT, so
  `SD.begin()` reports `(13) There is no valid FAT volume`. The bring-up image's
  `sd format` makes a FAT32 volume, and only on a card without one.
- **The console holds back the last line of a long command.** It appears with the next
  command's output; send `stat` to flush it. Don't read a missing summary as a hang.
- **Busy-waiting SPI drivers starve IDLE0.** Three tasks sharing the bus lock at priority
  2 on CPU 0 tripped the task watchdog in under 10 s. GL1's board layer meets this too.
- **RadioLib's `begin()` clears DIO1's pull-down.** Set it again after `begin()`.
- **`Serial` is silent on the StamPLC without `-DARDUINO_USB_CDC_ON_BOOT=1`.** Boot ROM lines
  and NimBLE logs still appear, so it looks like it works.
- **That flag makes RadioLib 7.7.1 emit a `#warning`**, which `-Werror` turns into a failed
  build. Use `-Wno-error=cpp` in that one env, as `simnode-xiao-wio` does.
- **The published M5StamPLC package drifts from its GitHub `main`.** Read the installed
  headers under `.pio/libdeps/`, not GitHub.
- **The StamPLC and the XIAO both enumerate as `/dev/cu.usbmodem*`.** The bridge handoff
  identifies the XIAO as "the only `usbmodem` port"; with the StamPLC plugged in, that
  stops being true. The boot banner does not print the MAC; `esptool.py --port <port>
  read_mac` does, and resets the chip.
- **Bus 14 is labelled `CS` and carries BUSY**; NSS is on Bus 16. Expansion board §6.
- **An open DIO1 conductor fails late**, as transmits that never complete, not at
  `radio.begin()`. Plan §4.1 and expansion board §7.1.1.
- **The panel is landscape 240×135**, not the 135×240 its name suggests. GateLink turns it
  180° and insets each line 6 pixels; text at x = 0 is under the bezel.
- **A power cycle on the bench can boot twice.** If `bench.py` reopens the serial port as
  the board comes up, the open resets the chip over USB, and the console shows the second
  boot as `Reset: usb`. A true power cycle removes USB and VIN together.
- **A StamPLC that macOS lists but gives no `/dev/cu.usbmodem*`** needs a replug. The
  USB device shows `!registered, !matched` in `ioreg -p IOUSB` until it does.
- **The root `secrets.h` is production**, since 2026-10-31, and `secrets.sandbox.h` is the bench's. Both are gitignored.
  A firmware build reads only the root file, so every image carries the production master. `bench.py` reads it by
  default too: pass `--secrets secrets.sandbox.h` after `run` for the sandbox broker.
- **Keep USB off the StamPLC when testing the power chain.** With 12 V on, USB carries all but 3.1 mA of the board's
  load.
- **Start a long `bench.py` logger outside any Claude Code session**, with `nohup` or a terminal that stays open. The
  first soak's logger died with its session, 4.3 h early.

## Open, and not closable from here

**Sorted on 2026-12-26 (WD-9)** into defects, things to watch at the gate, and parked items. The engineering log's
WD-9 entry says what left the list and why.

### Defects

**In the firmware**, for the next image:

- **A SET of more than 32 one-byte entries loses its results past the 32nd.** One `CONFIG_ACK` holds 32 at u8, and
  lran-node does not split a SET's answer as spec §7.4.1 splits a readback. Nothing sends such a SET today.
- **The console's `sd` hangs the node when no card is fitted.** There is no watchdog reset, and a USB reset recovers it
  (2026-10-23). A second `SD.begin()` after a failed one is the first suspect.
- **The USB console loses bytes from the middle of lines under load**, about one line in ten. `log 0` shows that the
  queue dropped nothing, so the loss is in the USB CDC path or in `bench.py`.
- **The console's `inject` text is cut at about 48 characters**, so a long script fails to parse.
- **The RTC reads `2049-12-01`** and reports itself set. Nothing on the wire reads it.
- **`boot_count` and `state.json` are not built** (plan §6.4). STATUS sends `boot_count` 0, and HA counts `BOOT` events
  instead (operator, 2026-11-02).
- **The `BOOT` event's `input_bits` is always 0**, because the event is built before `io_task`'s first read.

**In the documents:**

- **Impl Plan §3.2 does not describe the input board as built.** v2.0 follows its Q1 to Q3 stage. The reviewed
  schematic keeps R4 at 10K with a 10K pulldown (Decision Register §3.19).
- **`docs/gatelink/1050-config.md` is not written** (GL2).
- **GateLink PRD V-7 and §4.3.1, and Impl Plan's antenna notes and GL5 row, still name M23 as a check to run.** D28 closed without it on
  2026-12-26. Fix them with the next edit to each.
- **W17 has come due.** D59 set it to close after GateLink deploys: a node that misses every confirming frame of a PHY
  change has no remedy (spec §12.4.4). Until it closes, a PHY change can strand GateLink on settings the bridge has left.
- **The documents and `kPhy` describe the gate's old antenna.** An ALFA AOA-915-5ACM, rated 5 dBi, replaced the 3.0 dBi stick
  on 2026-12-03. PRD R-4.3.1a requires the stick, and §4.3.1's RF path, D1, D33, spec §12.1 and §18.2, and
  `radio_config.h`'s `antenna_gain_dbi10` still name it. On its rating, GateLink is about 2 dB over D33's ceiling. The
  operator accepts the antenna on its reported real gain (engineering log, 2026-12-26). D33 has not been revised, and the
  gain is not measured.
- **PRD R-4.3i's `antenna_gain_dbi` and envelope rows are not built** (M21 handoff items 1–3). They belong in node-common
  and the bridge's block. Until then `tx_power_dbm`'s maximum is the ceiling.

### Watch at the gate

| What | What shows it |
|---|---|
| **A false FIRE at power-up.** One was sent on 2026-12-03, with SAFETY and EXIT on for about 4 s, and the cause is not established | HA's FIRE alert at the next power cycle (WD-24) |
| **SAFETY false trips**, fixed on 2026-12-18 by tightening connections | HA's `lran_2_safety_false_trips` alert |
| **D93 on cold mornings.** Charge inhibit ran nine times by 2026-12-26 | The fault log's `charger:` lines, unread. Whether `0x0200` survives the MPPT losing power is untested |
| **Whether R-6.4b holds against a BMS that refuses charge.** A full pack stood in for one on the bench | `CHARGE_INHIBITED` with `detail` 2 on a cold sunny morning |
| **`0x8D`'s bits for anything but cold**, which `bms_alarms` and `bms_flags` bits 1–5 wait for. The cold records are in hand and not decoded in firmware (`bms-protocol.md` §10) | A pack that stops charging or discharging with no charge inhibit showing. HA's *BMS alarm* alert cannot fire, because GateLink never sends `BMS_ALARM` |
| **Which BMS temperature sensor is which** | A heavy charge or discharge at night (`bms-protocol.md` §10) |
| **The enclosure's summer maxima** (D29, M13) | `sensor.gatelink_enclosure_temperature` |
| **The LoRa link.** Deep fades began on 2026-12-22, and single missed polls rose from about 2 to 5 a day. A marginal connection in the gate antenna's new adapters is the leading suspect, not established. The checks to run, in order, are in the engineering log, 2026-12-26, *The LoRa link since 2026-12-22* | `sensor.gatelink_rssi`. It is a fault if `sensor.gatelink_missed_polls` repeatedly reaches 2 |
| **The BLE link to the pack** (D28 closed on it) | `sensor.gatelink_bms_link_rssi` |
| **The rail and the receiver through gate cycles** (expansion board §11 step 6) | A logged run at the gate, with a console |

The wind-down plan's WD-6 says when to look at the items that no alert announces, and what to read.

**To decode a panic from the gate**, use the ELF in `~/lran-release/41658f4/gatelink/`. It is a rebuild (engineering log,
2026-12-26).

### Parked

**Not established, and harmless so far:**

- Why the direction write in `board_begin()` does not hold. The write in `io_task` does.
- The interrupt-watchdog panic printed `Re-entered core dump!`, and nobody has tried whether such a panic writes a usable
  core dump. A plain `panic` does.
- The StamPLC was silent for 135 s before a replug on 2026-10-08. The bridge's `deployed` default fits the radio's
  silence, but nothing explains the missing USB port.
- Some `bms now` results printed about 13 s after `window now` (2026-10-10).
- The first BMS window after a boot ended `aborted` at about 45 ms, twice, probably on the boot's LoRa traffic.
- Event to MQTT took up to 6 s on the bench, most under 2 s (2026-10-13).
- Why `bench.py`'s keepalive stopped at 08:04 on 2026-11-03. The read timeout recovers from it, tested on a fake broker.
- About 7.7 kΩ of RST pull-up, and the 3.3 V LED that stayed lit from USB. Both were seen on the rev 0.3 board, which is
  no longer fitted.

**Known behavior, accepted or without a planned change:**

- A panic during a pulse holds the relay for about 1 s. The operator left out the GPIO 3 option (2026-11-01).
- The pack matches any `XDZN_001_`, so a second pack in BLE range could be read instead (operator, 2026-11-01).
- A BMS window aborts for the poll's reply about every 3 h, and `bms_retry_s` reads it about 6 s later.
- `ah_drawn` under-counts, so it is a lower bound (operator, 2026-11-02). Why is not established.
- A `COMMAND_ACK` queued at the worst moment of a BMS window keeps about 1.9 s of the bridge's 3 s timeout. A late ACK
  costs one retry and a `DUPLICATE_CACHED`, not a second pulse.
- An SD write holds the SPI bus lock for up to 59 ms, and the radio waits behind it.
- `/log/fault.txt` has no levels, and keeps counters only as periodic lines (PRD v0.27).
- The six PHY rows read `source: override` after `restore_defaults`, with correct values.
- The node's refusals of a bad MAC, a stale `seq` and an unauthenticated Set are host-tested only.
- The BUSY-stuck-high path in `41658f4` has not run on hardware.

**Waiting for a reason to do them:**

- **A leaked node key costs the whole fleet**, because spec §9.1 derives each key from the master and the node ID alone.
  A per-node key generation would contain it. That is a protocol question.
- R-6.4b's 1 V PV margin comes from Victron's SmartSolar manuals, not checked against the 75/15's own.
- GateLink's parameter ranges are approved but not measured (bridge handoff, 2026-10-15).
- `0xEDF4` and `0xEDF2` read 0 on the gate's MPPT, so BF-30's scales for them are not exercised. The simnode's simulated
  MPPT holds 1420 in `0xEDF4`.
- M12's backlight current: `display_mode` 1 against 0. The INA226 cannot read the node's supply, so it needs a meter.
- `bench.py attach` is not tested on Linux. A `BOOT` event during it is the falsifier.
- The MQTT logger is to restart on MCServerMini, and it is not installed yet (WD-7; [logger handoff](../shared/LRAN-MQTT-Logger-Handoff.md)).
- osh-labs' [PR 10](https://github.com/osh-labs/VE.Direct_mppt_arduino/pull/10) and
  [PR 12](https://github.com/osh-labs/VE.Direct_mppt_arduino/pull/12) awaited their second review on 2026-12-25. When
  either merges, update row 5 or D3 of [`osh-labs-deviations.md`](../../lib/vedirect/osh-labs-deviations.md).
- The deferred measurements: M1–M3, M8–M11, M13, M16 and M27. The register says what reopens each one.
- The specification's wording fixes, collected in the wind-down plan's WD-15.

### Closed, and not to be reopened by habit

- **D30** — no co-processor. A direct SX1262 on the carrier is the plan of record, with
  three written triggers for revisiting it (plan §6.7).
- **The carrier design's authority** — the expansion board, operator decision 2026-10-01.
- **HEX is in scope for the first release.** PRD R-3.3e sets its write-authentication
  rule, and the bridge's HEX path is built and accepted at B5. Expansion board §12's open question is answered.
- **D24** — two manual UNLOCK paths, the handheld remote and the panel pushbutton.

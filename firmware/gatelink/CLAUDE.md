# `gatelink` — node `0x01`

**Subordinate to `/CLAUDE.md`.** Everything there applies. This file adds only what is
specific to GateLink's firmware.

**Primary document:** `docs/gatelink/LRAN-GateLink_Node-Implementation-Plan` v0.50, §5
for the architecture and §8 for the milestones.
**Requirements:** `docs/gatelink/LRAN-GateLink_Node-PRD` v0.32.
**Binding protocol:** `docs/shared/LRAN-Protocol-Specification` **v0.19** (`ver = 2`).
**Session state:** `docs/gatelink/HANDOFF.md`. Start there.

## What exists here today

**The L6 skeleton, with GL1's board layer under `io_task` and GL3's protocol node in
`lora_task`.** It boots, clears the relay latch, prints its banner, draws the boot page and
starts the seven tasks of plan §5.2. `io_task` times relay pulses, turns IN1–IN6 into asserted inputs and debounces them,
reads the buttons and sensors, and carries out each gate command's relay sequence.
`app_task` derives the gate block from the debounced inputs: state, hold and its source,
movement cause, and the EXIT/SAFETY direction classifier with the held-open alert (plan
§6.2, §6.3; PRD §3.2). It queues each STATUS and EVENT that a change causes to `lora_task`,
and it plays `inject` scripts, which `io_task` applies below the debounce (PRD R-5.4b).
It also derives low-temperature charge inhibition (PRD R-6.4a, R-6.4b) into spec §7.2.6 bit 3,
from a cold BMS read or, with no fresh read, from VE.Direct alone. From a cold BMS read
alone it asks `vedirect_task` to turn the MPPT's charger off through `0x0200`, which
`vedirect_task` does between `HEX_REQ`s unless `charge_control_enable` is off (D93, PRD
R-6.4f to R-6.4i). It sends FIRE and
`HARD_SHUTDOWN` on IN5's and IN6's edges (D83, PRD G-9, G-10).
`lora_task` runs lran-node's engine on the carrier radio: it announces `BOOT`, answers
`POLL`, `PING`, `ROLL_CONTEXT`, `COMMAND` and `CONFIG`, and sends each `COMMAND_ACK` after
io_task reports the last trailing edge (plan §5.2). `CONFIG` reads and writes lran-config's
`Store`, kept on the microSD as `/config.json` (plan §6.4). The PHY group goes through
lran-node's `PhyTrial` (spec §12.4.2), and the committed group is in NVS, never on the card.
`vedirect_task` reads the MPPT's text blocks into spec §7.2.2's status fields, sets §7.2.6
bit 1 after `vedirect_stale_s` without a block, and carries `HEX_REQ` to the MPPT one
transaction at a time (plan §4.2.4). `bms_task` reads the pack once per `bms_poll_s` under
the LoRa/BLE interlock and fills spec §7.2.3's block (GL5, plan §5.2). `ui_task` runs the backlight per
`display_mode` (PRD R-4.7, D92), which `io_task` applies, and shows VE.Direct, BMS and radio
status lines above the INA226 and LM75 line. `app_task` writes `/ved.log` every `ved_log_s`;
`bms_task` writes a changed `0x8D` reply to `/bms8d.log` (G2). `input_mask` (D90) clears
IN3-IN6 below the debounce, after injection. `log_task` runs a bench console (`relay <1-4> [ms]`, `in`, `gate`, `inject`, `aw`, `aw drive <0|1>`, `aw redir`, `sense`, `sd`,
`beep`, `relayfault [off <n>]`, `file ls`, `file cat`, `file tail`, `radio`, `lran`, `lran ctx new`, `lran ack drop`, `ved`, `ved cpu`, `cfg`, `phy`, `phy reset`, `bms`, `bms now [abort_ms]`, `bms data`, `chg`, `bus <s>`, `wdt [stall|iostall]`, `restart`, `panic`, `hang`), prints the engine's log
lines, and prints the pass counts every 30 s as an `alive:` line. `radio` prints the
driver's counters and its last RadioLib error; `lran` prints the context, frame counts,
refusals and commands, and `lran ctx new` takes a new `ctx_id` without announcing it, for
spec §10.3's resync on the bench, and `lran ack drop` withholds the next fresh
`COMMAND_ACK`, for §9.4's dedup hit; `ved` prints the MPPT snapshot and the VE.Direct counters.
`io_task`'s first pass writes P1's direction register, without which IN5-IN8 never sample
though the register reads back as all inputs (engineering log, 2026-10-24).
`aw` dumps the input expander's registers through `io_task`, `aw redir` writes that
direction register again and reads the inputs back, and `aw drive <0|1>` drives
P1_4-P1_7, the pins IN5-IN8 read through, as outputs and reads the input register back,
which tells an opto-stage fault from an expander-pin one without opening the case
(engineering log, 2026-10-24).
`phy` prints the PHY group on the air, the committed group and the trial's counters;
`phy reset` puts D1's group back and erases the NVS blob, for a bench board left on a
stranded group.
`ved cpu` prints `vedirect_task`'s passes a second, CPU share and longest pass since the
last `ved cpu`, split by whether `bms_task`'s BLE window was open, then starts a new count.
`bms` prints how windows ended, their length and abort latency, the interlock's counters,
the heap, the `/bms.log` lines written and failed, and `bms_task`'s free stack. Each window
appends one line to the card's `/bms.log` (plan §6.4); `bms now` runs a window at once, and with `abort_ms` asks it to end that far
in; `bms data` prints the last decode as `wattcycle-reader` lays it out. `chg` prints the
charge-inhibited indication, its source, the path deciding it and the thresholds, then
D93's charger: the mode read, what it wants and its write counts. `cfg` prints the card's state
and what boot read from `config.json`. `bus <s>`
is GL1's SPI test. `wdt` prints the task watchdog's timeout, and `wdt stall` parks
`app_task` unfed, so the watchdog resets the chip and the next banner reads
`Reset: task_watchdog`. The other bodies are stubs.

| File | What it holds | Native? |
|---|---|---|
| `main.cpp` | Boot, banner, task start. **The only file that includes `secrets.h`**, for `LRAN_GATELINK_NODE_KEY` alone | no |
| `tasks.{h,cpp}` | The task table and its invariants | yes |
| `task_runtime.{h,cpp}` | Static task creation, `io_task`, `lora_task`'s node, the bench console in `log_task`, and the stub bodies | no |
| `gatelink_app.{h,cpp}` | GateLink's lran-node application: spec §8.1 commands to K1–K4, status and event bodies, PING echo, `HEX_REQ` to `vedirect_task` | yes |
| `gate_state.{h,cpp}` | `app_task`'s gate state, hold and its source, and movement cause, from IN1–IN6 | yes |
| `detect.{h,cpp}` | `app_task`'s direction classifier, held-open alert and their pushes; the shared `event_id` counter | yes |
| `inject.{h,cpp}` | Input injection scripts and the named bench scripts | yes |
| `config_store.{h,cpp}` | The configuration: lran-config's `Store` over the node-common and GateLink blocks, and `SdPersist`, its microSD `Persist`, with `config.json`'s reader and writer | yes |
| `charge_inhibit.{h,cpp}` | `app_task`'s charge inhibition: the BMS path, the VE.Direct inference and their pushes | yes |
| `charger_control.{h,cpp}` | D93: whether the charger should be off, and `vedirect_task`'s Gets and Sets of `0x0200` | yes |
| `alarm_watch.{h,cpp}` | `app_task`'s FIRE and hard-shutdown edges and their pushes | yes |
| `mppt_error_watch.{h,cpp}` | `app_task`'s VE.Direct `ERR` changes and their pushes (D86) | yes |
| `ah_drawn.{h,cpp}` | `app_task`'s PRD R-6.4c count, `ah_drawn_dah` in schema `0x13` (D82) | yes |
| `bms_link.{h,cpp}` | `bms_task`'s logic: spec §7.2.3's block from a read, the replies that end a BLE window, the interlock's decision, and each window's `/bms.log` line | yes |
| `bms_client.{h,cpp}` | One BLE window: controller up, scan, connect, handshake, `0x8C`, controller down | no |
| `ble_interlock.h` | The radio's half of the LoRa/BLE interlock; `task_runtime.cpp` holds the lock | no |
| `ved_link.{h,cpp}` | `vedirect_task`'s logic: the text cache scaled into spec §7.2.2, staleness, and one HEX transaction with its Get retry | yes |
| `file_dump.{h,cpp}` | The `file` command's CRC and tail, and the fault log's paths and lines | yes |
| `roll_entropy.h` | True-entropy words held for a roll's `ctx_id` (D87) | yes |
| `ui_pages.{h,cpp}` | Panel text, and the node key's status | yes |
| `board_stamplc.{h,cpp}` | The board layer over M5StamPLC: relays, inputs, buttons, buzzer, sensors, RTC, panel, microSD | no |
| `spi_bus.{h,cpp}` | The one SPI lock (plan §5.2) | no |
| `gate_io.{h,cpp}` | Relay pulse timing, the command sequencer and input debounce, with time passed in | yes |
| `radio.{h,cpp}` | The SX1262 driver: receive, spec §12.3 media access, transmit, the §12.4.2 retune, and GL1's sync-word probe | no |
| `nvs_blob.{h,cpp}` | The committed PHY group in NVS, `PhyTrial`'s `BlobStore` | no |
| `board_profile.h` | The carrier's radio as a `RadioPins` value, for the header board (p-6379), and the VE.Direct UART pins | yes |
| `bringup.cpp` | The GL0 bring-up console, built only by `gatelink-bringup` in place of `main.cpp`. `cad [rx]` times one channel scan. `ved` reads VE.Direct text and runs read-only HEX; `ved edges` finds a crossed harness | no |

Every other file in plan §5.3's module map arrives with the milestone that fills it.
**The carrier carries the header board, not the Kit** (operator, 2026-10-05). The Kit's
pins on the header board give a carrier that never answers.

## Build and test

```bash
pio test -d firmware/gatelink -e native        # task table, boot page, pulse, sequencer, GateLinkApp, VedLink, BMS block, charge inhibition, alarm edges, config store, gate state, detection, injection
pio run  -d firmware/gatelink -e gatelink      # target; the production image, from the root secrets.h
pio run  -d firmware/gatelink -e gatelink-sandbox  # bench image, from secrets.sandbox.h
pio run  -d firmware/gatelink -e gatelink-bringup  # GL0 console; no secrets.h
python3 tools/checks/io_task_never_blocks.py   # R-5.2a, plan §5.2
python3 tools/checks/node_holds_no_master.py   # plan §6.8
```

**The target build needs `LRAN_GATELINK_NODE_KEY` in the root `secrets.h`.** A copy made
before L5 lacks it, and `main.cpp` stops the build with a message naming the fix:

```bash
python3 tools/provision/node_key.py
```

It prints one `#define` to paste into `secrets.h`. Never paste it anywhere else.

## Rules specific to this firmware

- **`main.cpp` never names the master.** GateLink holds its own derived key (plan §6.8).
  `node_holds_no_master.py` fails CI if any code or build flag here names it.
- **`io_task` waits on nothing but `vTaskDelayUntil`.** No lock, no queue timeout, no
  `Serial`. `io_task_never_blocks.py` reads its body.
- **Only `io_task` touches the internal I²C bus** once tasks run: relays, inputs,
  buttons, INA226, LM75 and RTC. M5GFX locks each transaction with `portMAX_DELAY`, so a
  second user could stall `io_task`.
- **`board_relays_off_early()` is the first call in `setup()`** (PRD R-3.5j). The relay
  expander does not reset with the ESP32.
- **Only `log_task` writes to `Serial`.** A full USB CDC buffer blocks the writer.
- **The native `build_src_filter` is the seam.** A file that moves across it is a visible
  edit to `platformio.ini`.
- **A period an operator may need to change is a parameter.** `tasks.cpp` names the
  `lran-config` row (`input_poll_ms`, `bms_poll_s`) rather than a number.
- **A task reads a parameter through `live_param()`**, each pass, never into a `const` at
  task start. lora_task publishes each effective value there when it applies a `SET`.
- **`config.json` is written whole, from the `Store`.** A failed write marks the store dirty,
  and every answer then says `APPLIED_NOT_PERSISTED`. The next `CONFIG` or readback to reach
  the store while the card is unusable makes lora_task remount it and rewrite the file. There
  is no timer: with no card a mount attempt holds the SPI bus for about 1 s. Removing the
  card is detected only through a failed write.

## Traps

- **VictronConnect holds the StamPLC's serial port** while it runs: it opens every serial
  port it finds, and the upload fails as busy. Quit it before flashing.
- **NimBLE's callouts must stay on `esp_timer`** (`platformio.ini` says why). On FreeRTOS
  timers, cycling the controller every poll panicked the timer task.
- **A task's stack lives in two places**: its row in `tasks.cpp` and its array in
  `task_runtime.cpp`. If they disagree, `start_tasks()` skips the task, and only the banner's
  `Tasks: 6 of 7 started` says so.
- **Opening the port with pyserial resets the board.** `bench.py attach` does not, on macOS.
- **`Serial` is silent without `-DARDUINO_USB_CDC_ON_BOOT=1`**, while boot ROM lines still
  appear. The flag is set; do not remove it.
- **The StamPLC and the XIAO both enumerate as `/dev/cu.usbmodem*`.** Read the banner, and
  pass `--upload-port`.
- **The panel is landscape 240×135, turned 180° because GateLink mounts the StamPLC upside
  down.** The case's bezel covers the left edge, so each line starts 6 pixels in and holds
  19 characters at text size 2.
- **Read the installed M5StamPLC headers under `.pio/libdeps/`**, not GitHub.
- **With the 12 V supply on, the StamPLC's USB does not enumerate on a USB-C host port.**
  The board backfeeds 5 V onto VBUS. Go through a USB 2.0 hub with USB-A ports
  (engineering log, 2026-10-05).
- **GPIO 3, the LCD's reset, also holds both IO expanders in reset.** After a chip reset
  nothing answers at 0x43 or 0x59 until it is driven high (engineering log, 2026-10-06).
- **USB VBUS keeps the StamPLC running with the 12 V off.** Unplug USB to power-cycle it.
- **A radio that resets on TX or CAD looks like a firmware hang.** `begin` succeeds, then the
  first `tx` or `cad` gets no DIO1 edge and every later command fails with -707 or
  `WRONG_MODEM`. It was the expansion board's power (engineering log, 2026-10-07). Run the
  bring-up image's `tx` and `cad` before debugging the driver.
- **`SPI.begin(7, 9, 8)` before `M5StamPLC.begin()`.** Otherwise `SD.begin()` starts the
  bus on the board definition's defaults, G11–G13.

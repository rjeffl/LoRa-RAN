# `gatelink` — session handoff

**Written 2026-10-24 by the new-hardware bringup session.** It benched the replacement
StamPLC, the new MOSFET input board, the new SD card and the changed VE.Direct connector.
It also found why IN5–IN8 never read: P1's direction register must be written before those
pins sample. `io_task` now writes it, and all six inputs read.

**Two follow-up sessions the same day** found that the original StamPLC's IN5–IN8 read
too, and then settled D77 as **D83: GateLink deploys on six inputs.** IN5 and IN6 are read,
FIRE and `HARD_SHUTDOWN` go out on their edges, and R-3.5i passed on the air.

**Updated 2026-10-25 by the bench-soak session.** The first soak ran 24 h through the
real power chain, and GateLink did not reset (engineering log, 2026-10-25, *Bench soak,
24 h*). A follow-up session fixed `bench.py`'s keepalive, put wall-clock times in its log
and marked retained messages, and GateLink now writes each BMS window's outcome to the
card's `/bms.log`, flashed at `1049387` from the Mac.

**Updated 2026-10-26 by the soak's second-run session.** The second run ran 19.2 h from the
Kubuntu laptop, and GateLink did not reset again (engineering log, 2026-10-26, *Bench soak,
second run*). The BMS missed five windows, and two of them took the battery unavailable at
the bridge. A later session read `/bms.log`: each miss was a window the poll's reply
aborted, and `bms_retry_s` now retries an aborted window once.

**Updated 2026-10-26 by the M14 and NimBLE session.** M14 closed on the MPPT's own history,
ten days on the gate's 50 W panel (engineering log, 2026-10-26, *The MPPT's history*). The
forced-abort panic was a queued NimBLE timer event zeroed at de-init. `5fd1509` drains the
host queue first, and 100 forced aborts then ran without a panic (engineering log,
2026-10-26, *The NimBLE abort panic*). **The gate goes back into service now**, taking the
MPPT and the pack off the bench. The remaining soak work waits for a final soak before
deployment (operator, 2026-10-26).

**Updated 2026-10-27 by the final-soak session.** The final soak ran 12 h from the Mac with
the MPPT and the pack back on the bench, and GateLink did not reset (engineering log,
2026-10-27, *The final soak*). All seven aborted BMS windows on the card read on their
retry 6 or 7 s later, and the battery never went unavailable. The drain timeouts were not
read then: no console was attached, and the power-down to take the card out cleared them.

**Updated 2026-10-27 by the D81 session.** `CHARGE_INHIBITED`'s `detail` names the deciding
path, and both values were seen on the air: 2 from VE.Direct with the real MPPT, 1 from the
BMS emulator (engineering log, 2026-10-27, *D81 on the air*). R-6.4b's PV power test could
never hold, because a battery taking nothing leaves PPV at 0 W. PRD v0.23 tests PV voltage
instead, by operator decision (engineering log, 2026-10-27, *R-6.4b's PV power test*).

**Updated 2026-11-01 by the firmware-freeze session.** The deployment brief's F1–F9 are built
or decided, and so are R-5.4e's fault log and the `file` command (engineering log, 2026-11-01).
The bench image is `gatelink-sandbox`.

**Updated 2026-11-01 by the bench-readiness session.** The MPPT and the pack are connected on
the bench, and GateLink reads both. The session took R-6.4c's baseline, 98.9 Ah, and handed the
night's setup to the operator (engineering log, 2026-11-01, *R-6.4c's overnight check*). It
changed no firmware and did not start B3.

**Updated 2026-11-02 by the morning-read session.** The BMS counted 0.1 Ah across 19.3 h on
GateLink's load alone, against about 0.8 Ah expected, so `ah_drawn` is a lower bound by
operator decision (PRD v0.28; engineering log, 2026-11-02). GateLink did not reset. The panel
went on under heavy overcast and could not start the charger, so B1 waits for sun. H12's
checks run first (`docs/ha/HANDOFF.md`).

**Updated 2026-11-02 by the production-readiness session.** The operator cleared the items before
B3 (engineering log, 2026-11-02, *What stands before B3*). B3 no longer waits for sun, and
the production broker accepts the login.

**Updated 2026-11-02 by the B3 session.** The bridge and GateLink run production images of
`cb1be00`, flashed over USB, on the production broker. Their link authenticates, the operator found
production HA correct, and the card is cleared (engineering log, 2026-11-02, *B3*).

**Updated 2026-11-03 by the B3-soak review.** GateLink ran the production image for about 16 h without
a reset, but the charger never started, so charging has not run on this image (engineering log,
2026-11-03, *The B3 soak*). `bench.py` no longer hangs on a silent broker.

**Updated 2026-11-03 by the input-mask planning session.** The operator decided that a way to disable
IN3 to IN6 goes in before deployment, after a review of what else the next images need (engineering
log, 2026-11-03, *An input mask goes in*). It changed no firmware.

**Updated 2026-11-03 by the soak-close session.** The B3 soak closed at about 19.5 h with no reset, and
the charger never started. The operator set a new plan of record, D89 to D91: GateLink deploys on the
repaired v1.1 input board, and a PCB, now v2.0, follows in parallel (engineering log, 2026-11-03, *The B3 soak
closes*). The gate goes back into service with the MPPT and the pack, and the bridge and GateLink go offline
until the firmware is ready.

**Updated 2026-11-03 by the firmware-revision session.** M27's in-circuit test found Q1's and Q3's gates leaking, so
Q3 now comes out with Q1 (engineering log, 2026-11-03, *M27's in-circuit test*). The operator accepted the review's
list of what the next images carry (engineering log, same date, *The firmware revision review* and *The operator
accepts the review*). It changed no firmware.

**Updated 2026-11-04 by the input-board v2.0 session.** The PCB is now v2.0, and its schematic passed review and is in the
repository (engineering log, 2026-11-04). The PCB is not designed, and this changes nothing on the repaired v1.1 board.

**Updated 2026-11-11 by the D92 session.** The operator chose a temporary deployment with no input board (D92). The
session built D90's `input_mask`, PRD R-4.7's display with `display_mode`, the panel's status lines, G2's `0x8D` record,
`/ved.log` and the bridge's B2, flashed both boards and started a soak (engineering log, 2026-11-11).

**Updated 2026-11-11 by the soak-start session.** The overnight power-chain soak is running, logged over MQTT
alone, and the mask held across a true power cycle (engineering log, 2026-11-11, *The power-chain soak starts*). It
changed no firmware.

**Updated 2026-11-12 by the soak-close session.** The power-chain soak closed at 21.4 h with no reset, no missed
poll and VE.Direct never stale, but two BMS windows produced no reading, and one took the battery unavailable for a
minute (engineering log, 2026-11-12). The card read then found both were failed BLE connects, which the firmware
did not retry (engineering log, 2026-11-12, *The card read*). By operator decision, `572717b` retries a failed connect
once, and GateLink runs it, flashed over USB.
The operator then set out the deployment's plan (engineering log, 2026-11-12, *The temporary deployment's plan*):
the bridge, the pack, the MPPT and GateLink are powered down for the move, and GateLink is next online at the gate.

**Updated 2026-11-12 by the at-gate session.** GateLink is at the gate and online since 14:38 EST. HA's gate state is wrong
for two reasons: IN1 and IN2 are wired to the relays' NC contacts, which inverts them against the firmware, and the
1050's OUT1 function is disabled after it lost part of its programming, with one programming button dead (engineering
log, 2026-11-12, *At the gate*). The operator chose to rewire to NO. The FIRE and hard-shutdown automations are off.

**Updated 2026-11-24 by the v2.0 bench session.** The first v2.0 expansion board passed all three bring-up phases
on the spare StamPLC, with the Wio and the shifter fitted (engineering log, 2026-11-24, *phase 1* and *phase 2*). The
sandbox pair linked on 915.0 MHz while the production bridge stayed up, and production HA saw nothing from it. +5V
reads 4.94 V and +3V3 3.26 V under load. With the Wio fitted, the spare's watchdog loop stopped, so the missing radio
caused it; the stuck-BUSY fix stays under *Open*. No firmware changed.

> **This file goes stale, and it is rewritten rather than annotated.** It records *session
> state and next actions*, nothing else. That is what separates it from the engineering
> log, which is a dated record and is only ever appended to. Where this file disagrees with
> the documents below, they win. GateLink's is [`engineering-log.md`](./engineering-log.md).

## Start here

> **The project is winding down to a dormant state (operator, 2026-12-21).** Start each
> wind-down session from [`LRAN-Wind-Down-Plan`](../shared/LRAN-Wind-Down-Plan.md), and open
> it with `Continue from docs/shared/LRAN-Wind-Down-Plan.md: WD-<n>.` The plan's tasks,
> WD-1 to WD-23, include rewriting this section for dormancy (WD-8). The queue below predates
> the plan.
>
> **This section was written on 2026-12-03, before GateLink returned to the gate.** GateLink
> has run there since that day. The engineering log's entry of 2026-12-26 records what each gate-visit
> step below did, so the list is history, not a queue. GL6, GL7 and GL8 are accepted with exceptions;
> the plan's WD-24 holds the untested fire and hard-shutdown paths.

**A session does one task group, and reads only what that task needs.** Open it with one
of these lines, then read this section and the sections the table names:

```text
Continue from docs/gatelink/HANDOFF.md: task L<n>.
```

**Updated 2026-12-03 by the return-to-gate session.** GateLink is ready to go back to the gate. The production unit is
on the bench with the v2.0 expansion and input boards, the MPPT and the pack, and the gate is down. GateLink runs
`41658f4`, flashed over USB, and the bridge `e00c7b0`. **D92 has ended** (Decision Register §3.20): `input_mask` is
0, and `automation.lran_1_fire_asserted` and `automation.lran_1_gatelink_hard_shutdown` are on in production HA. D93's
charger control is unchanged: `switch.gatelink_charge_control_enable` reads on, and GateLink's own write to off has
not met a cold pack (engineering log, 2026-12-03).

### The next session: GateLink, the MPPT and the pack at the gate

Open it with `Continue from docs/gatelink/HANDOFF.md: the gate visit.`
[`LRAN-GateLink-Deployment-Brief`](../shared/LRAN-GateLink-Deployment-Brief.md) orders the at-gate sequence.

**Settled on the bench, 2026-12-03** (engineering log, 2026-12-03, *Before the return*):

- **Input board v2.0** passed the operator's bench test before fitting. On GateLink, IN3 to IN6 each switched their
  own bit, and Q4's gate read 0 V open and 6.58 V from 13.12 V. That 13.12 V sent a real `HARD_SHUTDOWN`, and HA's
  automation sent its notification.
- **Expansion board v2.0** is fully functional, by the operator's report. Its rails, radio control, TX and RX passed
  on the spare StamPLC, and VE.Direct in hard loopback. On the production unit, J12's 12 V reaches the 5 V buck, J10
  drives the Wio, J7 reads the MPPT, and R1 is fitted and its value confirmed. The ring-outs were not measured one by
  one.
- **D92 ended.** IN3 to IN6 report from this boot on.
- **The BUSY-stuck-high fix is in `41658f4`.** The normal path passed after the flash. The stuck path has not run on
  hardware.
- **The drives holding the production master are encrypted** (operator).
- **The v2.0 soak is deferred.** The proposal stands that the first days at the gate are a live soak, on the bench
  soak's pass criteria plus charging, IN1 and IN2, and the gate commands. Not decided.

**At the gate, in daylight, in this order:**

1. **Watch for a FIRE or `HARD_SHUTDOWN` event at the first boot on the 1050's wiring.** With the mask at 0 and both
   automations on, a miswired input fires production automations. `raw` holds the opto levels: IN3 to IN5 read 1 at
   rest, and IN6 reads 1 only while the 1050's alarm drives 12 V. On the bench, 12 V on IN6 at rest would have sent
   `HARD_SHUTDOWN`.
2. **Read `switch.gatelink_relay_dry_run`** after every power cycle, before pressing anything. It is RAM only, and it
   read `false` after the flash.
3. **Move IN1 and IN2 from the relays' NC to NO**, common on GND and `EXCOM_COM` on +12 V (Impl Plan §3.2). Then a
   closed, idle gate reads `closed`, and a full cycle reads `moving` while OUT2 is energized. D92's falsifier for
   IN1 and IN2 is read here.
4. **Restore OUT1 as OPEN on the 1050**, which needs the dead programming button repaired or the board replaced. Until
   then IN1 reads 0, so a gate counting down reads `moving`, and **a held-open gate reads `closed`**.
5. **At GL2, read Q4's off state on the 1050** with its alarm off: its gate under 0.8 V (Input Board v2.0 brief,
   *First-board checks*), and IN6's J3 pin 2 to ground (*The next job*). On the bench, open, it read 0 V.
6. **Connect the panel.** Charging has never run on the current images.
7. **Read the first BMS windows' `/bms.log` lines.** At the gate, `572717b`'s connect retry read 20 times in 22
   (engineering log, 2026-12-03, *The card's logs*). The operator noted a slow first BMS read on 2026-12-03, probably
   an `end=no_answer`.
8. **D93's first cold morning:** `chg` and the fault log's `charger:` lines, and whether `0x0200` survives the MPPT
   losing power.

**The MQTT logger on the HA host Mac is stopped.** It ran from 17:48 EST 2026-11-12 into
`~/lran-soak/2026-11-12-gate/bench.log`, lost its route to the broker by 08:54 EST 2026-11-16, and the operator
killed it with `pkill` the same day. That Mac never sleeps, so a restart needs no `caffeinate`. On that
Mac, production ha-mcp is registered only for the `mc-home-assistant` project, so a LoRa-RAN session calls it
over HTTP or registers `ha-prod` at user scope first.

| Tier | Task | Read |
|---|---|---|
| 3 | **HA reads `input_mask`**: built, and on production since 2026-11-11. With the mask at 0, IN3 to IN6 report | `docs/ha/HANDOFF.md`, *The next job* |
| 3 | **An MQTT logger on an always-on machine**, the HA host Mac: `bench.py run --mqtt` through the live soak. HA's recorder keeps entity states for 31 days on production; the log keeps every message, `rxlog` and `boot_time` included. Operator's call whether it is worth it | `tools/bench/README.md`; engineering log, 2026-11-12 |
| 4 | **The at-gate sequence and the proposed live soak**, on the v2.0 boards | brief, *At-gate sequence* |
| 4 | **The charge-inhibit close-out**: the first gate run logged five `CHARGE_INHIBITED` events, now in `data/`. Read them against `/ved.log` and `/bms8d.log`, and PRD R-6.4a and R-6.4b. `/ved.log` was not dumped | PRD R-6.4; engineering log, 2026-11-11 and 2026-12-03, *The card's logs* |
| 3 | **D93 at the gate**: the first cold morning's `chg` and fault-log `charger:` lines, and whether `0x0200` survives the MPPT losing power | PRD R-6.4f to R-6.4i; Decision Register §3.21; engineering log, 2026-12-03 |

**Keep the removed Q1, Q2 and Q3 for M27's remaining tests**
([`LRAN-Input-Board-v2.0-Brief`](./LRAN-Input-Board-v2.0-Brief.md), *Tests that could narrow the cause*).
**M12's backlight current** is still unmeasured: `display_mode` 1 against 0, read on the INA226 line.

**The first real `ah_drawn` is at the gate** (operator, 2026-11-02). A BMS read while charging is
active sets its reference, and the field then reads 0 on `battery/state`. After charging, it
counts up once the BMS's capacity falls a 0.1 Ah step. It has only ever been sent as `UINT16_MAX`,
and a bug there costs a USB reflash at the gate.

### The soak's setup

The operator chose this on 2026-10-24: the gate is already down, the MPPT runs from a
30 W panel, and the Mac cannot stay attached.

- **Keep USB off the StamPLC during the soak.** With 12 V on, USB carries all but 3.1 mA of
  the board's load, so a soak with USB attached does not test the power chain. Flash it
  over USB, then unplug. A cable with VBUS cut, through the USB 2.0 hub, would keep the
  console without powering the board; that is the only way to catch a panic's backtrace.
- **The `BOOT` event names the reset cause** (`reset_cause()` in `task_runtime.cpp`), so
  an unplanned panic, watchdog or brownout reset shows in the MQTT log without a console.
- **The bridge goes on its own USB supply, and the simnode is unplugged**, so GateLink
  is the only node on the air.
- **The pack charges through M7's warm harness section.** At 30 W that is about 2.3 A, or about
  1.2 W in the 0.22 Ω. The fix is still owed before a larger panel.
- **Log with `bench.py --dir <soak dir> run --mqtt`** (`--dir` goes before the
  subcommand). Its lines lead with wall-clock time, and `<retained>` marks a message the
  broker replayed. Add a `--port` only for a board whose console is attached without
  powering it. Against the sandbox broker, pass `--secrets secrets.sandbox.h` after
  `run`. The root `secrets.h` is production from 2026-10-31, and `bench.py` reads it by
  default. The operator copies both files into that checkout.
- **Start the logger outside any Claude Code session**, with `nohup`, `systemd-run --user`
  or a terminal that stays open. The first run was a session's background task, and it was
  killed when that session ended, 4.3 h before the 24 h mark.
- **Read the card's `/bms.log` after the soak**, one line per BLE window, for why each
  missed poll ended. The `bms` line counts lines written and failed.
- **Read the RAM counters with `bench.py attach`**, which does not reset the board on
  macOS. `/bms.log` also carries the drain counters now.
- **Watch for:** any `BOOT` after the first, and a steady STATUS rate. Watch for BMS
  misses, with `/bms.log` naming how each ended. VE.Direct should never go stale; note the
  overnight ΔSOC.
- **Build from a clean tree**, so the banner does not read `-dirty`. OTA uploads are the
  operator's. Quit VictronConnect before the USB upload.

**The cleanup the task produced is part of the task.** Close the session by committing,
pushing and opening the PR. Merge it once the operator accepts it, then rewrite this
section and *The next job*.

## The next job, in one place

**GL3 is done, R-3.5i included** (engineering log, 2026-10-24, *D83*). State derivation, hold sources,
direction, partial traversals and the held-open alert passed on the air (engineering log,
2026-10-13). GL6 confirms them against real gate cycles, after GL2.

**Low-temperature inhibition is built, and both paths passed on the air**: the BMS path
through the emulator's `bms temp`, and the VE.Direct path, R-6.4b, through the real MPPT
with a full pack standing in for a refusing one (engineering log, 2026-10-14 and
2026-10-27). Each onset's `detail` names its path (D81). R-6.4b tests PV voltage since
PRD v0.23. Its three thresholds are rows `0x1043`–`0x1045`
again, settable from HA, and passed on the air (engineering log, 2026-10-15). The bridge
shows the indication while VE.Direct is down since the same date (bridge engineering log).

**Tier 2's soak has run three times, for 24 h, 19.2 h and 12 h**, through the MPPT, the
pack and the StamPLC, with the radio, VE.Direct, BMS polls and SD writes all active.
GateLink reset in none of them, so GL5's timer-task panic did not recur in about 55 h. The forced-abort
panic of 2026-10-26 is fixed in `5fd1509`, and the timer-task panic may share its cause,
not checked (engineering log, 2026-10-26, *The NimBLE abort panic*). `/bms.log` explained the BMS misses: each was a window the poll's reply
aborted (engineering log, 2026-10-26, *`/bms.log` read*). In the final soak `bms_retry_s`
read each such window 6 or 7 s later (engineering log, 2026-10-27, *The final soak*).
The 2026-11-11 power-chain soak on the D92 images ran 21.4 h without a reset, but two windows produced no reading at
all: each was a failed connect, which gets no retry (engineering log, 2026-11-12, *The card read*).

**The MPPT's battery harness is fixed, and B1 is closed with no measurement** (operator,
2026-11-02). The new harness is a DIN splice block with wire sized for the loads and integrated
breakers and fuses.

**Done: IN6's off state.** At the gate, the 1050's alarm output read 0 V, not driven and connected to the input board, so
Q4's gate is inferred to be at 0 V. The board's inputs cannot be reached once the enclosure is closed (engineering log,
2026-12-26, *Correction*).

**At the gate, each needing its own visit:** GL2 (the 1050 powered; confirm K3 and K4 wake
it on Radio Open and Close), M23, GL6, then GL7. The bridge handoff carries the bridge and
Home Assistant work that has to be ready by the install visit.

**At GL7, check that `RELEASE_HOLD` (K2) releases a `keypad_fire` hold.** HA's "Hold gate
open" switch shows a keypad hold as on, and turning it off sends `RELEASE_HOLD` whoever set
the hold (PRD §7.1). The brief of 2026-10-28 put this check in GL6, but GL6 runs with the
relays disconnected, so K2 cannot act until GL7.

The node's refusals of a bad MAC, a stale `seq` and an unauthenticated Set are host-tested
only, because the bridge always sends a valid MAC and resets `seq` itself.

## What the last session established

- **The silence after a bridge restart was the bridge's `deployed` lever for GateLink, at
  its default of 0** (D61, spec §16.5). With it at 0 the bridge sends no boot `POLL` to
  0x01, so it cannot roll GateLink's context, and GateLink sends nothing until an input
  changes. With it at 1, the roll completed about 3 s after a bridge reset. No firmware
  changed (engineering log, 2026-10-28, *The silence after a bridge restart*).
- **The bench bridge now has `deployed` = 1 for GateLink**, persisted. The bridge marks
  GateLink offline when GateLink is unpowered.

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

## Read these, in this order

| # | Document | Why |
|---|---|---|
| 1 | **this file** | where things stand, and what to do next |
| 2 | [`LRAN-GateLink_Node-Implementation-Plan`](./LRAN-GateLink_Node-Implementation-Plan.md) §5 and §8 | the architecture and the task list. Read §2–§4 only for a hardware or interface task |
| 3 | [`doc-findings`](./doc-findings.md) | the PRD and register defects still open; a task that touches one fixes it |
| 4 | [`gatelink-expansion-board`](./gatelink-expansion-board.md) | the carrier. Needed from GL0 on, and for anything that names a pin |
| 5 | [`LRAN-GateLink_Node-PRD`](./LRAN-GateLink_Node-PRD.md) | requirements by identifier, when a task cites one |

## Where things stand

| | |
|---|---|
| Branch and merge state | **Not written here — it cannot be kept true.** Run the commands in *Git state* |
| Done | Plan v0.41. The PHY trial, on the air 2026-10-13. L1, L2, L3, L4, L5, L6, L7, the split readback, the document amendments. GL0. `wattcycle-reader` M0–M8 (its own milestones) |
| In progress | GL1: done; PRD v0.18 drops R-3.5j's brownout leg. GL3: BOOT, the roll, polls, PING and the command path pass on the air, dedup and resync included, the task watchdog arms and fires, CONFIG passes with the card and without it, and every reset cause the bench can produce passes against spec §10.7, and state derivation, direction and the held-open alert pass by injection on the air. R-3.5i passes on the air (2026-10-24). GL4: every criterion passes, M14 included (2026-10-26). GL5: `bms_task` reads the pack, the window and abort latency are measured, `bms_window_max_ms` is set, M7 is closed, `vedirect_task`'s CPU share beside NimBLE is measured, and low-temperature inhibition passes on the air by the BMS path; M23, the VE.Direct path on the air and `0x8D` remain |
| Not started | GL2, GL6–GL9 |
| Queue | The rest of §8.1, in any order |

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

**On 2026-12-03 GateLink is on the bench with the v2.0 expansion and input boards, ready to return to the gate**
(*Start here*). The table below predates the v2.0 boards and describes them as they last ran.

| Device | Called here | Told apart by | Firmware / env | Stored state | Current state |
|---|---|---|---|---|---|
| M5Stack StamPLC (K141) | **the StamPLC** | DIN case with screw terminals and a colour LCD; nothing else in the fleet looks like it | **The original unit, MAC `50:78:7d:cd:c9:94`**, on `firmware/gatelink -e gatelink` at `cb1be00`, flashed over USB from the Mac on 2026-11-02, B3's production image. The replacement, MAC `ac:a7:04:03:52:0c`, ran the new-hardware bench work at `aaf87e8`. The node key is derived from the master and node ID `0x01`, not the MAC, so one image serves either board | A microSD card the board mounts, cleared of bench files at B3, with `/config.json` holding `{}`, so no overrides (`file cat`, 2026-11-02). It also lists `log/` and the Mac's `.Spotlight-V100/`, `.Trashes/` and `.fseventsd/`, which the operator could not delete from macOS | On the operator's workbench with the carrier fitted, VIN on the pack through the production harness, and USB attached (operator, 2026-11-02). **Inputs tied to their inactive state for live testing.** IN1–IN4 wired sinking: COM at +12 V, an input to GND to energize it, IN3 and IN4 on GND for idle. **IN1–IN6 read** since the direction-register fix (engineering log, 2026-10-24); the firmware reads all six (D83). At `/dev/cu.usbmodem1101` on 2026-11-02. The expansion board's power fault was fixed that day |
| XIAO ESP32S3 + Wio-SX1262 **Kit** (p-5982) | **the XIAO Kit** | XIAO with a B2B-connected module; the only board with that stack | `firmware/simnode -e simnode-xiao-wio`. The bridge's handoff owns it as the target-radio simnode | A committed PHY group in NVS (the bridge handoff's *Hardware state*) | Borrowed from the bridge bench. `/dev/cu.usbmodem2101` on 2026-10-02, flashed with the split-readback simnode image, `f1` in `ROLE_GATELINK`. Proves the Wio's radio configuration, **not** the carrier's wiring |
| Wio-SX1262 for XIAO **header board** (p-6379) | **the carrier's module** | 2.54 mm headers, no XIAO attached | — | — | **In hand and seated in the carrier** (operator, 2026-10-05) |
| Carrier (expansion board rev 0.3) | **the carrier** | Perfboard on a right-angle 2×8 header | — | — | **Built.** Rails clean and netlist buzzed out, by operator report on 2026-10-05; antenna connected. J4 built as a 2×2 header, and the VE.Direct harness to the gate's MPPT fitted and corrected on 2026-10-08 |
| Heltec WiFi LoRa 32 V3 | **the simnode Heltec** | OLED on the board, USB-UART bridge (`/dev/cu.usbserial-*`) | `firmware/simnode -e simnode-heltec`, with the L7 BMS emulator and `bms temp`, flashed 2026-10-14 at `a49a90a` | The bridge handoff's *Hardware state* | `/dev/cu.usbserial-4` on 2026-10-02. The bridge handoff owns the board. The emulator is off at boot; `bms on 49A1` starts it for `wattcycle-reader` |
| MPPT 75/15 (PID `0xA075`, FW 175), WattCycle pack, Nice/Apollo 1050 | the installation | At the gate, ~87 m | Charger settings saved from VictronConnect, 2026-10-08; as configured, [`mppt-config.md`](./mppt-config.md) | The 1050's programming, to be recorded in `docs/gatelink/1050-config.md` at GL2 | The 1050 at the gate. The MPPT and the pack are connected on the bench (operator, 2026-11-01). A 30 W panel is on the MPPT (operator, 2026-11-02). They stayed there through B3. Not yet rewired or reprogrammed (GL2) |

**A wrong module selection is silent.** A pin table taken from the Kit produces a carrier
that looks configured and never answers. The Kit's control lines are GPIO 38–42; the header
board's are its D-pads (expansion board §6.1).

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

## Open, and not closable from here

- **SAFETY (IN3) false-tripped 38 times on 2026-12-16 with nothing on either loop**, raising a held-open alert each time. The cause is not established. The operator investigates at the gate on 2026-12-17, starting with the DSP-7LP's detect LED and the loop terminations in the cabinet (engineering log, 2026-12-16).
- **Which BMS temperature sensor is which is probable, not confirmed** (operator, 2026-11-21). A heavy charge or discharge at night decides it: bms-protocol §10.
- **D93: GateLink's firmware stops the MPPT's charger while charging is inhibited for cold** (Decision Register §3.21). Built and bench-tested in `928fc16`; GateLink's own write to off waits on a cold morning at the gate. §3.21 lists what D93 leaves open.
- **The MQTT logger on the HA host Mac has no route to the broker** since at least 08:54 EST on 2026-11-16, while HA still receives GateLink. The operator stopped it the same day. Find in `bench.log` when the outage started before restarting it (engineering log, 2026-11-16).
- **The input board differs from Impl Plan §3.2, and Q1's and Q3's gates leak.** The plan needs reconciling with what is built (engineering log, 2026-11-03, *The input board's netlist* and *The B3 soak closes*). v2.0 follows the plan's Q1 to Q3 stage.
- **A SET of more than 32 one-byte entries loses its results past the 32nd.** One `CONFIG_ACK` holds 32 at u8, and lran-node does not split a SET's answer as spec §7.4.1 splits a readback. The simnode's store reached 32 with D92's rows, which exposed it; nothing sends such a SET today.
- **`firmware/simnode/src/identity.h` still says GateLink's readback is 199 bytes.** Fix it with the next edit to that file.
- **The console's `inject` text is cut at about 48 characters**, so a long chattering script fails to parse (bench, 2026-11-11).
- **osh-labs' [PR 10](https://github.com/osh-labs/VE.Direct_mppt_arduino/pull/10) and [PR 12](https://github.com/osh-labs/VE.Direct_mppt_arduino/pull/12) await their second review**, as of 2026-12-25. When either merges, update row 5 or D3 of [`osh-labs-deviations.md`](../../lib/vedirect/osh-labs-deviations.md). Neither changes `lib/vedirect`.
- **The HA handoff's *Open* says GateLink sends no `MPPT_ERROR`**, and `mppt_error_watch.cpp` sends it. Fix it when that file is next edited.
- **The MPPT's terminals sit near the pack's voltage in daylight, and the charger stays off**, with PV at
  13.17 to 13.28 V on 2026-11-03. The cause is not established (engineering log, 2026-11-03). The 50 W
  panel charged the pack for ten days under M14, on the gate.
- **Why `bench.py`'s keepalive stopped reaching the broker at 08:04 on 2026-11-03 is not established.**
  The new read timeout recovers from it. It has run against a fake broker only.
- **R-6.4b has not seen a BMS that refuses charge.** A full pack stood in for one. A BMS
  that opens its charge FET may let the terminal voltage rise, which restarts the clock
  until it settles. The first cold sunny morning at the gate is the test.
- **R-6.4b's 1 V PV margin is from Victron's SmartSolar manuals**, not checked against the
  75/15's own.
- **Why the direction write is lost is not established.** The same write in `board_begin()`
  did not hold. M5GFX pulses GPIO 3 inside `M5.begin()`, and M5StamPLC's
  `io_expander_b_init()` calls `configureDirection(0x0)`, which sets every pin to output
  despite its `// all inputs!` comment. The write is a fix, not an explanation.
- **The console splices lines under load.** Two `alarm:` lines arrived cut short and
  joined to the next `gate:` line (`FIgate: CLOSED`), as a boot line did earlier
  (`BUSY fell itored`). Whether `log_task` or `bench.py` drops the bytes is not
  established.
- **The RTC reads `2049-12-01`** and reports itself set (engineering log, 2026-10-24).
  Nothing on the wire reads it yet.
- **The pack's real low-temperature cut-off is not measured**, so `charge_inhibit_temp_c`
  defaults to PRD §6.4's "approximately 0 °C". A `0x8C` and `0x8D` capture on a cold
  morning at the gate would set it and start mapping `0x8D`'s bits.
- **A BMS window still aborts for the poll's reply about every 3 h**, once per pass of the
  window's drifting phase (engineering log, 2026-10-26 and 2026-10-27). Since `bms_retry_s`
  each costs about 6 s of `age_s`, not a missed window: the final soak's seven were all
  read on the retry. Its one `end=connect`, the last window before the power-down, is the
  only connect failure in that boot and was not looked into.
- **`bench.py attach` is not tested on Linux**, and the field laptop runs Kubuntu. A `BOOT`
  event during it is the falsifier. If it resets there, the card's `/bms.log` and fault log
  still hold the counters.
- **`ah_drawn` under-counts, and why is not established** (engineering log, 2026-11-02). A
  deadband in the BMS would fit, untested. No larger load has been checked. The dashboard's row
  reads *Drawn since charging (at least)*. Spec §7.2.10's "how much reserve" still does not say
  it is a lower bound, for the next revision.
- **Spec §7.2.10 still says the node defines "the current it integrates"**, while PRD R-6.4c
  says no current is integrated. The firmware follows the PRD. A spec wording fix, for the
  next revision.
- **`/log/fault.txt` has no levels, and retains counters only as periodic lines** (PRD v0.27).
- **Whether a watchdog panic writes a usable core dump is not tried**, given `Re-entered core
  dump!`. A plain `panic` does.
- **The pack matches any `XDZN_001_`, so a second pack in BLE range could be read instead.**
  The fault log records each name matched (operator, 2026-11-01).
- **A panic during a pulse still holds the relay for about 1 s.** The operator left out the
  GPIO 3 option (engineering log, 2026-11-01).
- **The six PHY rows read `source: override` in `config/state` after `restore_defaults`**,
  with correct values. Check them at B6, because the bridge's NVS keeps overrides.
- **The bridge's `rx_no_interrupt` and `rx_wake_empty` rose from 0 to 4 in the first
  soak**, stayed 0 through the second, and rose to 1 each in the final soak. Not looked
  into.
- **Event to MQTT took up to 6 s on the bench**, most under 2 s (engineering log,
  2026-10-13). Not lost, and the cause is not established.
- **The `BOOT` event's `input_bits` is always 0**, because it is built before `io_task`'s
  first read. Harmless while the BOOT event carries no input state; a spec reader may
  expect otherwise.
- **The interrupt-watchdog panic printed `Re-entered core dump!`** before rebooting. The
  reset still happened. Unexamined.
- **The GateLink console loses the middle of a line under load** (engineering log,
  2026-10-08, *GL3's command path on the air*). `log 0` shows the queue dropped nothing,
  so the loss is in the USB CDC path. It hid one pulse width on the bench.
- **The console's `sd` hangs the node when no card is fitted** (replacement StamPLC, no
  card and no carrier, 2026-10-23, at `969cdf7`). Twice, `sd` printed nothing, and the
  console then stayed silent, with no `alive:` line for over 30 s and no watchdog reset. A
  USB reset recovered it. Boot's own mount fails without hanging. The cause is not
  established; a second `SD.begin()` after a failed one is the first suspect.
- ~~**`bench.py run` exits when it writes to a port that has disappeared.**~~ **Closed
  2026-10-24:** the write side now logs `<TAG not written: …>` and carries on, and
  `reader()` reopens the port. `test_bench.py` covers it.
- **The carrier's 3.3 V LED stayed lit with the 12 V off and USB attached.** The carrier
  draws only from Bus pin 1, so something reaches that pin from USB, unless the supply was
  not fully off. With 12 V on, USB carries all but 3.1 mA of the board's load. Find the
  path, or confirm the supply was off.
- **GateLink's USB console loses bytes from the middle of lines**, about one line in ten
  (engineering log, 2026-10-08). Splitting the `ved` line did not stop it.
- **Some `bms now` results printed about 13 s after `window now`**, though each window
  reported about 1.2 s (engineering log, 2026-10-10). Whether the window started late or
  its line printed late is not established.
- **`boot_count` and `state.json` are not built** (plan §6.4's file table). STATUS sends
  `boot_count` 0, and it stays out of the freeze (operator, 2026-11-02). HA counts `BOOT` events
  instead.
- ~~**`beep` logs `LEDC is not initialized` on first use.**~~ **Closed 2026-10-24:** the
  operator heard the buzzer while `beep` logged the error, so the error is cosmetic.

- ~~**`bench.py` loses its MQTT keepalive in a broker outage.**~~ **Closed 2026-10-25:**
  `_ping` skips a missing socket and logs any error but `OSError`. Tested against a fake
  broker only; the restarted soak's first broker outage is the real test.

- **The bench secrets are `secrets.sandbox.h` from 2026-10-31**, and the root `secrets.h`
  is production, both gitignored. The production file has a new master, the production
  broker and OTA password, and the same WiFi, which is the production network. Its
  `LRAN_GATELINK_NODE_KEY` matches `node_key.py`'s derivation from the new master
  (deployment brief, 2026-10-31). The GateLink node key derived from the bench master
  appeared in a session transcript on 2026-10-02. That is acceptable only because the
  bench master is replaced: **production GateLink and bridge images must be built from the
  root `secrets.h`, and neither is built yet.** A firmware build reads only the root file,
  so every image built from now on carries the production master.
- **A leaked node key costs the whole fleet.** Spec §9.1 derives each key from the master
  and the node ID alone, so replacing GateLink's key means a new master and a reflash of
  every node. A per-node key generation would contain it. That is a protocol question,
  not a GateLink one.
- **`bms_alarms` and `bms_flags` bits 1–5 are sent unavailable**, because `0x8D` is not
  decoded (`bms-protocol.md` §9). R-3.4a and R-3.4c need it, and the decode needs a
  capture during a protection event.
- **A `COMMAND_ACK` queued at the worst moment of a window keeps about 1.9 s of the
  bridge's 3 s ACK timeout** for media access and airtime: the connect can hold the abort
  for 1.1 s. A late ACK costs one retry and a `DUPLICATE_CACHED`, not a second pulse.
- ~~**The scheduled poll at `bms_poll_s` was not watched on the bench.**~~ **Closed
  2026-10-25:** the first soak watched it for 24 h, and it misses about once every 3.7 h
  (above).
- **Five `CLAUDE.md` passages describe what the file used to say**: range-test's 2.0 dBi
  note, simnode's Kit-variant warning and its `CONFIG_ACK` note, wattcycle-reader's
  `lran-prd-v0_5` §5.7 citation, and the bridge's note on B0's P6-only gating. The
  2026-10-03 prompt audit proposed removing them. That is a style pass, and it waits for
  the operator to ask for one.
- ~~**No split readback has been seen on air.**~~ **Closed 2026-10-24:** GateLink itself
  answered one `get_all` with 34 results in two `CONFIG_ACK` frames (engineering log,
  2026-10-24).
- **PRD R-4.3i's `antenna_gain_dbi` and envelope rows**, M21 handoff items 1–3. They are
  fleet-wide, so they go in node-common and the bridge's block, not GateLink's. Kept out
  of L4 by operator decision, 2026-10-01. Until then `tx_power_dbm`'s maximum is the
  ceiling.
- **GateLink's ranges are not reconfirmed.** None is measured. This file called them proposals, and the bridge handoff
  records approval on 2026-10-15. Changing one later takes both images, so the operator confirms them before the new images.
- **The bridge's 2048-byte payload has not run on a board.** The bridge handoff's §7 owns
  the reading.
- **An SD write holds the SPI bus lock for up to 59 ms**, and the radio waits behind it
  (engineering log, 2026-10-06). GL3's radio driver inherits that wait.
- **About 7.7 kΩ of RST pull-up is unexplained**, beyond the Wio's 10 kΩ. R4 measured out
  of circuit, or RST measured with the Wio pulled, would settle it. It changes nothing
  while the boot check stands.
- **Expansion board §11 step 6** waits for the gate.
- **`0xEDF4` reads 0 on the gate's MPPT**, and the simnode's simulated MPPT holds 1420.
  VictronConnect does not show the setting. A simnode change, if anyone wants it.
- **The StamPLC was silent on the air for 135 s before a replug** (engineering log,
  2026-10-08). The bridge's `deployed` default fits the radio silence (engineering log,
  2026-10-28). Nothing explains the missing `/dev/cu.usbmodem*`; watch for a repeat.
- **Measurements** M1–M3, M8–M11, M13, M16 and M23. The register holds their status.
- **The first BMS window after a boot ended `aborted` at about 45 ms, twice** (engineering
  log, 2026-10-10, *M7*). Probably the boot's LoRa traffic; not checked.
- **The bridge's B6 and B7** wait on GL6. **BF-30**'s scales agree with VictronConnect for every register the app shows; `0xEDF4` and `0xEDF2` read 0, so their scales are not exercised. The LiFePO4 settings disable both, so no readback of this configuration will exercise them.
- **W17** stays open until after GateLink deploys, by operator decision (D59).

### Closed, and not to be reopened by habit

- **D30** — no co-processor. A direct SX1262 on the carrier is the plan of record, with
  three written triggers for revisiting it (plan §6.7).
- **The carrier design's authority** — the expansion board, operator decision 2026-10-01.
- **HEX is in scope for the first release.** PRD R-3.3e sets its write-authentication
  rule, and the bridge's HEX path is built and accepted at B5. Expansion board §12's open question is answered.
- **D24** — two manual UNLOCK paths, the handheld remote and the panel pushbutton.

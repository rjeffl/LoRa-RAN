# LRAN — wind-down plan

**Written 2026-12-21** from a project review: the four node handoffs, the engineering logs to
2026-12-21, Decision Register §2 and §5, [`LRAN-Open-Issues`](./LRAN-Open-Issues.md), the CI
run history, and the local checks job. The operator asked for the project to go into a
clean, dormant state until work on further nodes begins. WellLink is a future node and is
not part of the active work.

This plan is a running checklist. Each task keeps its `WD-` number for life. To close a task,
set its status to `done` or `parked` with the date, and name the commit, PR or log entry that
did it. The handoffs, the register and the engineering logs stay authoritative for status.
Where this plan disagrees with them, check the evidence they cite before acting on either.

## Where the project stands

**LRAN is built, deployed and running.** The repository is clean, and CI passed on `main`
after #283. The gap is in the records: GateLink's handoff, written 2026-12-03, still names the
gate visit as the next session, and GateLink has been at the gate since that day.

| Area | State on 2026-12-21 |
|---|---|
| Protocol | Spec v0.19, `ver = 2`. `spec_citation_version.py` checked 41 citations and found none stale. D1 and D33 are closed on Envelope A |
| Libraries | `lran-protocol`, `-link`, `-sim`, `-config`, `-node`, `vedirect` and `bms-ble` are built, with host suites |
| Bridge | Groups 1–4 and 6–9 are done. It runs `e00c7b0` on the production broker. Group 5, documents and tools, is queued. B6 and B7 wait on GateLink's acceptance |
| GateLink | At the gate on the v2.0 expansion and input boards, running `41658f4`. D92 ended on 2026-12-03. On 2026-12-16 its `uptime_s` showed no reset since 2026-12-03. GL2 and GL6–GL9 are not accepted on paper |
| Home Assistant | H4–H7, H9, H11 and H12 are done, and H8 is parked. H10 step 6 waits on GL8 and step 7, email, on the operator. Scheduled gate events are on production with the master switch off. Of OI-1 to OI-10, eight have a fix built that no one has confirmed in use, and two are closed |
| Range test | Nothing is owed. Two optional tasks remain: an A/B repeat and a `capture.py` placeholder guard |
| WellLink | Future. D19, its power source, stays open |

**Two facts were missing from the repository on 2026-12-21.** WD-1 and WD-2 recorded both on
2026-12-26, in the GateLink engineering log.

- **What the 2026-12-03 return to the gate did.** GateLink's handoff lists eight at-gate
  steps: watch the first boot for FIRE or `HARD_SHUTDOWN`, read dry-run, move IN1 and IN2 from
  NC to NO, restore the 1050's OUT1, read Q4's off state, connect the panel, read the first
  `/bms.log` lines, and watch D93's first cold morning. No log entry says which of them ran.
- **What the 2026-12-17 investigation of SAFETY's false trips found.** The GateLink
  engineering log's entry of 2026-12-16 is the last word on them.

## Tasks

| # | Group | Task | Owner | Status |
|---|---|---|---|---|
| [WD-1](#wd-1) | 1. Deployed state | Log what the 2026-12-03 return to the gate did | Operator, then a session | done 2026-12-26, [GateLink log, 2026-12-26](../gatelink/engineering-log.md) |
| [WD-2](#wd-2) | 1. Deployed state | Log the 2026-12-17 SAFETY investigation | Operator, then a session | done 2026-12-26, [GateLink log, 2026-12-26](../gatelink/engineering-log.md) |
| [WD-3](#wd-3) | 1. Deployed state | Decide GL6–GL8, B6, B7 and H10 step 6 | Operator | done 2026-12-26, accepted with exceptions ([below](#wd-3)) |
| [WD-4](#wd-4) | 1. Deployed state | Decide H10 step 7 and the schedule's master switch | Operator | done 2026-12-26, both on ([below](#wd-4)) |
| [WD-5](#wd-5) | 1. Deployed state | Confirm or park OI-1 to OI-6, OI-9 and OI-10 | Operator | done 2026-12-26, all closed |
| [WD-6](#wd-6) | 2. Unattended watching | Give each watch-at-gate item a trigger | Session | done 2026-12-26 ([below](#wd-6)) |
| [WD-7](#wd-7) | 2. Unattended watching | Restart the MQTT logger, on MCServerMini | Operator | done 2026-12-27, [GateLink log, 2026-12-27](../gatelink/engineering-log.md) ([below](#wd-7)) |
| [WD-8](#wd-8) | 3. Handoffs and register | Rewrite each handoff's *Start here* for dormancy | Session | done 2026-12-26 ([below](#wd-8)) |
| [WD-9](#wd-9) | 3. Handoffs and register | Sort GateLink's *Open* list | Session | done 2026-12-26, [GateLink handoff](../gatelink/HANDOFF.md), *Open* |
| [WD-10](#wd-10) | 3. Handoffs and register | Record where the bench hardware is stored | Operator, then a session | done 2026-12-26 ([below](#wd-10)) |
| [WD-11](#wd-11) | 3. Handoffs and register | Bring the Decision Register's open items up to date | Session | done 2026-12-26, register v0.43 ([below](#wd-11)) |
| [WD-12](#wd-12) | 3. Handoffs and register | Say the project is dormant where a reader starts | Session | done 2026-12-26, `docs/README.md` and the root `CLAUDE.md` |
| [WD-13](#wd-13) | 4. Stale references | Close bridge group 5's stale comment and TODOs | Session | done 2026-12-26 ([below](#wd-13)) |
| [WD-14](#wd-14) | 4. Stale references | Fix the other stale references | Session | done 2026-12-26 ([below](#wd-14)) |
| [WD-15](#wd-15) | 4. Stale references | Hold the spec wording fixes for the next revision | Session | done 2026-12-26, the list is [below](#wd-15) |
| [WD-16](#wd-16) | 4. Stale references | Park the whole-document style passes | Session | parked 2026-12-26 ([below](#wd-16)) |
| [WD-17](#wd-17) | 5. Buildable on return | Keep the weekly scheduled CI run enabled | Operator | done 2026-12-26, reminder from 2027-02-15 ([below](#wd-17)) |
| [WD-18](#wd-18) | 5. Buildable on return | Decide how to protect the dependency pins | Operator, then a session | done 2026-12-26, registry kept and commits recorded ([below](#wd-18)) |
| [WD-19](#wd-19) | 5. Buildable on return | Fix or annotate `wattcycle-reader`'s pins | Session | done 2026-12-26, fixed ([below](#wd-19)) |
| [WD-20](#wd-20) | 5. Buildable on return | Tag the production images and keep their ELFs | Session | done 2026-12-26, [GateLink log, 2026-12-26](../gatelink/engineering-log.md) |
| [WD-21](#wd-21) | 6. Secrets and infrastructure | Confirm the production secrets have an offline backup | Operator | done 2026-12-26 ([below](#wd-21)) |
| [WD-22](#wd-22) | 6. Secrets and infrastructure | Decide the sandbox HA VM's future | Operator | done 2026-12-26, kept powered off ([below](#wd-22)) |
| [WD-23](#wd-23) | 6. Secrets and infrastructure | Delete the merged local branches | Operator or a session | done 2026-12-26 ([below](#wd-23)) |
| [WD-24](#wd-24) | 2. Unattended watching | Test the keypad fire code and a hard shutdown at the gate | Operator, then a session | open |
| [WD-25](#wd-25) | 2. Unattended watching | Build an HA alert for SAFETY trips with no EXIT | Session | done 2026-12-26, on production ([below](#wd-25)) |

**Group 1 comes first.** WD-1 and WD-2 need the operator's account before a session can write
it, and groups 2 and 3 describe the state that group 1 records. Groups 3 to 5 then fit in one
repository session and one PR. Group 6 is the operator's.

## Details

### 1. Record the deployed state

#### WD-1

Write a dated GateLink engineering-log entry for the 2026-12-03 return to the gate. For each of
the eight at-gate steps in GateLink's handoff, say whether it ran, what it read, and whether a
step left undone is deferred or dropped. Steps 3 and 4, the NC-to-NO move and OUT1, decide what
HA's gate state means: until OUT1 is restored, a held-open gate reads `closed`.

#### WD-2

Write a dated GateLink engineering-log entry for what the operator found at the gate on
2026-12-17. The entry of 2026-12-16 names the test, the DSP-7LP's detect LED. If it lights
with each false trip, the fault is on the loop side. If it stays dark, the fault is between the
detector's relay and IN3. Then decide whether SAFETY's false trips stay a monitored issue.

#### WD-3

Decide what the first weeks at the gate count as. Either accept GL6, GL7 and GL8 on what has
run since 2026-12-03, or mark each one deferred and say the deployment runs without formal
acceptance. The choice also settles the bridge's B6 and B7 and HA's H10 step 6. The 2026-12-03 handoff
proposed treating the first days at the gate as a live soak, judged on the bench soak's pass
criteria plus charging, IN1 and IN2, and the gate commands. The operator has not decided it.

**Decided 2026-12-26 by the operator:** GL6, GL7, GL8, B6, B7 and H10 step 6 are accepted on the
run since 2026-12-03. The exceptions stay open: a real keypad fire code with the release of its
hold, and a real `HARD_SHUTDOWN` (both WD-24). No record shows GL7's dry-run pass or both manual
UNLOCK paths, and GL2's `1050-config.md` is unwritten.

#### WD-4

Decide H10 step 7, email notifications, and the master switch for scheduled gate events. Turn
each on now, or leave it off and record that as deliberate, so a later reader does not take it
for unfinished work.

**Read on 2026-12-26:** production has `input_boolean.lran_email_enabled` and
`input_boolean.lran_gate_schedule_enabled` on, and the scheduler has run since 2026-12-05.
Nobody has recorded an email arriving.

#### WD-5

Confirm each `fix built` issue in [`LRAN-Open-Issues`](./LRAN-Open-Issues.md) in use, or set it
to `waiting on operator` with what would confirm it. OI-9 waits for a closed-gate exit and
OI-10 for an HA restart. OI-1 to OI-6 wait for the operator's look.

**Done 2026-12-26:** the operator confirmed all eight in use.

### 2. Decide what to watch while dormant

#### WD-6

Give each item that only the installed system can answer a trigger, so it gets read when the
moment comes rather than lost:

- **D93's first cold morning.** Charge inhibit ran nine times by 2026-12-26 (GateLink log). Still
  to read: the fault log's `charger:` lines, and whether `0x0200` survives the MPPT losing power.
- **Which BMS temperature sensor is which.** A heavy charge or discharge at night decides it
  (`bms-protocol.md` §10).
- **D29 and M13, the enclosure's thermal envelope.** Summer maxima decide whether a fan is
  needed.
- **`0x8D`'s bits.** A capture during a BMS protection event starts the decode.
- **The pack's low-temperature cut-off.** A `0x8C` and `0x8D` capture on a cold morning sets
  `charge_inhibit_temp_c`.

**Done 2026-12-26.** Each item's trigger:

| Item | Trigger | Then |
|---|---|---|
| The fault log's `charger:` lines | The next time GateLink's card is read, at WD-24's visit at the latest | Match each `charger: set off` and `set on` to HA's `binary_sensor.gatelink_charging_inhibited`. Look for `charger: off failed` |
| Whether `0x0200` survives the MPPT losing power | The next time the MPPT is without both panel and battery, or WD-24's visit | Get `0x0200` before and after through HA's HEX path. The charger must be off beforehand, by a cold morning or by an armed Set to `0x04` as on 2026-12-03. GateLink's verify turns a warm pack's charger back on, so finish before it runs |
| Which of sensors 1 and 2 is the MOSFETs' | A night when the gate has run many cycles after dark. Nothing alerts on this | Compare `sensor.gatelink_pack_temperature_1` and `_2` in HA **within 31 days**, before the recorder purges the states |
| The enclosure's summer maxima (D29, M13) | **The end of September 2027**, or earlier if HA sends the *Enclosure hot* alert, set at 40 °C on production | Read the hourly maxima of `sensor.gatelink_enclosure_temperature` and the pack temperatures from HA's long-term statistics, which the purge does not remove |
| `0x8D`'s bits | **Already met for cold.** For any other protection, a pack that stops charging or discharging with no charge inhibit showing | Decode the cold records first (`bms-protocol.md` §10). Then read `/bms8d.log` off the card |
| The pack's low-temperature cut-off | **Already met** | Nothing to capture. The charge MOSFET was off with the coldest sensors at 0 °C, below the 2 °C threshold set on 2026-12-03 |

The card had held the answers to the last two since November
([GateLink log, 2026-12-26](../gatelink/engineering-log.md)). D93 now stops the charger at 2 °C, before the pack's own
block, so a cold morning is not expected to produce those records again while `charge_control_enable` is 1.

**HA's *BMS alarm* alert cannot be a trigger.** GateLink never sends `BMS_ALARM`, because `0x8D` is not decoded.

**Two triggers are only as good as a reminder.** The end of September 2027 and WD-24's visit need a calendar entry,
which is the operator's to make.

#### WD-7

Decide whether to restart the MQTT logger on the HA host Mac. HA's recorder keeps entity states
for 31 days on production (`purge_keep_days`, read 2026-12-26). The logger keeps every message, `rxlog` and `boot_time` included. It lost
its route to the broker by 08:54 EST on 2026-11-16 and was stopped the same day.

**Decided 2026-12-26 by the operator: restart it, on a Mac that is always on, and MCServerMini is the choice.** The
session had recommended leaving it stopped, because HA's hourly statistics are never purged and WD-1 to WD-6 were
answered without the logger.

- **Where it ran before:** on the Mac the records call "the HA host Mac", in `~/lran-soak/2026-11-12-gate/`. No record
  gives that Mac's name. The laptop never held that log.
- **How it will run:** as a launchd daemon with one log file a day. `tools/bench/README.md`, *The always-on MQTT
  logger*, has the install. A session on MCServerMini does it, from
  [`LRAN-MQTT-Logger-Handoff`](./LRAN-MQTT-Logger-Handoff.md), which has the prompt.
- **What closes this task:** a `bench-<date>.log` on MCServerMini that still grows the day after the install.

**Done 2026-12-27.** The daemon has logged on MCServerMini since 18:01:25 EST on 2026-12-26, and its second daily file was
growing at 11:40 EST on 2026-12-27. MCServerMini is also where the logger ran before: it holds
`~/lran-soak/2026-11-12-gate/`, which is kept. WD-17's reminder covers checking that the logger still writes.

### 3. Handoffs and register

#### WD-8

Rewrite *Start here* in each handoff, `docs/{gatelink,bridge,ha,rangetest}/HANDOFF.md`, to say
the node is dormant, since when, and how to resume. GateLink's is the one most out of date.

**Done 2026-12-26.** GateLink's and the bridge's handoffs were rewritten whole, the HA one from its top to *The next job*
and its hardware rows, and the range test's *Start here*. Each says what could bring a session back, and how to resume.

#### WD-9

Sort GateLink's *Open* list, about 60 items, into real defects, items to watch at the gate, and
parked items. Remove the items already struck through as closed.

#### WD-10

Update each handoff's *Hardware state* with where each board is stored: the spare StamPLC, the
simnodes, the Heltecs, the XIAO Kit, and the removed Q1 to Q3, which are kept for M27's tests.

**Done 2026-12-26, from the operator's account.** The handheld Heltec, the XIAO Kit and the v1 expansion and input boards are
in parts bins at the bench. The second StamPLC was always meant for the AquaLink
project, served here only as a swap unit, and is now built into that system. Q1 to Q3 were
discarded, which ends M27's tests on the removed parts.

#### WD-11

Bring the Decision Register's open items up to date:

- D19 is parked as a WellLink item.
- D28 is read against M23's result.
- D29 stays open, tied to WD-6.
- D91's PCB is parked.
- M1–M3, M8–M11, M13, M16, M23, M26 and M27 are each marked deferred, with the trigger that
  would reopen it.
- §2.3 to §2.5 still carry the proposals for D58, D59 and D61, which §3.7 to §3.10 resolve.
  Check whether that text should move to §3.

**Done 2026-12-26, with three differences from the list above:**

- **D91 is closed, not parked.** Its open part was the PCB's design and build date. The v2.0 board is built, and it has
  run at the gate since 2026-12-03.
- **D28 is closed, and M23 is withdrawn.** M23 never ran. The operator closed D28 on about six weeks of BMS readings at
  the gate.
- **§2.3 to §2.5 stay where they are.** §3, the bridge engineering log and the bridge handoff cite them by number. §2 now
  says that its subsections are not open.

#### WD-12

Add a one-line project status to [`docs/README.md`](../README.md) or the root `CLAUDE.md`: the
project is dormant, GateLink and the bridge run in production, and WellLink is future.

### 4. Stale references

These fold into WD-8's PR.

#### WD-13

Close bridge group 5's stale items:

- `lib/lran-config`'s `bandwidth_khz` rows read "125 until an envelope decision", and D1 and
  D33 closed on Envelope A on 2026-09-10.
- `rx_ladder.h`'s `TODO(BF-19a)` waits on ERROR replies, which BF-19a built.
- `tools/simctl/per_measure.py`'s header says nothing reaches `g_diag_interval_s` at runtime,
  and BF-23's `diag_interval_s` lever does.
- `firmware/range-test/src/board_config.h`'s `TODO(GateLink-M1)` asks for the rev 0.3 carrier's
  pin map. Check whether it still applies now that the carrier is v2.0.

**Done 2026-12-26.** The carrier's pin map has lived in `firmware/gatelink/src/board_profile.h` since GateLink's
bring-up, so `board_config.h` now points there and its `TODO` is gone. `per_measure.py`'s saturated arm needs the
`v_b12_blaster` build, because `diag_interval_s` stops at 10 s, which is no load.

#### WD-14

Fix the other stale references:

- `firmware/simnode/src/identity.h` says GateLink's readback is 199 bytes.
- The HA handoff's *Open* says GateLink sends no `MPPT_ERROR`, and `mppt_error_watch.cpp`
  sends it.
- `firmware/bridge/CLAUDE.md` cites Impl Plan v0.95.
- Five `CLAUDE.md` passages describe what their file used to say: range-test's 2.0 dBi note,
  simnode's Kit-variant warning and its `CONFIG_ACK` note, wattcycle-reader's `lran-prd-v0_5`
  §5.7 citation, and the bridge's note on B0's P6-only gating.

**Done 2026-12-26.** `identity.h`'s 199 bytes had already gone in `4b78449`. The same pass corrected `table.h`'s count of
GateLink's rows, the root `CLAUDE.md`'s decision and measurement ranges, and the two v2.0 board briefs' status lines,
which said the boards were not built or not yet measured.

#### WD-15

Collect the spec wording fixes into a list for the next revision, rather than bumping to v0.20
now. A version bump drags a citation sweep of about 27 documents.

**The list**, for whoever writes the next revision. Add to it here:

| Spec section | Says | Should say |
|---|---|---|
| §7.2.10 | `ah_drawn_dah` says how much reserve the cold spell has used | That it is a lower bound (operator, 2026-11-02; PRD v0.28) |
| §7.2.10 | The node defines "the current it integrates" | That no current is integrated. The node takes the difference from the BMS's own capacity count (PRD R-6.4c), and the firmware follows the PRD |

#### WD-16

Record that the whole-document style passes are parked until the operator asks for them.

**Parked 2026-12-26.** No session starts a whole-document style pass until the operator asks for one, which is the root
`CLAUDE.md`'s rule. The bridge handoff lists the passes as owed, under *Parked*.

### 5. Buildable on return

#### WD-17

Keep the weekly scheduled CI run enabled. On 2026-12-21 it found that the registry had
withdrawn M5GFX 0.2.27, which no local build could see. **GitHub disables scheduled workflows
in a public repository after 60 days without activity**, and this repository is public. Set a
reminder to re-enable the workflow, or to push a commit, before that happens.

**Decided 2026-12-26 by the operator: a calendar reminder on Monday 2027-02-15, repeating every 8 weeks.** The next is
2027-04-12. The operator makes the calendar entry. Sixty days from the push of 2026-12-26 is 2027-02-24. At each reminder:

1. Read the last scheduled run: `gh run list --workflow ci.yml --event schedule --limit 3`. If it failed on a missing
   package, use WD-18's table.
2. Push a small commit to `main` through a PR. Repository activity restarts the 60 days.
3. If GitHub has already disabled the workflow, run `gh workflow enable ci.yml`.
4. Check that WD-7's logger is still writing.

**Read on 2026-12-26:** the workflow is enabled. The last scheduled run to pass was
[2026-12-15 UTC](https://github.com/rjeffl/LoRa-RAN/actions/runs/49426787729). The
[2026-12-21 run](https://github.com/rjeffl/LoRa-RAN/actions/runs/50816717872) failed on GateLink, for M5GFX, which #283
fixed. No scheduled run has covered the fix yet, and the next is due on Monday 2026-12-28.

#### WD-18

Every other library is pinned to an exact registry version: RadioLib 7.7.1, NimBLE-Arduino
1.4.3, M5StamPLC 1.2.0, M5Unified 0.2.20, espMqttClient 1.7.3, the SSD1306 OLED driver 4.6.2,
and the `espressif32` 6.13.0 platform. Any of them can be withdrawn as M5GFX was. Decide whether
to pin each one by Git commit, as #283 did for M5GFX, or to rely on WD-17's scheduled run to
report a withdrawal. A RadioLib change also needs `tools/rangetest/check_pa_table.py` (root
rule 9).

**Decided 2026-12-26 by the operator: keep the registry pins, and record each version's Git commit here.** The weekly run
reports a withdrawal, and this table then gives the replacement pin. No pin changed, RadioLib's included. All seven
installed from the registry on 2026-12-26 into an empty PlatformIO home, so no local copy hid a withdrawal.

| Pinned version | GitHub repository | Commit with the same source |
|---|---|---|
| RadioLib 7.7.1 | `jgromes/RadioLib` | `034126ef3b5305394d1e4e14a5049482ec10c1c4` |
| NimBLE-Arduino 1.4.3 | `h2zero/NimBLE-Arduino` | `e2b40749ef1e1aae9b1f5b2647d2bbadc5abb44f` |
| M5StamPLC 1.2.0 | `m5stack/M5StamPLC` | `687842ae09e387047c1511a8c908b388f61d0d75`, **not the tag `1.2.0`** |
| M5Unified 0.2.20 | `m5stack/M5Unified` | `774d920cd6851a5231748b56ece1b073645f313f` |
| espMqttClient 1.7.3 | `bertmelis/espMqttClient` | `decfa510584c88cd1f0d24e591b92ac37d5bae2e` |
| SSD1306 OLED driver 4.6.2 | `ThingPulse/esp8266-oled-ssd1306` | `5fd04d4bc6c4e0265fcb9c72de0a7b225549454c` |
| `espressif32` 6.13.0 | `platformio/platform-espressif32` | `3988de311b6416edc74e610645849b2810d4b574` |

**M5StamPLC's Git tag `1.2.0` holds newer code than the registry's 1.2.0**, so a pin to that tag would change GateLink's
firmware ([GateLink log, 2026-12-26](../gatelink/engineering-log.md)).

To replace a withdrawn library, write `<name>=https://github.com/<repository>.git#<commit>` in `lib_deps`, as
`firmware/gatelink/platformio.ini` does for M5GFX. Then build from a clean checkout. None of these seven Git pins has been built.

**The table does not cover what these packages pull in.** The Arduino framework and the toolchains come from the registry
at the versions the platform names. espMqttClient asks for any AsyncTCP from 3.4.0, so a new release can break the
bridge's build. It cannot change the image, because AsyncTCP is compiled and not linked (Bridge Implementation Plan §4.3).

#### WD-19

`wattcycle-reader/platformio.ini` pins the withdrawn `m5stack/M5GFX@0.2.27`, so it fails from
a clean checkout. It also floats `espressif32@^6.9.0` despite its own "do not float" comment.
Fix both, or note them in that project's `CLAUDE.md`. It is outside the LRAN build and CI.

**Done 2026-12-26.** M5GFX is pinned to the Git commit that `firmware/gatelink` uses, `espressif32` to 6.13.0, and the
SSD1306 driver, which also floated, to 4.6.2. Both targets built from a clean checkout. Neither was flashed.

#### WD-20

Tag the production images, GateLink `41658f4` and bridge `e00c7b0`, and keep each image's ELF
somewhere durable. GateLink has no OTA, so decoding a panic backtrace from the gate needs the
exact ELF it runs.

**Done 2026-12-26.** The tags are `production/gatelink-41658f4` and `production/bridge-e00c7b0`. **They are
local to this Mac**: GitHub refused the push under its email privacy setting. The images are in
`~/lran-release/`, beside `cb1be00`'s, and Time Machine includes that folder. **They are rebuilds**, because the original
ELFs were gone. The log entry says why a rebuild can decode a backtrace, and what would show otherwise. The tags are
lightweight on purpose: `version.py` runs `git describe`, which would put an annotated tag's name in the firmware's
version string.

### 6. Secrets and infrastructure

#### WD-21

Confirm the production `secrets.h`, and `LRAN_MASTER_KEY` in it, have a backup outside the
encrypted drives that hold it now. Losing the master means re-provisioning every node, and for
GateLink that is a USB reflash at the gate.

**Done 2026-12-26.** The operator confirmed that the whole local repository, the production `secrets.h` included, is in
this laptop's encrypted backups, in three locations.

#### WD-22

Decide whether to keep the sandbox HA VM. Its ha-mcp server did not connect on 2026-12-21. If
the VM is wiped, delete the admin token in `~/.lran_ha_token`.

**Decided 2026-12-26 by the operator: keep the VM, powered off, and keep `~/.lran_ha_token` with it.** It is the place to
try an HA, Fluvy or ha-mcp upgrade, and WellLink's discovery, before production. Nothing was deleted.

- **When it is next started**, turn its schedule master switch off first. It still holds four schedules, and each one
  that runs there pushes a High failure (HA handoff, *Leftovers*).
- **The VM is on another Mac laptop, which is shut down** (operator, 2026-12-26), so 192.168.2.52 does not answer. The
  laptop that has `~/.lran_ha_token` also holds a VM named `HomeAssistantSandbox`, 13 GB, that last ran on 2026-07-19.
  That copy is not the sandbox these documents mean.

#### WD-23

Delete the four local branches already merged to `main`: `d92-no-board-images`,
`gatelink-power-soak`, `gl-return-to-gate` and `ha-event-log-sources`. Leave the stash at
`stash@{0}`, which is the operator's.

**Done 2026-12-26.** The four are deleted, and the stash is untouched. Branches merged since this list was written remain.

### Added on 2026-12-26

#### WD-24

Enter the keypad fire code at the gate once, and confirm that HA gets the FIRE event and that
`RELEASE_HOLD` from HA releases the hold. Then set a recurring reminder for the fire test; the
operator has not chosen its interval. On the same visit, force one hard shutdown by obstructing the
gate twice, as below. At that visit or the next power cycle, watch whether FIRE is sent falsely at
boot, as it was on 2026-12-03.

**One obstruction is not enough.** The 1050 raises its alarm output after two consecutive
obstructions. The operator's single stop on 2026-12-26 raised no alarm (GateLink log, 2026-12-26,
*One obstruction does not raise the 1050's alarm*). To force the hard shutdown:

1. Put a meter on the 1050's alarm output.
2. Start a close, and block the gate with a solid object, keeping clear of the gate. It should
   reverse momentarily and stop. HA shows `closed` at this point, wherever the gate stopped.
3. Send Close again, and block the gate again before it finishes. Do this soon after step 2, because
   the manual does not say what clears the first obstruction.
4. Confirm the 1050's buzzer, 12 V on the alarm output, `binary_sensor.gatelink_alarm_input` on, and
   HA's hard-shutdown alert.
5. Leave the 1050 in hard shutdown for more than 5 minutes, and record whether the alarm output stays
   on after the buzzer stops and in standby.
6. Clear the gate's path, then press *Reset Hard Shutdown* on the 1050. FIRE also resets it, but FIRE
   opens the gate.
7. Confirm that `binary_sensor.gatelink_alarm_input` goes off and that the gate runs a full cycle.

If the buzzer sounds with 0 V on the alarm output, check that output and its fuse. If the output
reads 12 V and HA shows nothing, check the wiring to IN6 and the input board.

#### WD-25

Add an HA notification for several SAFETY detections with no EXIT in an hour while the gate is not
moving. That pattern would falsify the 2026-12-18 fix. It needs no firmware change.

**Built 2026-12-26:** `lran_2_safety_false_trips`
([HA log, 2026-12-26](../ha/engineering-log.md)). It went onto production the same day.

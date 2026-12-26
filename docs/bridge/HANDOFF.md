# Bridge Node — session handoff

**Written 2026-10-09 by a planning session**, which ordered the work left before GateLink
deploys and changed no code. **Updated 2026-10-15**: the config publish queue and spec
§7.2.6 bit 3 are done and passed on the bench. B0 to B5 are accepted. GateLink's firmware is now on the air
with this bridge: GL3's command path and CONFIG ran against it on 2026-10-08. B6 still waits
on GateLink's GL6, at the gate. This file now lists the bridge and Home Assistant work that
has to be ready by the install visit. **Spec v0.18 merged the same day** (D78–D82), and
group 9, the bridge's side of it, was built and passed on the bench that day too. **Group
8's bridge items were done the same day**; what is left of it is the operator's and B6's. **Updated 2026-11-02 by the B3 session**: the bridge
runs a production image on the production broker (engineering log, same date, *B3*).

> **This file goes stale, and it is rewritten rather than annotated.** It records *session
> state and next actions*, nothing else. That is what separates it from the engineering
> log, which is a dated record and is only ever appended to. Where this file disagrees
> with the documents below, they win — check the log's last entry against the date above
> before trusting anything here.

## Start here

> **The project is winding down to a dormant state (operator, 2026-12-21).** Start each
> wind-down session from [`LRAN-Wind-Down-Plan`](../shared/LRAN-Wind-Down-Plan.md), and open
> it with `Continue from docs/shared/LRAN-Wind-Down-Plan.md: WD-<n>.` The plan's tasks,
> WD-1 to WD-23, include rewriting this section for dormancy (WD-8). The queue below predates
> the plan.

**A session does one task group, and reads only what that task needs.** Open it with one
of these lines, then read this section and the sections the table names — not the whole
file:

**Queued: group 5, documents and tools.** Groups 1 to 4, 6, 7 and 9 are done. Group 8 is done; B3 closed its items 6 and 7. Neither remaining group needs GateLink at the gate.

| Group | Needs before it starts | Kind of session |
|---|---|---|
| **5. Documents and tools** | Nothing | Host only |

**A new bridge image comes before the at-gate sequence** (operator, 2026-11-03). GateLink's input mask
adds a config parameter that this firmware's discovery reads, and a review first decides what else goes
in. [`docs/gatelink/HANDOFF.md`](../gatelink/HANDOFF.md), *Start here*, holds both tasks. The bridge goes
offline with GateLink at the B3 soak's close, on 2026-11-03, until that image is ready (operator).

**The deployment brief's B3 is done** (engineering log, 2026-11-02, *B3*). The bridge is on the production broker. **OTA with the production `OTA_PASSWORD` passed**, and by
the operator's report the sandbox password failed (engineering log, 2026-11-02, *OTA with the
production password* and *The move confirms the OTA image*).

**Spec v0.19's bridge side is done** (deployment brief's R1; engineering log, 2026-11-02, the two
R1 entries). D85 passed on the air. D84 stays host-tested, because the real pack reports all four
temperatures. B3's `heltec` image carries it.

**Group 8's bridge items are done** (2026-10-15, engineering log, the three *Group 8*
entries). The operator approved GateLink's configuration rows, and `hex_timeout_ms` now
stops at 1000. The "Node supply current" entity is gone. A `config/set` of 512 bytes or
more is answered with `config/ack`'s `error`, shown on the bench. `rxlog` keeps sharing
the publish queue, by the operator's decision (Impl Plan §5.2.1). `restore_defaults`
cleared the bridge's bench overrides; the simnodes' did not clear (*Hardware state*).

**The cleanup the task produced is part of the task**: stale comments and document lines
it made wrong, `TODO(<id>)` markers it closed, rows here it finished, merged branches and
worktrees. **Close the session** by committing, pushing and opening the PR. Merge it once
the operator accepts it. Then rewrite *Start here* and *The next job* for the next task.
Anything out of scope goes in one line under the right group below, not into the session.

## The next job, in one place

**B4b is accepted** (Impl Plan §8).

**B5 is accepted** (Impl Plan §8), against BF-36's simulated MPPT, as §8 allows. The real
MPPT's readback, which confirms BF-30's register scales, comes at B6.

**A node reboot owes a readback** (Impl Plan §6.7.7). It is read from `STATUS`, never
from a new `ctx_id`, because a roll makes one (spec §10.1).

**The air-timing fixes change when a command can go.** A gate `OPEN` now waits behind a
`CONFIG` in flight to any node, for its ACK and its readback. The engineering log's two
2026-09-25 *air-timing* entries have the rule and the bench run.

**B6 and B7 need GateLink at the gate**, and GateLink's GL6 gates B6. GateLink's handoff
orders the node's side: a bench window with the MPPT and the WattCycle pack, then GL2, then
the install visit. Group 8 is done, and B3 moved the bridge to the production broker on the
bench, before B6 (Impl Plan §11.3).

**For any PHY run:** set `simnode_diag_enable` to 1, and set `deployed` to 1 on each bench
row you want in the fleet. Clear both afterwards. A change may start at any time now.

**The sandbox HA has no bridge since B3, and it is drivable by API.** The session holds an admin token for it outside the
repository, and HA's `hassio.addon_restart` restarts the broker. The Supervisor REST proxy
refuses a long-lived token.

## Work before GateLink

Each group is one session unless its line says otherwise. Group 5 is the one queued.

**GateLink reads FIRE and the alarm input again** (D83, 2026-10-24, superseding D77), and
never sets `node_flags` bit 7. `lran_gatelink_fire_input`, `lran_gatelink_alarm_input` and
`lran_gatelink_shutdown_latch` are therefore available, and `event/fire_asserted` and
`event/hard_shutdown` published on the air the same day (GateLink engineering log). No
bridge change was needed.

### 1. Bridge defects the bench can reach

**Done.** These came from B4b's bench runs. The three air-timing defects and the state
mirror's readback were fixed on 2026-09-25. The lost `BOOT` event, the OTA gap and the
three restart edges were fixed on 2026-09-26. The first restart edge ran on the bench the
same day. The other two stay host-tested, because one needs a reset timed inside a PHY
trial's restore and the other a flag set while NVS refuses the write.

- **An answer lost before the reset was not reproduced.** Group 7 carries it.
- **`heltec_ota` puts `LRAN_OTA_PASSWORD` in `espota`'s argv for the upload**, against
  [`traps.md`](./traps.md)'s rule. `espota` has no other way in. Not fixed.
- **Retained `lran/bridge/version` reads `pending_verify` after a good OTA until the next connect**,
  because the bridge publishes it only on connect.

### 2. BF-27's simulators, and the watchdog's reach

**Done.** One session each. BF-11a, BF-11b, `mqtt_task`'s high-water mark and `phy reset` were done
on 2026-09-26, and so was the simnode's reset (spec §10.1, §10.7, §8.14). **BF-27's
GateLink simulator and internal loopback were built and run on the bench the same day**
(Impl Plan §6.6.3).

- **BF-27's RF echo is built and ran on the bench** on 2026-09-26 (Impl Plan §6.6.4). A
  `PING` refused during an echo is not shown, and `EchoStats` reaches the serial log only.
  A WellLink simulator waits for schema `0x20`.
- **The task watchdog watches `lora_task`, `mqtt_task` and `app_task` too**, from
  2026-09-26 (Impl Plan §5.2.2). A bench run showed no false trip. No run has starved a
  task; group 7 carries that. `mqtt_task`'s failed connect, about 8 s, is the pass
  closest to the 10 s timeout.

### 3. A B7 rehearsal on the bench

**Done 2026-10-05.** The engineering log's 2026-10-05 entry has the run: two WiFi outages
paused at the AP, a 90 s XIAO power cycle and two broker restarts, against `simnode0` to
`simnode2`. Every condition recovered with no availability stuck, and spec §10.1's
power-cycle `ctx_id` check found no repeat. It cannot accept B7, which depends on B6. It
left three items:

- **The publish queue fills in about 80 s**, mostly with `lran/bridge/diag/rxlog/log`.
  Impl Plan §5.2.1's claim that the queue "rides out a broker reconnect" holds for a 7 s
  broker restart, not for a WiFi outage past a minute. Whether rxlog should share the
  32 slots with state is the operator's call; the plan's sentence changes with it.
- **The power-cycle boot logged reset cause `EXTERNAL`** and advanced `boot_count` by one.
  A power cycle with no harness on the XIAO's port would show whether the port reopen
  reset an already-booted board.
- **A node document lost on reconnect is untested**, because spec §16.6 axis 1 withholds
  simnode documents. It waits for GateLink.

### 4. HA, before GateLink deploys

**Done** on 2026-09-27, each answer chosen with the operator (Impl Plan v0.78, §6.3 and
§6.4). The engineering log's *Group 4* entry has the bench run. A periodic pass ran on
the XIAO an hour after the first. A setting changed behind the bridge and picked up by one
is not shown, because the simulated MPPT has no path for making that change.

- **`solar/state` names the MPPT's codes** as `charge_state_name` and `error_name`, from
  osh-labs' §3.3 and §3.5. The two entities read the names. HA showed `bulk` and
  `no_error` from a dummy `STATUS`.
- **`charge_readback_interval_h` repeats the charge readback**, 0 to 720 h, default 0.
  At 0 the readback runs on first hearing and after a write, as before.
- **A `BOOT` event carries `reset_cause`**, spec §8.14's name. The dummy's `event` line
  takes `detail=<n>` to show one.
- **`uptime_s` is outside the change hash** of `node/state` and `node/health/state`. The
  health document still changes on every frame, through its frame counters and RSSI.
  Group 7 carries the deadband question.

### 5. Documents and tools

- **The whole-document style passes** are owed, on a branch of their own.
- **A comment is stale, found while reconciling the `library.json` citations.**
  `lib/lran-config`'s `bandwidth_khz` rows read "125 until an envelope decision", and D1
  and D33 closed on Envelope A on 2026-09-10.
- **`rssi_report.py`'s periodicity verdict is not to be trusted on a long capture.** It
  called the Davis "not periodic" on the day that confirmed its clock to half a second.
  Left unfixed by operator direction. Fix it before any future capture, because that
  verdict is what the documents cite when they attribute an occupant.
- **No counter tells a preamble deferral from a header deferral**, as `cad_deferred` counts
  both. A split would say which window each deferral closed.
- **Two `TODO` markers name work that is done.** `rx_ladder.h`'s `TODO(BF-19a)` waits on
  ERROR replies, which BF-19a built. `tools/simctl/per_measure.py`'s header says nothing
  reaches `g_diag_interval_s` at runtime; BF-23's `diag_interval_s` lever does. Check
  whether the tool's saturated arm can now run before rewriting that header.

### 6. The four B5 readings, into the specification

**Done** on 2026-10-01, as spec v0.17 and **D73–D76**. The operator took the code's
reading on each of the four, so no code changed. The engineering log's *Spec v0.17* entry
has the sweep.

### 7. Bench evidence the bridge still owes

**Done** on 2026-10-05; the engineering log's *Group 7's bench evidence* entry has the
runs. The task watchdog tripped on each of its four tasks. An OTA upload waited out a
command and then went through. `sched_task`'s PHY-change low is 1264 bytes free of 5120.
The 2048 build leaves the connect banner's lowest heap at about 26.5 KB. A reset at the
commit line still did not lose the answer, because the answer leaves before a host-timed
reset can land. `node/health/state`'s counters moved outside its hash, host-tested only.

- **An answer lost before a reset is still not reproduced.** A run that makes the broker
  unreachable at the commit would hold the answer; whether that is worth a PHY change is
  the operator's call.

### 8. Before the production cutover

**Items 1 to 5 done 2026-10-15** (engineering log, the three *Group 8* entries). B6 moves
the bridge to the production broker (Impl Plan §11.3), and Home Assistant's entity
registry keeps every `unique_id` it sees there, so every change to a published name went
first. Left:

6. **Done at B3.** The bridge and GateLink are both built from the root `secrets.h`. A password
   must not reach argv, a log or a committed file from now on ([`traps.md`](./traps.md)).
7. **Done at B3.** The only overrides on the bridge are the six PHY rows at Envelope A's values,
   GateLink's `deployed` = 1, and the `simnode0` to `simnode2` rows noted under *Hardware state*.
   `simnode_diag_enable` reads 0. Both simnodes stay off.

- **The margin between `hex_timeout_ms` and `hex_rsp_timeout_ms` is thin.** At 1000 and
  3000, one full CAD backoff puts the worst case near 3.1 s. Read the bench's HEX round
  trips at B6 before raising either row (engineering log, 2026-10-15, item 1's entry).

GateLink's GL8 runs on the production broker after this: every entity present, held-open
and FIRE events firing once only, and the configuration `number` entities reading and
writing. HA dashboards and automations are planned in
[`LRAN-HA-Integration-Implementation-Plan`](../shared/LRAN-HA-Integration-Implementation-Plan.md),
whose tasks H0–H9 come before GL8. Its §5's four discovery gaps, F1–F4, were built
2026-10-28 (engineering log, same date), the D8 `cover` and hold `switch` among them. They
ran on the air after the OTA of `57997fa` the same day.

## Waits on GateLink or the operator

**B2 is built (2026-11-11):** an accepted or cached `SET_RELAY_DRY_RUN` or `SET_BMS_POLLING` now brings the
node's poll forward, about 1 s after the ACK on the bench (engineering log, 2026-11-11).

**A `config/set` sent while GateLink rebooted drew no `config/ack`** (engineering log, 2026-11-11). Find where it
went: root rule 4 wants it counted and answered. B3's own symptom did not reproduce the same day.
`firmware/bridge/CLAUDE.md` still cites Impl Plan v0.95; fix it with the next edit to that file.

- **B6 and B7**, and **BF-30**'s readback against the real MPPT, which confirms the
  register scales and whether `0xEDEA` carries the system voltage setting.
- **Gate 1 on air.** No bench tool sends a write-class `HEX_REQ` with a bad MAC, so the
  node's refusal is host-tested only.
- **A QoS 1 retransmission across a reconnect has not been seen on the bench.** It comes
  from reading espMqttClient's source. B7's broker-restart criterion is where it would show,
  with an event in flight at the moment the connection drops.
- **The readback mirror's `CLAMPED` fix is host-tested only.** No simnode row clamps; the
  first node-held row that can is in GateLink's table.
- **Set `deployed` on GateLink when it goes into the field**, on
  `lran/gatelink/config/set`. Until then the bridge polls it only once heard.
- **GateLink's configuration block, `0x1000`–`0x1FFF`,** waits for the GateLink milestone
  (Library Plan §4).
- **W17**, a node that misses every confirming frame of a PHY change (spec §12.4.4), has no
  remedy. It closes after GateLink deploys, by operator decision (D59).
- **M22 closed on a bench at one metre, where every frame arrived near −22 dBm.** It rules
  out a gross coexistence failure, not desense near sensitivity. The check that would
  reopen it is R-4.4b's PER at the gate, rising with the bridge's WiFi traffic, once
  GateLink is deployed.
- **The bridge loses frames at one metre and the cause is not known.** Spacing is a
  measured variable rather than a suspect; the mechanism is not. The three candidates
  inside the bridge stay ruled out from 2026-09-17, and M25 found nothing on the channel
  loud enough to matter. **A rate measured at one metre is still not evidence about 87 m**,
  and it is optimistic in the wrong direction.
- **The `radio_ok` half of the OTA verdict is untested on hardware.**
- **`node/health/state`'s new hash is host-tested only** (Impl Plan §6.3, 2026-10-05).
  §16.6 withholds a bench node's `0xF0`, so GateLink's first polls are the bench check:
  a frame that moves only the counters, RSSI or SNR should publish nothing.
- **Nothing a node sends the bridge carries a MAC the bridge verifies.** §9.2 makes every
  authenticated type bridge → node, so `rx_rejected_seq` and `rx_dup_command` stay at zero
  by construction. This is a property, not a task.
- **M26** — the §3.1 equipment inventory, the operator's. No link's data rate is
  confirmed. It no longer gates D1 or D33; what still needs it is Decision Register §5.4's
  attribution of the 915.8–916.4 MHz cluster.
- **The IoT network's nearest access point is still pinned to channel 6** from V-B12.
  Whether it stays pinned is the operator's call.

## Reference documents

**Read only the rows your task names in *Start here*.** Rows 2 and 3 are the ones most
worth a targeted read: the log's latest entry for the task, and one section of the traps.

| # | Document | Why |
|---|---|---|
| 1 | **this file** | where things stand, and what to do next |
| 2 | [`engineering-log.md`](./engineering-log.md) | the **2026-10-05 Group 7** and **B7 rehearsal** entries, then the **2026-10-01 Spec v0.17** entry, then the **2026-09-27 Group 4** entry, then the **2026-09-26 RF echo** and **watchdog widened** entries, then the two **2026-09-26 BF-27's simulator** entries, then the **2026-09-26 OTA upload** entry, then the **2026-09-26 lost BOOT event** entry, then the **2026-09-26 simnode's resets** entry, then the **2026-09-25 mirror readback** entry, then the two **2026-09-25 air-timing** entries, then the **2026-09-25 events at QoS 1** entry, then the **2026-09-25 Spec v0.15's code on air** entry, then the **code spec v0.15 owed** entry, then the **2026-09-25 pre-GateLink survey** and **BF-35** entries, then the **2026-09-24 entries**, the four **BF-33** entries and **D61**, last first, then **V-B4 passes**, **B4's acceptance tally** and then **V-B8 in Home Assistant**, first. Then, in [`engineering-log-2026-09-17_2026-09-23.md`](./engineering-log-2026-09-17_2026-09-23.md), the **twelve 2026-09-23 entries**, last one first: **BF-27's dummy publish**, **BF-25 built**, then **BF-24 built**, then **BF-26 on air**, then **V-B12 measured**, then **V-B12's blaster**, then its deferral, then **BF-34 on air**, then **BF-34 built** and its bench steps, then the configuration lock with the `seq` gap it closes, then BF-23's lever half and its bench run. Then the **2026-09-21 entries** — BF-32's bench session and the interleaved sweep — then 2026-09-20 and 2026-09-19. Entries from 2026-09-10 to 2026-09-16 are in [`engineering-log-2026-09-10_2026-09-16.md`](./engineering-log-2026-09-10_2026-09-16.md) |
| 3 | [`traps.md`](./traps.md) | the section for the work you are about to do |
| 4 | [`LRAN-Bridge_Node-Implementation-Plan`](./LRAN-Bridge_Node-Implementation-Plan.md) | **§6.7.7** the readback a node reboot owes; **§4.3.3** BF-37's transport and BF-38's event queue; **§6.7.2a** spec v0.15's code; **§4.4.3** BF-35's controls; **§8.2** B4's tally; **§6.6.3** BF-27's simulator and loopback; **§6.6.2** BF-27's dummy publish; **§6.3.2** BF-25's events; **§6.3.1** BF-24's publication policy; **§4.2a.1** BF-26's bench gate; **§6.2.2** BF-34's context roll; **§4.4.2** BF-23's lever half; **§6.7** BF-32's configuration path and **§6.7.6** its lock; **§8.1** V-B12, **§8.1.1** what the interleaved sweep found and **§8.1.3** V-B12's result; **§6.6.1** BF-27's frame log; **§10.5** the fault catalogue; **§4.4.1** BF-23's discovery |
| 5 | [`LRAN-Bridge-Firmware-Tasks`](./LRAN-Bridge-Firmware-Tasks.md) | **§9** is B5–B7, where the work goes next |
| 6 | [`firmware/bridge/CLAUDE.md`](../../firmware/bridge/CLAUDE.md) | what exists in the project, and what breaks silently |
| 7 | [`firmware/simnode/CLAUDE.md`](../../firmware/simnode/CLAUDE.md) | what the simnode has and its traps |
| 8 | [`LRAN-Protocol-Specification`](../shared/LRAN-Protocol-Specification.md) | §9–§12, §14, §16; **§18.2, never §18.1 alone**. For configuration work: **§7.4**, **§7.4.1**, **§8.10–§8.12**, **§12.4**, **§16.7**. **§10.6** is D58's context roll, which BF-34 built |
| 9 | [`LRAN-Decision-Register`](../shared/LRAN-Decision-Register.md) | **§3.7** D58's outcome and **§2.3** its reasoning; **§3.4.1** D1 closed at 917.4 MHz and D33's condition 3 restated; **§3.6** D43–D57, the configuration set; **§5.4** M20's channel evidence |
| 10 | [`LRAN-D1-Parallel-Capture-Analysis`](../shared/LRAN-D1-Parallel-Capture-Analysis.md) | why 917.4 MHz won. [`LRAN-D1-Frequency-Change-Brief`](../shared/LRAN-D1-Frequency-Change-Brief.md) is **superseded** |
| 11 | root [`CLAUDE.md`](../../CLAUDE.md) | the rules that bind everywhere |

## Where things stand

| | |
|---|---|
| Branch and merge state | **Not written here — it cannot be kept true.** Run the commands in *Git state* |
| Done | Library **P1–P8**. Range test **pass 1** and **pass 2**. **B1a**, **B1b**, **B2**, **B0**, **B3a**, **B3b**. **M6**, **M19**–**M22**, **M24**, **M25**. **D1** and **D33**, register §3.4.1. **D34 amended**; **D35–D76**. **Protocol Spec v0.17** and its citation sweep. **Protocol Spec v0.18**, D78–D82, and its citation sweep. **Group 9**, spec v0.18's bridge side, run from the dummy on the bench 2026-10-15. **Group 8's items 1 to 5**, the oversized-set answer and `restore_defaults` run on the bench 2026-10-15. **W4**, **W7**, **W9**, **W10**, **W12**. **V-B3**, **V-B9**, **V-B10**, **V-B12**. **BF-2**–**BF-9**, **BF-15**–**BF-22**, **BF-27**'s frame log, **BF-23** both halves, the lever half **confirmed on air**, **BF-32 entire**. **BF-34 confirmed on air** and merged. **BF-24** and **BF-25** built, host-tested and shown at the broker and in HA. **B4 accepted** 2026-09-24, Impl Plan §8.2. **B4b accepted** 2026-09-24, BF-33 entire. **The poll clash**, fixed and shown on air 2026-09-24. **BF-35**, built and shown in the sandbox HA 2026-09-25. **The `vectors_data.h` check**, in CI 2026-09-25. **`spec_citation_version.py` reads role header lines**, and **the six stale citations it found are reconciled**, 2026-09-25. **BF-27's dummy publish** built and on air. **Spec v0.15's code confirmed on air** 2026-09-25, with the `not_applied` and `CLAMPED` fixes and the simnode's `CONFIG_CHANGE`. **BF-26 confirmed on air**, and the bench restored after V-B12. **BF-37** and **BF-38**, built and shown at the broker 2026-09-25, with the HA synthetic filter. **BF-36** and **BF-28**–**BF-30** built, **V-B6** passed on the bench, and **B5 accepted** 2026-09-25. **Group 1's three air-timing defects**, fixed and run on the bench 2026-09-25. **The state mirror's readback after a node reboot**, the same day. **Group 1's three restart edges**, host-tested 2026-09-26. **BF-11a**, **BF-11b**, `mqtt_task`'s high-water mark and `phy reset`'s overrides, host-tested 2026-09-26. **The simnode's real reset**, run on the bench 2026-09-26. **The lost `BOOT` event**, fixed in both radio drivers and run on the bench 2026-09-26. **The OTA gap**, R-5.3d, host-tested 2026-09-26. **The owed PHY `config/ack`**, run on the bench 2026-09-26. **BF-27's GateLink simulator and internal loopback**, run on the bench 2026-09-26. **BF-27's RF echo** and **the task watchdog on four tasks**, run on the bench 2026-09-26. **Group 4**, HA before GateLink, run on the bench 2026-09-27. **Group 7**, the bench evidence, run on the bench 2026-10-05: the task watchdog tripped on each watched task, and an OTA upload waited out a command. **B0 to B5 accepted.** `firmware/chan-capture/`, `lib/lran-link`'s `ChanMonitor`, `lib/lran-config/` |
| Accepted | **B6** and **B7**, by the operator on 2026-12-26, on GateLink's run since 2026-12-03 (wind-down plan, WD-3) |
| Not done | **M26**. The whole-document style passes |
| Queue | Group 5; group 8's items 6 and 7 wait on the operator and B6 |

```bash
pio test -d lib/lran-protocol -e native         # library host suite
pio test -d lib/lran-link -e native             # spec 12.3 media access
pio test -d lib/lran-sim -e native              # BF-7's FramePatch vs. the W4 negatives
pio test -d lib/lran-config -e native           # BF-32's table and store
pio test -d firmware/bridge -e native           # bridge host suites, test_context_roll among them
pio test -d firmware/simnode -e native          # simnode host suites
pio run  -d firmware/bridge -e heltec           # bridge target - NEEDS secrets.h (production)
pio run  -d firmware/simnode -e simnode-heltec  # NEEDS secrets.h (key only)
pio run  -d firmware/simnode -e simnode-xiao-wio
python3 tools/checks/lora_task_never_blocks.py  # lora_task blocks on nothing
python3 tools/checks/no_mbedtls_hkdf.py         # HKDF built from HMAC, spec 9.1
python3 tools/checks/bridge_partitions.py       # A/B table
python3 tools/checks/spec_citation_version.py   # versioned citations vs. each target's header
python3 tools/checks/ha_examples.py             # ha/discovery/ vs. the firmware
python3 tools/checks/simctl_catalogue.py        # simctl's rows vs. fault.cpp
python3 tools/simctl/test_sweep_analyze.py      # the interleaved sweep's arithmetic
python3 tools/simctl/test_rxlog_analyze.py      # BF-27's frame-log arithmetic
python3 tools/vectors/check.py                  # W4 vectors, self-check
```

**A firmware build reads only the root `secrets.h`**, through `-I ../..`, and from
2026-10-31 that file is production. Every image built from now on carries the production
master, and a simnode built from it can talk to a production bridge. The bench tools
reach the sandbox broker with `--secrets secrets.sandbox.h`.

**CI runs all of these on every pull request.** Run them locally when you are about to
spend bench time on the result. **Call `pio` and the bench tools' Python by path from a
script**; [`traps.md`](./traps.md#bench-boards-and-serial-ports) says why.

## Git state — ask git, do not read it here

> **Where `main` points, what merged last, which branches exist and whether a PR is open
> are deliberately not written in this file.** A written SHA is wrong the moment the
> branch carrying it merges, and it is wrong in the worst direction — confidently, in a
> file whose whole value is being trustable cold.

```bash
git fetch origin -p                             # prune deleted remote branches first
git log --oneline -1 origin/main                # where main actually is
gh pr list --state open                         # what is open, if anything
git log --branches --not --remotes --oneline    # local-only work; empty is good
git branch -vv | grep ': gone]'                 # local branches whose remote was deleted
```

**Run `git fetch` before trusting any of it.** Two machines push to this repository.
[`traps.md`](./traps.md#git-branches-and-merging) has the merge and push gotchas; read
them before closing a session.

## Hardware state

**The bridge runs `674a8fe` in `app1`, uploaded from `heltec_ota` on 2026-11-02** (engineering log,
same date, *OTA with the production password*). **Both simnodes run `32503d5`**, flashed over USB the same
day (engineering log, *Group 7's bench evidence*). **`restore_defaults` cleared the
bridge's rows**, apart from the six PHY rows. Those read `override` at Envelope A's values,
because `restore_defaults` does not reach the PHY group. `simnode0` to `simnode2` still
read `deployed` 0 and `poll_interval_s` 60 as overrides, the defaults' own values: their
restore drew `context_roll_pending`, and clearing it needs each simnode powered and heard.
**`simnode_diag_enable` is 0**, so the bridge polls no simnode from boot. **GateLink was
on the air** that day, heard at −35 dBm with `deployed` 0. The sandbox broker retains GateLink's
documents, `simnode1`'s `vedirect/charge/state`, `hex/audit` and `write_enable/state` from
V-B6, and no `write_enable/set`. The retained `node_current` discovery config was cleared.
The bridge was `/dev/cu.usbserial-0001` on 2026-10-15, and its MAC matched the table
below. On 2026-10-05 the Heltec simnode was `/dev/cu.usbserial-4` and the XIAO
`/dev/cu.usbmodem1101`. **The fleet is on 917.4 MHz**, and both simnode boards hold it as
their committed group in NVS, with `phy_trial_s` 120. The bridge reaches the production
broker. The sandbox broker still retains the simnode discovery configs from an earlier enabled
run, so Home Assistant shows simnode devices whose entities read unavailable. **This table names the devices in this subproject's terms**; the
range-test handoff owns them in its own roles.

| Device | Called here | Told apart by | Firmware | Current state |
|---|---|---|---|---|
| Heltec V3, **Meshtastic flat case** | **the bridge board** | Its enclosure — flat case, not the handheld one | `firmware/bridge -e heltec`. MAC `44:1b:f6:f9:70:14` | **At its production position in the office, NW wall, desk height, on its own power supply with no USB, since 2026-11-02.** NVS holds the configuration store — clear a bench value with `{"op":"restore_defaults"}` on its `config/set`, not by reflashing |
| Heltec V3, **handheld dev-board case** | **simnode Heltec** | Its enclosure — handheld case | `firmware/simnode -e simnode-heltec`. MAC `44:1b:f6:fa:bc:2c` | In the office, about 1.5 m from the bridge board. On USB as `/dev/cu.usbserial-4` on 2026-10-05. Holds `f0` in `ROLE_RANGE` and `f2` in `ROLE_HEALTH`. Its image carries L7's BMS emulator, off at boot; `bms on 49A1` starts it. Its port name moves across replug |
| XIAO ESP32S3 + **Wio-SX1262 Kit** | **target-radio simnode** | Different board entirely — XIAO with a B2B-connected module | `firmware/simnode -e simnode-xiao-wio`. MAC `68:ee:8f:4b:85:f4` | On USB as **`/dev/cu.usbmodem1101`** on 2026-09-27. The number moves across replugs, and it is the only `usbmodem` port. Held `f1` in `ROLE_GATELINK` alone on 2026-09-25; `f3` in `ROLE_FAULT` was not present. Add it with `id add f3 ROLE_FAULT` for a fault run |

**The link ran −52 to −48 dBm on 2026-09-21**, about 12 dB weaker than the 2026-09-17
sessions, because the bridge board moved to its production position for the D1 capture and
has not moved back. SNR held at +10 to +12 dB. **Absolute loss rates are not comparable
across those sessions**; a comparison inside one sweep is.

On 2026-09-23 the bridge heard f1, on the XIAO, at −27 to −26 dBm and +11 dB SNR. That
day's figure is not comparable to the 2026-09-21 range until someone confirms which board
the 2026-09-21 range came from. During V-B12's sweeps the bridge heard f3, on the XIAO, at a median
−22 dBm and +11 dB SNR.

**A wrong board selection is silent.** It writes the wrong pin map into a normal-looking
artifact. **Tell the two Heltecs apart by enclosure**: both CP2102 bridges report
`SER=0001` and the port name is not stable across replug. **Or read the MAC from the boot
banner** — every one of these firmwares prints it.

**Flash from a committed tree.** A `-dirty` git field on the banner means the running image
matches no commit.

**Its antenna stays on the bridge board.** The range test's 3.0 dBi 19 cm stick (Bridge PRD
**R-4.3a.1**). The gain is a term in D1's EIRP arithmetic and `radio_config.h` asserts the
sum at compile time.

## Traps that cost real time here

[`traps.md`](./traps.md) has the full set. These are the ones the next job meets first:

- **Opening a serial port from pyserial reset all three boards** in the poll-clash run on
  2026-09-24, although an earlier session that day saw no reset. Wait for the bridge's
  `availability` before publishing anything. A reset clears a simnode's identities and its
  `ctx_id`, so **hold every port open for a whole run**; a disabled identity re-enables on
  the next boot.
- **The harness's `hold` does not hold the XIAO.** On its native USB port it resets the
  board, which boots straight back and re-rolls f1. Hold the Heltec to silence a node.
- **A bench identity is polled only after the bridge has heard it.** `push f1` announces a
  `ROLE_GATELINK` identity; `fault <id> hdr_rsv` announces any role and moves no counter.
- **A command takes 4–9 s from the MQTT publish to the node**, not ~1 s. Five `OPEN`s on
  2026-09-24 took 1.7–2.9 s to `cmd/ack` at 10 s polling. A configuration
  set is slower still: it waits on the poll scheduler and the media access behind it.
- **`sched_task` is the deepest task in this firmware since BF-32**, and it logs its
  high-water mark on every configuration resolution: 1264 bytes free of 5120 on
  2026-10-05, after one PHY change. Read that number before adding anything to its tick.
- **After a bridge boot, a bench identity refuses commands and `CONFIG` until the bridge
  hears it** (BF-34). `push f1` starts its roll, and `roll: f1 rolled to ctx …` on the
  bridge's serial log says it finished. A board still running pre-BF-34 firmware draws
  `DUPLICATE_CACHED` instead, which is the defect the roll closes.
- **Interleave the arms of any frame-counting sweep**, and give every one a control arm in
  the same session. `tools/simctl/sweep_interleave.py` does both.
- **HA's entity registry remembers every `unique_id`**, and a retained discovery config
  survives a reflash. Develop discovery against the dev HA VM and dev broker until **B6**.

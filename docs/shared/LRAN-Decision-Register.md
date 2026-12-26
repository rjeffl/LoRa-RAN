# LRAN Decision Register

**Document:** `LRAN-Decision-Register`
**Version:** 0.43
**Status:** Living document. Updated whenever a decision changes state.
**Parent document:** [`LRAN-System-PRD`](../LRAN-System-PRD.md)
**Last updated:** 2026-12-26

> **This is the only place a decision's status is recorded.** Every other document in
> the set references decisions by number and describes the *outcome* where it is
> relevant, never the status. When a decision closes, this file is the one that
> changes.

---

## Table of contents

1. [How to use this register](#1-how-to-use-this-register)
2. [Open decisions](#2-open-decisions)
3. [Resolved decisions](#3-resolved-decisions)
4. [Retired decisions](#4-retired-decisions)
5. [Measurement backlog](#5-measurement-backlog)
6. [Changelog](#6-changelog)

---

## 1. How to use this register

| Field | Meaning |
|---|---|
| **#** | Permanent identifier. **Numbers are never reused**, even after a decision is retired — a retired D-number appearing in an old log entry must still resolve to the right thing |
| **Owner** | The document where the outcome is written up |
| **Status** | `open`, `resolved`, or `retired` |
| **Gate** | What the decision blocks, or the bring-up phase by which it must close |

**Statuses.** `resolved` means a choice was made and the consequences are written into
the owning document. `retired` means the question stopped applying — usually because a
design change removed the thing it was about. A retired decision is not a decision that
was answered; it is one that no longer needs answering, and the distinction matters when
reading old material.

**Adding a decision.** New numbers continue from the highest issued, currently **D93** for
decisions and **M27** for measurement-backlog items.
A decision belongs here rather than in a node document when its answer would change more
than one section, or when it is blocking work.

---

## 2. Open decisions

**§2.1 to §2.5 are not open.** They hold the reasoning for D1, D58, D59 and D61, which §3 resolves, and
amendments to D28. They keep their place because §3, the bridge engineering log and the bridge handoff cite
them by number.

| # | Decision | Owner | Notes | Gate |
|---|---|---|---|---|
| **D19** | **WellLink power source** | WellLink PRD | Mains vs. battery/solar. Determines whether the reserved RX duty-cycling design (Protocol Spec §17.1) is needed, and whether battery telemetry is required in the WellLink schema. **Parked 2026-12-26** with WellLink, which is a future node. It reopens when WellLink design starts | Before WellLink design |
| **D28** | **BLE link margin from the StamPLC mounting position** | GateLink Impl Plan | The Stamp-S3A's 2.4 GHz antenna is internal to the DIN case with no external option, and the pack's own transmitter is weak (~−80 dBm from inches away, confirmed independently with a phone — this is the battery, not the test hardware). Measure RSSI from the intended mounting position. Fallbacks: SmartShunt, or the D30 co-processor. **Amended 2026-09-06 — see §2.2. Still open, but the margin looks considerably better than this row's premise**. **Read 2026-12-26:** M23 has not run, but the deployed link is measured. From 2026-12-04 to 2026-12-26, production HA's `sensor.gatelink_bms_link_rssi` had daily means of −55 to −58 dBm and minima of −77 to −78 dBm. Closing D28 on that record, without M23's sampling of other positions, is the operator's call. **Falsified by:** a daily mean near the minima, or the battery going unavailable at the bridge | Phase 5 |
| **D29** | **Enclosure thermal envelope** | GateLink Impl Plan | **Narrowed to the high end.** Cold exposure affects no functional dependency; summer solar gain in a closed box is cumulative and does. Instrument LM75 + MPPT + BMS, verify the existing screened vents, add shade, and fit a thermostatic fan **only if logged maxima justify it**. **Stays open while the project is dormant** (2026-12-26). The summer maxima decide it, and WD-6 of the [wind-down plan](./LRAN-Wind-Down-Plan.md) gives it a trigger. In December the enclosure sensor reached 101.8 °F (38.8 °C), on 2026-12-21 | Phase 9 / ongoing |

### 2.1 D1 — what bounds it (2026-08-30)

> **D1 closed on 2026-09-10 and D33 closed with it. §3.4 records what was chosen.** This
> section and §2.2 are the dated account of what bounded the decision, and they keep their
> numbers because documents across the set cite them. They are left as written; read §3.4
> for the outcome.

D1 remains open pending range test results, but it is no longer unbounded. Three
constraints now apply, and **range test results do not close D1 on their own**:

- **TX power is capped** by **D33** at the §15.249 EIRP ceiling. The range test sweep
  starts at the bottom of the SX1262's range and climbs only if the link fails. A
  working point chosen at a power that cannot be used is a result that has to be
  thrown away.
- **The frequency requires an ambient survey first.** Per Protocol Spec §12.1, D1 shall
  not fix a frequency until an RSSI sweep of 902–928 MHz has been run at **both** the
  bridge location and the most distant node location (**M20**). The two do not see the
  same picture, and it is the node's noise floor that sets its margin.
- **The site has known occupants.** Four YoLink temperature sensors plus a switch talk
  to a YoLink hub inside the dwelling. YoLink uses LoRa at 915 MHz and a hub teardown
  found a Semtech SX1276, so this is real CSS modulation and CAD will see it. Whether
  it is LoRaWAN band-plan or proprietary is **unconfirmed** — a consumer star network
  to a vendor hub is more likely proprietary. M20 settles it empirically, which is
  better evidence than a datasheet either way.
- **The power figure also needs the grant conditions** recorded under D33.
- **The bandwidth and the rule section are one decision** *(fourth bound, added
  2026-09-06 by M21)*. A single fixed channel with no hopping exists inside the modules'
  grants **only at BW500**, within 903.0–914.2 MHz (§15.247 DTS). BW125 forces the
  §15.249 envelope and its ≈ −1.2 dBm EIRP ceiling — which the walk shows is sufficient,
  so **Envelope A is the plan of record**. **D1 shall not fix `BW` without fixing the
  envelope in the same motion.**

**W7 still follows.** The airtime table regenerates once SF/BW/CR are fixed (**M19**).

### 2.2 D1 and D28 — what M21 changed, 2026-09-06

Recorded here rather than by editing the rows above, because the rows are the *current*
state and this is the *dated* account of how they got there.

**The frequency now has a survey behind it, and one candidate is ruled out.** M20's field
work closed on 2026-09-05 (§5.1). `weather-island` shows the one confirmed in-channel
occupant at **−80 dBm on 915.0 MHz** against a −115 to −118 dBm floor; `gatelink-gate`
carries the strongest near-band neighbour at **−66 dBm on 914.0 MHz**, at the site GateLink
will occupy. Both bursty, no carrier anywhere in 902–928. **The range-test firmware's
provisional 915.0 MHz is the confirmed occupant's own peak and D1 must move off it.**
Note also that 923.3–927.5 MHz is LoRaWAN US915 *downlink*, so Envelope A's genuinely
uncommitted region is roughly **915.2–923.0 MHz**.

**The power figure is bounded, and it was measured at the ceiling rather than modelled.**
The fitted antenna is confirmed as a 19 cm stick claiming **3.0 dBi**, vertical, the same
part at both ends, so the conducted ceiling is **−4 dBm**. The 2026-09-04 walk ran at
exactly that and closed at 0 % PER across all six positions; the same walk at −9 dBm — the
SX1262's hard floor — showed 12.5–25 % PER at SF7. **A working point below −4 dBm is not
available**: it is both unnecessary and, at −9 dBm, measurably worse.

**The SF question the survey did not answer.** SF9 at −9 dBm was clean at all six positions
where SF7 was not, but SF9 costs a `backoff_max_ms` raise above its 1107 ms full-frame
airtime (Protocol Spec §12.3). SF7 at the −4 dBm ceiling was also clean. Both live.

**B1b added a constraint on 2026-09-09, and it pulls against W9's.** At the gate, all three
spreading factors closed at 0 % PER at both −9 and −4 dBm, so PER does not choose between
them. The **fade tail** does. Mean SNR margins at the gate were 17.1 dB at SF7, 20.5 at SF9
and 24.7 at SF12, but the **worst single SF7 probe reached −5.3 dB SNR — a 2.2 dB margin —
at −119.0 dBm**, against 14.8 dB for the worst SF9 probe. Per-test-point RSSI spread at the
gate is 15 dB. So SF7 is the SF that keeps §12.3's defaults valid as written *and* the SF
whose margin at the gate occasionally approaches zero; SF9 buys about 13 dB of tail margin
for a `backoff_max_ms` raise. **Neither fact settles it and both belong in the decision.**
Trace `2026-09-09-b1b-walk-gate.csv`, second sweep.

**D28's premise has improved, and its own recorded figure stays as written.** The GateLink
node sits in a plastic enclosure **inside** the steel gate-controller enclosure — which
also contains the pack and its BMS, 6–8 in away. The BLE link therefore never crosses a
metal wall; both ends are inside the same cavity. A reading of **−50 to −60 dBm** was taken
in that enclosure with a Heltec V3, 20–30 dB better than D28's row records. That
discrepancy is **not silently reconciled**: candidate explanations are a different
measurement position, a standing-wave null in the cavity, pack state, or the earlier
reading having been taken outside the box. **D28's −80 dBm is a dated observation and is
left standing**; this entry supersedes its *outlook*, not its record. D28 closes on
**M23**, which is now a cavity-position and antenna question rather than a survival one.

---

### 2.3 D58 — the bridge's restart and the command `seq`, proposed 2026-09-23

> **D58 closed on 2026-09-23. §3.7 records the answers and three additions to the
> mechanism below**, and it wins where the two differ. This section is the proposal as the
> operator read it, and it keeps its number because the bridge handoff and engineering log
> cite it.

**The problem, found on the bench.** After the bridge was reflashed on 2026-09-23, its first
`CONFIG` to simnode identity f1 went out with `seq` 1. The simnode had not restarted and
still held seq 1 in its dedup cache from before the reflash. It logged `dedup hit,
DUPLICATE_CACHED, not applied`. The bridge engineering log's third entry for that day has
the evidence and a one-step reproduction.

**The specification does not cover the case.** §10.2 has the bridge reset its command `seq`
to 1 when it learns a new `ctx_id`, and §10.1 gives the bridge no context of its own. Both
assume that only a node restarts. §10.4 says so outright: the dedup cache is lost on reboot
"which is correct: a reboot changes `ctx_id`". A bridge restart changes no `ctx_id`, so
after one:

- a command whose `seq` is still in the node's dedup cache draws `DUPLICATE_CACHED`, and
  its `detail` carries the result of a **different, earlier** command. The bridge reports
  that as acknowledged, and the command never runs;
- a command whose `seq` is at or below `rx_high_water` but no longer cached draws
  `REJECTED_SEQ`. Each later command fails the same way and spends one `seq`, until the
  bridge's `seq` passes the node's high-water mark.

For GateLink that follows every bridge reflash, OTA update or power cut.

**The operator's direction.** *A bridge reboot should be considered a major event*, so the
bridge forces every node onto a new context after its own boot, rather than persisting its
command `seq` across the restart. A forced context also covers a replaced or wiped bridge
board, which a persisted `seq` does not.

#### What is proposed

1. **A new node-local command, `ROLL_CONTEXT`**, proposed at `cmd` `0x12`, with `arg` =
   `0xA5` as a confirmation guard, as `REBOOT` has. It is an ordinary authenticated
   `COMMAND`, so §9.2 needs no change.
2. **Verification runs §9.4 steps 1–3 unchanged**, so the request must carry the node's
   *current* `ctx_id` and a valid MAC. **For `ROLL_CONTEXT` alone, steps 4 and 5 are
   skipped**: the request exists because the bridge's `seq` cannot be trusted.
3. **The node rolls.** It generates a new random non-zero `ctx_id` different from the
   current one, empties its dedup cache, sets `rx_high_water` to 0 and resets its status
   `seq`. It answers `COMMAND_ACK(ACCEPTED)` with `ack_seq` set to the request's `seq`, and
   carries the **new** `ctx_id` in the header. It changes nothing else.
4. **The bridge adopts the new context.** It takes the `ctx_id` from the ACK and resets its
   command `seq` for that node to 1, as §10.3 step 2 does.
5. **When the bridge sends it.** Once per node after each bridge boot, when the bridge first
   hears that node, because that frame supplies the `ctx_id` the request must carry.
6. **Until the roll completes, the bridge sends that node no `COMMAND` and no `CONFIG`.**
   A request that arrives in that window is refused with a named reason, not queued (see
   *Questions*).
7. **A lost ACK converges.** If the node rolled and its ACK was lost, the bridge's retry,
   with the same `seq` under root rule 2, carries the old `ctx_id` and draws
   `REJECTED_CTX` with the new one. The bridge adopts it, which is the intended end state.
   A `REJECTED_CTX` answering a `ROLL_CONTEXT` completes the roll, and it does not count
   toward §10.3 step 3's limit of one resync.
8. **A context change no longer means a node restart.** Anything that reports a node reboot
   reads `boot_count` or `uptime_s` from `STATUS` (§7.2.4). A readback on every new
   `ctx_id`, which the bridge handoff proposes for the stale `config/state` mirror, stays
   correct, because the readback is harmless after a roll.

#### Why the replay exposure is bounded

A captured `ROLL_CONTEXT` carries the `ctx_id` it was sent under. The roll changes that
`ctx_id`, so once the node has acted on the request, a replayed copy fails at step 2. An
attacker could replay the request only by stopping the original from arriving, and the
replay would then perform the roll the bridge had asked for. **The worst case is a lost
command window, never an actuation.** The request is authenticated, so nobody without the
node's key can start a roll.

#### Alternatives rejected

- **Persist the command `seq` in NVS.** It needs no wire change, and the bridge could write
  once per block of reserved values to limit wear. It fails when the bridge board is
  replaced or its NVS is erased, and it carries the old context across a restart that the
  operator treats as a major event.
- **Roll on any frame whose `ctx_id` is 0 or does not match.** Step 2 runs before the MAC
  check, so anyone with a radio could force a roll at will. D41 already bars a receiver
  from adopting a zero `ctx_id`.
- **Start the bridge's `seq` at a random value.** Under §10.5's serial arithmetic, a random
  start lands at or below the node's high-water mark about half the time.

#### Cost

- **A specification revision.** `cmd` §8.1 gains a value, and §9.4, §10.2, §10.3 and §10.4
  gain the rules above, and §10.5, which says only a node reboot resets both counters, gains the roll. The citation sweep holds the header at v0.12, so this is best
  carried in the same revision.
- **W4 vectors.** Two new ones are proposed: a valid `ROLL_CONTEXT`, and a stale one that
  must fail step 2. The existing vectors do not change.
- **Code.** `/lib/lran-protocol/`'s receive path, simnode `ROLE_GATELINK`, and the bridge's
  command path and scheduler. GateLink is unbuilt, so it takes the rule from the start
  instead of a USB reflash at the gate.
- **A §14.1 counter or diagnostic for rolls**, so a roll is visible without serial.

#### Questions for the operator

1. **A command during the roll window: refuse it or hold it?** Refusing is proposed. A held
   `OPEN` could reach the gate a full poll interval after it was pressed, 60 s by default.
2. **Does `ver` stay `2`?** Staying at 2 is proposed. The change adds a value and changes no
   layout. A node without `ROLL_CONTEXT` answers `REJECTED_UNKNOWN_CMD`. No such node is
   deployed, so the bridge treats that answer as a fault and does not fall back.
3. **The name and value, `ROLL_CONTEXT` at `0x12`.** Names on the wire are permanent.

### 2.4 D59 — a PHY change as a fleet operation, proposed 2026-09-24

> **D59 closed on 2026-09-24. §3.8 records the answers.** This section is the proposal as
> the operator read it, and it keeps its number because the bridge handoff and engineering
> log cite it.

**The problem, found reading the specification before building BF-33.** D56 put the PHY
under §12.4's commit-and-revert in spec v0.13. §12.4 states six steps that hold for one
node and one bridge. It does not say how a fleet of several nodes moves, and one gap in it
strands a node that works:

- **Nothing confirms a change during ordinary operation.** §12.4 step 4 accepts only an
  authenticated frame, and §9.2 leaves `POLL` unauthenticated. A bridge that polls on the
  new settings never confirms anything, so every node reverts at `phy_trial_s` on a link
  that works.
- **A node that commits alone can be stranded.** If a near node confirms and a far node
  does not, the bridge reverts. The near node has committed settings the bridge has left,
  and it has no trial remaining.
- **The bridge's copy of the PHY has no rows.** §12.4 says the bridge holds one, and
  `/lib/lran-config/` declares the PHY rows for nodes only.
- **Nothing names the topic that starts a change.** §16.7.1 sets node rows on each node's
  own topic, and a PHY change made there moves one node off the air.
- **Step 6's `EVENT` has no `event_type`** in §8.9, and the bridge's own revert has no
  topic.

**The proposal**, drafted into spec v0.14's §12.4.1 to §12.4.4, §8.9 and §16.7:

1. **The PHY group is six rows**, the five PHY parameters and `phy_trial_s`. The bridge
   holds a global row for each, and **the group is set on `lran/bridge/config/set`
   alone**. A PHY row named on a node's topic answers `read_only`.
2. **A change the fleet cannot complete is refused whole**: one already in progress, a
   polled node `offline`, or a roll pending.
3. **The bridge sends every node the whole group on the old settings**, and abandons the
   change on any missing or refused answer. Abandoning needs no frame, because a node that
   retuned reverts on silence.
4. **The bridge retunes, then hears every node on the new settings by `POLL`.** Nothing
   commits at either end during this step.
5. **The bridge commits itself, then confirms each node** with a `CONFIG` `GET`, which is
   authenticated and applies nothing. A change that fails for any node therefore reverts
   everywhere. A bridge restart after its commit comes back on the new settings, and
   D58's roll confirms every node still in its trial.
6. **A node without a usable nonvolatile store refuses the PHY group** with `READ_ONLY`.
7. **`PHY_REVERTED`**, `0x0B` in §8.9, reports a node's revert. The bridge reports its own on
   `lran/bridge/event/phy_reverted`, and `config/ack` gains a `reverted` status.

**What stays open is W17.** A node that answered in step 4 and then missed every
confirming `GET` reverts after the bridge has committed. The bridge can see this has
happened, and no remedy is chosen yet.

#### Questions for the operator

1. **Accept items 1 to 7 as drafted?** Accepting closes D59 and lets the header move to
   v0.14, with the citation sweep.
2. **The permanent names.** `PHY_REVERTED` on the wire, `phy_reverted` as a topic, and
   the bridge's six global rows, which take the node rows' names.
3. **W17 before GateLink deploys, or after?** The case needs every confirming frame to one
   node lost inside its window, just after that node was heard.

### 2.5 D61 — a provisioned node that is not deployed, proposed 2026-09-24

> **D61 closed on 2026-09-24. §3.10 records the answers.** This section is the proposal as
> the operator read it.

**The problem, found on the bench after BF-33's slice 3.** No PHY change can start, on the
bench or in production. The bridge polls and watches a production row from boot, so 0x01
and 0x02 are in the fleet from the first tick. Neither is deployed, both go `offline`
after three polls, and §12.4.1 step 2 answers every change `phy_fleet_incomplete`. The
refusal follows the text, because the bridge polls both nodes. In production it lasts
until WellLink is deployed, which is not planned soon. The bridge engineering log's BF-33
slice 3 entry of 2026-09-24 has the bench evidence.

**The operator chose on 2026-09-24 to mark a node deployed**, over counting only the nodes
heard since boot or a bench-only build flag. Counting heard nodes departs from §12.4.1's
"a node the bridge polls". A bench-only flag unblocks the bench and leaves production
blocked.

**The proposal:**

1. **A bridge per-node row, `deployed`**, `0x0081`, a `bool` (0 or 1), set on
   `lran/<node>/config/set` beside `poll_interval_s`. The bridge persists it like its other
   rows.
2. **The default is 0.** A bridge with no stored value treats every production node as not
   deployed, so the operator sets the row once, when a node goes into the field.
3. **A node that is not deployed is enrolled like a bench node** (§16.6): the bridge polls
   and watches it once it has heard any frame from it this boot, and not before. A node
   installed before its row is set therefore joins the polls, and the fleet, on its first
   frame.
4. **A deployed node is enrolled from boot**, which is the current behaviour for every
   production row. A deployed node that has stopped answering still blocks a PHY change,
   which is the case the refusal exists for.
5. **Setting the row takes effect at once. Clearing it takes effect at the next restart.**
   Enrolment is never undone within a boot, in the poll scheduler or the availability
   watchdog.
6. **§12.4.1 is unchanged.** Its fleet is still "a node the bridge polls", and a node that
   is not deployed and has not been heard is not polled.

**What it costs.** After a restart, a node that is not deployed and has gone silent drops
out of the fleet. A PHY change can then strand it, which is the risk counting heard nodes
carries. The row closes that risk for a node the operator has marked.

**What it leaves alone.** A node that has not been heard publishes no availability, as a
bench node does now, so a retained `offline` from an earlier boot stands on the broker.
Frames from a node that is not deployed are processed as they are now.

#### Questions for the operator

1. **Accept items 1 to 6 as drafted?**
2. **The permanent name `deployed`, and id `0x0081`.** A published name is also the HA
   entity's `object_id` (§16.7).
3. **Where the text lands.** The specification's §16.5 and §16.6 could carry it at the
   next revision, together with D60's two cases, and this register until then. The
   alternative is spec v0.15 now, with the citation sweep.

## 3. Resolved decisions

| # | Decision | Outcome | Owner |
|---|---|---|---|
| **D3** | Detector and movement-cause coverage: bus vs. discrete I/O | **Discrete inputs.** The detectors are tapped directly; movement cause is derived locally from input timing | GateLink PRD |
| **D4** | Poll scheduler location | **Bridge firmware**, per node, runtime-configurable from an HA `number` entity | Bridge PRD |
| **D5** | MQTT client library | **`MqttTransport` abstraction, PubSubClient first.** `MQTT_MAX_PACKET_SIZE` ≥ 1024 — the default 256 is smaller than a Discovery config and fails confusingly. **The designated fallback, espMqttClient, was taken on 2026-09-25 (BF-37)**, because PubSubClient 2.8 publishes at QoS 0 only and spec §16.3 requires QoS 1 for events. Bridge Impl Plan §4.3.3 | Bridge Impl Plan |
| **D6** | Gate-node display trigger | **Button toggle + automatic on in any debug mode**, with an inactivity timeout on the manual path only | GateLink PRD |
| **D7** | BusT4 VCC handling | **Superseded** — the BusT4 port is not connected in v1. Its VCC pin carries 24 V and stays untouched | Research Archive |
| **D8** | HA entity modeling | **`cover` (device_class `gate`) as the primary control surface, plus a "Hold gate open" `switch`.** Position reporting deferred | GateLink PRD |
| **D11** | Project license | **MIT.** The remaining stack imposes no copyleft once BusT4 left v1. Holder name closed as **D31** | System PRD §11.2 |
| **D12** | VE.Direct isolation vs. level shifting | **No isolation needed.** Single enclosure, short leads, worst-case ground offset ~16–40 mV against a 5 V threshold. Level-shifter choice tracked separately as **D25** | GateLink Impl Plan |
| **D13** | BusT4 physical layer | **Differential.** Measured: open to ground on both data pins, 145–174 Ω between them — a terminated differential pair. **Research archive only** | Research Archive |
| **D14** | Decode placement | **Moot.** The node reads discrete inputs and drives discrete relays; there is nothing to decode | System PRD §3.3 |
| **D15** | Battery SOC source | **BLE BMS.** The pack is a **TDT** unit; the access sequence is documented and an independent client validated over 32 consecutive polls with zero CRC failures. SmartShunt demoted to a physical-layer contingency behind **D28** | GateLink PRD |
| **D16** | OTA policy | **Bridge yes, remote nodes no.** The bridge is on the LAN, mains powered and physically accessible; a bad flash ~87 m away is a walk with a laptop and there is no second radio path to recover through | Bridge PRD |
| **D17** | Naming | **LRAN umbrella; `lran/` MQTT root; GateLink / WellLink / Bridge Node.** *Amended 2026-09-10:* the bridge was recorded here as **LoRaBridge**, the name it carried before its own documents settled on **Bridge Node**; both ran side by side across the set until an audit found them. `lran-bridge` remains the firmware target and **"LoRa Bridge" remains the HA device name** — a user-visible string, not a second node name. The one instance deferred then, Protocol Spec §5.3's node-table gloss, was changed with the next substantive revision: **spec v0.10 reads `(Bridge Node)`** | System PRD §1.3 |
| **D18** | Auto-close observability | **Resolved, and better than expected.** `OUT = Moving` stays energized through the auto-close countdown, so auto-close state *is* observable — and hold state falls out of it for free | GateLink PRD |
| **D20** | Gate controller standby policy | **Standby retained**, timeout measured at **60 s**. Command relays wake the board on their own, so nothing is lost by keeping it | GateLink PRD |
| **D21** | Wake mechanism | **None needed.** Every command relay drives a command-class input, so the pulse that carries the command is also the pulse that wakes the board | GateLink PRD |
| **D22** | Hold-open mechanism | **OPEN+LOCK / UNLOCK**, confirmed on the bench. Replicates the mechanism the installation already uses | GateLink PRD |
| **D23** | OUT1/OUT2 sense polarity | **No inversion.** An energized OUT relay *prevents* the board entering standby, so an asserted output is always valid. Use normally-open contacts, OUT1 = OPEN, OUT2 = MOVING | GateLink PRD |
| **D24** | Manual UNLOCK path | **Two independent paths**: the handheld remote already programmed with UNLOCK, and the control-panel pushbutton rewired to AUX2 | GateLink PRD |
| **D25** | VE.Direct TX translator | **The BSS138 stays in both directions.** Closed **2026-10-08** on the operator's decision that the carrier's own path answers M4. The gate's MPPT 75/15 drove its lows through a BSS138 channel against the converter's 10 kΩ pull-up as clean logic lows at the ESP32, the shortest 45 µs against a 52 µs bit. The text stream and the HEX round-trip both worked, so no ADuM1201 or 74LVC1G17 is fitted. The MPPT's TX has a weak high side, about 19 kΩ by DVM, and a strong low side. GateLink engineering log, 2026-10-08 | GateLink Impl Plan §4.2.2 |
| **D26** | StamPLC 3.3 V rail | **No 3.3 V rail is exposed.** Bus power pins are VIN, GND and EXT_5V only, and EXT_5V sits near 4.76 V under load. The carrier LDO stays in the BOM, and an AMS1117 is excluded on dropout. *Amended 2026-10-02:* the finding stands; the dropout exclusion does not. The rev 0.3 carrier feeds an AMS1117 from its own 12 V → 5 V buck and leaves `EXT_5V` unused. See §3.14 | GateLink Impl Plan |
| **D27** | Carrier board fabrication | **Perfboard populated with prefabricated modules**; regulator and discretes mounted directly. Preserves the "no hand-built discrete circuits" property. Remaining sub-item: pick a DIN-rail carrier and cut the board to it. *Amended 2026-10-02:* the sub-item is withdrawn. The carrier mates directly to the StamPLC on a right-angle header, with a standoff at the far end. **M15** is withdrawn with it. See §3.14 | GateLink Impl Plan |
| **D31** | Copyright holder name | **Robert J. Lee**, a personal name rather than a project or entity name. `LICENSE` now exists at the repo root carrying the MIT text and `Copyright (c) 2026 Robert J. Lee`, and the 87 source files that carried the `<holder>` placeholder carry the name. **The first public push is no longer blocked by this**; §11.3's separate `THIRD_PARTY_NOTICES.md` obligation was written the same day | System PRD §11.2 |
| **D30** | LoRa/BLE co-processor | **Not adopted.** A direct SX1262 on the carrier is the plan of record. The Heltec-class co-processor is retained as a documented fallback with three explicit triggers | GateLink Impl Plan |
| **D32** | SX1262 driver library | **RadioLib**, for every firmware in the repo — bridge, GateLink, WellLink, simnode, range test. One API across the Heltec V3's internal SX1262 and the Wio-SX1262 on the XIAO and GateLink carriers, direct CAD access, no vendor board package. See §3.1 | System PRD §11.1 |
| **D1** | **LoRa PHY parameters** — SF / BW / CR / frequency / TX power | **SF9, BW 125 kHz, CR 4/5, 917.4 MHz, −4 dBm conducted with the fitted 3.0 dBi antenna**, inside D33's Envelope A. Closed **2026-09-10** on the evidence assembled in `LRAN-D1-PHY-Decision-Brief`, which is superseded by this row. **`backoff_max_ms` rises to 1500** as the one configuration change SF9 forces. *Confirmed 2026-09-20:* the proposed move to 917.2 MHz is **declined** on 24 hours of parallel measurement, and every parameter in this row stands unchanged. `LRAN-D1-Frequency-Change-Brief` is superseded. See §3.4 and §3.4.1 | System PRD §5.1, Protocol Spec §12.1 |
| **D33** | FCC Part 15 operating mode (**closes W5**) | **Envelope A — §15.249, single fixed channel, no hopping, BW 125 kHz, −4 dBm conducted with a 3.0 dBi antenna.** Reopened 2026-09-06 by M21 and **closed again 2026-09-10 in the same motion as D1**, because §2.1's fourth bound makes `BW` and the rule section one decision. Envelope B (§15.247 DTS, BW500, 903.0–914.2 MHz) is retained as a documented fallback behind its three triggers. Permanently: the modules' grants **do not transfer**, so the operative frame is **§15.23 home-built** and **no node may be represented as FCC certified**. *Standing condition 3 answered 2026-09-20, and not as it was written:* 917.4 MHz **does** carry a co-channel occupant, the property's Davis station, and **D33 is not reopened** because that occupant is now characterised and its airtime is negligible. The condition is restated in §3.4.1 so it can be tested again. Reasoning in §3.1 (2026-08-30), §3.3 (reopened), §3.4 (closed) and §3.4.1 (condition 3) | Protocol Spec §18.1, §18.2 |
| **D34** | Home for Protocol Spec §9.4 steps 4–6 (**closes W12**) | **Split, not placed whole.** Steps 4, 5 and the state half of 6 become `lran::CommandGate` in `/lib/lran-protocol/` — one per peer, immediately after `Reassembler`. The **dispatch** half of step 6 stays in the application. The gate returns a verdict; the caller decides. See §3.2. *Amended 2026-09-11:* the high-water mark advances in `check()`, **before** dispatch, as spec §9.4 step 6 orders it; the single-threaded-receiver precondition is withdrawn; a retry inside the execution window is **in flight** — counted in `rx_dup_command`, not answered; cache storage is 32 entries, **128 B per peer**. Split and placement unchanged. See §3.2.1 | Protocol Library Impl Plan §3, §6 (**P8**) |
| **D35** | A frame from a source the receiver holds no key for (**Protocol Spec §14**) | **New stage 9a, counter `rx_unknown_src`, counted into `rx_dropped`, never answered.** Placed after authentication so a forged `src` is still rejected by the MAC check first, and separate from `rx_not_addressed` because *not for me* and *I do not know you* lead an operator to different places. See §3.5 | Protocol Spec §14, §14.1 (**BF-15a**) |
| **D36** | How a `DUPLICATE_CACHED` `COMMAND_ACK` carries the cached result | **In `detail`**, which §6.3 already defines as result-specific. No wire change. The original answer's own `detail` is not reproduced, and §6.3 now says so rather than leaving it to be discovered. Codifies what simnode BF-6 shipped | Protocol Spec §6.3, §9.4 (**BF-18**) |
| **D37** | What a node answers to a repeated `CONFIG` | **The cached `CONFIG_ACK`, from the dedup cache**, exactly as for any authenticated type (§9.4 steps 4–6). Because the ACK carries *effective* values it is also a correct readback. Re-applying the set was rejected: it is safe only while every §8.10 `op` is idempotent, which nothing commits to | Protocol Spec §7.4 (**BF-18**, GateLink M3) |
| **D38** | `CONFIG` / `CONFIG_ACK` fragmentation, against §3.1's reassembly cap | **Single-frame in v1.** §3.1's cap and the single-frame payload cap are both 196 B, so fragmenting these types could never carry one byte more — v0.4 through v0.11 described an encoding no conforming sender could produce. A larger configuration is **several messages**, with no atomicity across them. Batching on §8.10's `op` is recorded as the v2 path. **W10 is rewritten** and is now a counting question, not a fragmentation one | Protocol Spec §7.4, §11.4, §11.5 |
| **D39** | Which sequence space a bridge-originated unauthenticated `seq` belongs to | **Neither. It is local and advisory**, advances no high-water mark, and MUST NOT be used to reject. `POLL` carries one so an answer can be matched to its poll | Protocol Spec §10.2, §6.4 (**BF-17**) |
| **D40** | Whether a discard made before the MAC check may be attributed to the `src` it names | **No.** A counter raised before stage 9 is the **receiver's own**; only stage 9 onward may be published per node. Before authentication `src` is a claim, and attributing those discards would let any transmitter move another node's counters and another node's Home Assistant history | Protocol Spec §14.1 (**BF-19**) |
| **D41** | Whether the bridge sends §14's `ERROR` replies, and how they are addressed | **Registered sources only, rate-limited.** `error_min_interval_ms` default **1000**, runtime-settable; `src` the sender's own, `ctx_id` **`0`** (unknown, §5.5), `ref_seq` the offending frame's. A receiver MUST NOT adopt a zero `ctx_id`. Answering any `src` was rejected as a reflection vector: a spoofed frame would make the receiver transmit at an attacker's chosen rate. `BAD_CRC` and `BAD_VERSION` stay optional. New **§14.2** | Protocol Spec §14.2 (**BF-19a**) |
| **D42** | Which §16.2 topics get a normative payload now | **`lran/bridge/version` and `lran/<node>/diag/state` only**, in new §16.2.1, because both ship today and Home Assistant breaks on a rename. **`config/set` and `config/ack` stay undefined** until they have a caller — neither has an implementation, a configuration library or an inbound path, and a payload specified before its first caller is a guess with a version number. *Amended 2026-09-19:* the `config/*` payloads now have their caller, and **D48** defines them | Protocol Spec §16.2.1 (**BF-13**, **BF-19**; **BF-26**, **BF-23** deferred) |
| **D43** | Route for runtime configuration from Home Assistant | **The general `lran/<node>/config/set`, with `/lib/lran-config/` behind it**, for the bridge's parameters and every node's. A narrow single-purpose topic was rejected because it spends an HA-visible token that cannot be renamed; a serial-only lever was rejected because it leaves root rule 8 unmet on nodes that cannot be reflashed without a walk. See §3.6 | System PRD §9.4, Protocol Spec §16.7 (**BF-32**) |
| **D44** | Whether the parameter table is generated or hand-written | **A hand-written C++ table is the one source**, and every other copy is derived from it by code: firmware defaults and HA `number` discovery read it directly, and a host tool writes [`gatelink-config`](../gatelink/gatelink-config.md) for a check to diff, as `tools/ha/dump_discovery.cpp` does for `/ha/`. No generator, no YAML, and nothing maintained by hand against the header | Protocol Library Plan §4, System PRD §9.4, Protocol Spec §7.4 |
| **D45** | What answers `POLL` `poll_flags` bit 1 and `REQUEST_CONFIG` | **An unsolicited `CONFIG_ACK` with `op` = `GET_ALL`, with a `seq` from the node's status sequence space** (§10.2) — what simnode BF-6 already sends. It carries no MAC, for the reason `STATUS` carries none: a spoofed readback misreports configuration as a spoofed `STATUS` misreports state (§9.5). `CONFIG` `GET` and `GET_ALL` stay as the authenticated read. Retiring bit 1 and `REQUEST_CONFIG` was rejected: it breaks working simnode code and a published HA button, and costs an authenticated frame per readback | Protocol Spec §6.4, §7.4, §8.1, §9.2 |
| **D46** | Whether `param_id` is one namespace, and whose schema `0x12` is | **One namespace for the fleet, allocated in blocks per owner**: `0x0000`–`0x00FF` bridge, `0x0100`–`0x01FF` every node, `0x1000`–`0x1FFF` GateLink, `0x2000`–`0x2FFF` WellLink. Schema `0x12` keeps its value and becomes **node config v1**, carried by any node. No byte changes | Protocol Spec §7.1, §7.4 |
| **D47** | Where a parameter about a node is held | **Each parameter declares its owner**: the bridge, globally; the bridge, per node; or the node. The bridge applies its own half of a `config/set`, sends the node's half as `CONFIG`, and publishes one `config/ack` when both have an outcome. `config/state` shows the node's and the bridge's per-node values together, so HA sees one device with one configuration | Protocol Spec §16.7, Protocol Library Plan §4 |
| **D48** | The `config/set`, `config/ack` and `config/state` payloads (**closes D42's deferral**) | **One JSON topic per node, keyed by parameter name**, not `param_id`. HA `number` entities publish into it through a `command_template`. `config/ack` carries per-entry status and the **effective** value, and a new persistence outcome, **`unknown`**, for a `CONFIG` that got no `CONFIG_ACK`; the bridge resolves it by readback and publishes a second `config/ack` | Protocol Spec §16.7 (**BF-32**) |
| **D49** | What `persist_status` means on a node with no microSD slot | **The bridge persists to NVS.** §8.11's `APPLIED_NOT_PERSISTED` means *no usable nonvolatile store* — microSD on GateLink, NVS on the bridge — and the bridge reports it only when an NVS write fails. *Amended by D88 (2026-10-28):* the meaning names no device; GateLink's PHY group is in NVS, the rest of its parameters on microSD | Protocol Spec §8.11, §16.6 |
| **D50** | How a `GET` entry, a `GET_ALL` and a `RESTORE_DEFAULTS` are encoded | **A `GET` entry carries the expected `ptype` and `len` = 0. `GET_ALL` and `RESTORE_DEFAULTS` carry `count` = 0**, and a receiver ignores any entries it finds in one. What simnode BF-6 already reads | Protocol Spec §7.4, §8.10 |
| **D51** | An entry whose `len` does not match its `ptype` | **Rejected with `TYPE_MISMATCH`; the rest of the set applies.** `len` delimits the entry, so the frame stays parseable. Discarding the frame was rejected: it would break §7.4's per-entry results. What simnode BF-6 already does | Protocol Spec §7.4 |
| **D52** | What answers `RESTORE_DEFAULTS` | **The full effective configuration, as for `GET_ALL`**, so the bridge can republish `config/state` without a second readback. Simnode BF-6 answers with no results and changes to match | Protocol Spec §7.4, §8.10 |
| **D53** | What `persist_status` means for a read, and when `NOT_APPLIED` applies | **After a write, what was applied; after a read, whether the current overrides are persisted** (`PERSISTED` when there are none). `NOT_APPLIED` means nothing was applied: an unknown `op`, or a `SET` whose every entry was rejected | Protocol Spec §7.4, §8.11 |
| **D54** | Whether a dedup hit repeats `REQUEST_STATUS`'s or `REQUEST_CONFIG`'s follow-up frame | **No. A dedup hit repeats the ACK and nothing else**; the bridge recovers a missing follow-up with `POLL` bit 0 or bit 1. What simnode BF-6 already does | Protocol Spec §10.4 |
| **D55** | What `len` means in a `CONFIG` entry | **The total number of value bytes, and a multiple of the `ptype`'s unit width** (1, 2 or 4). `len / width` is the number of units: 0 for a `GET`, 1 for a scalar, N for an array. **A string is `ptype` = `u8`** with `len` its length. An entry the receiver cannot take — a `len` that is not a multiple, a value too wide to store, an array where the parameter is a scalar — is rejected alone with `TYPE_MISMATCH` (**D51**) and never discards the frame, so a node built before a type existed still reads a set that uses it | Protocol Spec §7.4 (**BF-32**) |
| **D56** | Whether the LoRa PHY parameters are runtime-configurable | **Yes, under new §12.4's commit-and-revert**, reversing §12.1's *"out of scope for v1"*. Frequency, SF, BW, CR and TX power become `/lib/lran-config/` parameters, held per node; the sync word, header mode and CRC stay contractual. One atomic `CONFIG`, last known-good persisted first, `phy_trial_s` (default 120) from apply, confirmation is a frame **received** on the new settings, and both ends revert on silence. **TX power stays clamped by D33** and BW by the envelope coupling; widening either is a decision, not a configuration change. A node that has not built the path answers `READ_ONLY`. The operator's reasoning, 2026-09-19: *"within reason configurability (aka ability to adapt on the fly) proves more successful in the long run and minimizes recompile changes"* | Protocol Spec §12.1, §12.4, §8.12; Protocol Library Plan §4 (**BF-33**) |
| **D57** | How a node answers a `GET_ALL` too large for one frame | **Several `CONFIG_ACK` messages, every one but the last marked `MORE_FOLLOWS`** — bit 7 of `count`, whose top two bits are unreachable because 193 bytes of payload hold at most 32 results. Schema `0x12` keeps its layout and offsets. The node walks its table in ascending `param_id` across the answer, repeats `op` and `persist_status` on every message, and sends at most **4** messages. A solicited answer repeats the request's `seq`, so **the bridge accepts more than one `CONFIG_ACK` per `seq`** and closes on the message with `MORE_FOLLOWS` clear. A repeated `GET_ALL` is answered by walking the table again rather than from the dedup cache, because a read applies nothing. The bridge never publishes `config/state` from an answer that did not complete; it abandons one on `config_readback_timeout_ms` and requests another | Protocol Spec §7.4.1, §11.4, §16.7.4; Protocol Library Plan §4 (**BF-32**) |
| **D58** | How the bridge resumes commanding a node after its own restart | **The bridge forces each node onto a new context after its own boot, with `ROLL_CONTEXT`** (`cmd` `0x12`, `arg` `0xA5`). The node verifies it under §9.4 steps 1–3 only, takes a new `ctx_id`, and clears its dedup cache and `rx_high_water`. Until a node's roll completes, the bridge refuses commands to it with a named reason. `ver` stays `2`. §2.3 has the mechanism; §3.7 has the answers and three additions | Protocol Spec §8.1, §9.4, §10 |
| **D59** | How a PHY change moves the fleet | **The bridge moves the fleet in two phases**, under spec v0.14's §12.4.1 to §12.4.4. The PHY group, the five PHY parameters and `phy_trial_s`, is set on `lran/bridge/config/set` alone. The bridge sends the whole group to every node on the old settings and abandons on any missing or refused answer. It then retunes and hears every node on the new settings by `POLL`, and only then commits itself and confirms each node with an authenticated `CONFIG` `GET`. A node without a usable nonvolatile store refuses the group with `READ_ONLY`. `PHY_REVERTED` (`0x0B`) and `lran/bridge/event/phy_reverted` report a revert. **W17**, a node that misses every confirming frame, closes after GateLink deploys. Accepted as drafted, 2026-09-24, §3.8 | Protocol Spec §12.4, §8.9, §16.7; Protocol Library Plan §4 (**BF-33**) |
| **D60** | Two PHY-group cases spec §12.4 leaves to other sections | **`RESTORE_DEFAULTS` keeps the committed PHY group**, in RAM and in the store, because resetting one node's PHY to D1's defaults takes it off the fleet's settings. **A PHY trial's `CONFIG_ACK` carries `APPLIED_NOT_PERSISTED`**, which is true of the trial values; §12.4.2 step 2's exclusion concerns a node with no usable store. Found building BF-33's library half; accepted by the operator 2026-09-24, §3.9. Spec v0.15 carries the text (§3.11) | Protocol Spec §8.10, §8.11, §12.4.2; Protocol Library Plan §4 (**BF-33**) |
| **D61** | How a provisioned node that is not deployed counts toward the PHY fleet | **A bridge per-node row, `deployed`** (`0x0081`, 0 or 1, default 0). A node that is not deployed is polled and watched only once heard this boot, as a bench node is; a deployed node is enrolled from boot. Setting the row takes effect at once, clearing it at the next restart. §12.4.1's fleet stays "a node the bridge polls". Found when §12.4.1 step 2 refused every change on the bench because 0x01 and 0x02 are polled and offline; accepted by the operator 2026-09-24, §3.10. Spec v0.15 carries the text (§3.11) | Protocol Spec §16.5, §16.6; Bridge Impl Plan (**BF-33**) |
| **D62** | Whether §16.2 names two topics the bridge already publishes | **Yes, both.** `lran/<node>/node/health/state` carries a node's schema `0xF0` health, and `lran/bridge/diag/publish/state` carries the bridge's publication counts. Their payloads stay the bridge's under §16.4. Home Assistant entities already bind to both names. Operator, 2026-09-25, §3.11 | Protocol Spec §16.2 |
| **D63** | Four PHY-change questions BF-33 slice 2 raised | **The specification adopts the bridge's answers to three and adds one rule.** An empty fleet is refused `phy_fleet_incomplete`. The bridge's own PHY rows answer `READ_ONLY` without a usable store. §12.4's step 1 no longer derives the backoff window from airtime, because `backoff_max_ms` is a lever. **New**: a commit write that fails reverts with `reason` `commit_failed` and publishes `phy_reverted`, which the bridge does not yet do. Operator, 2026-09-25, §3.11 | Protocol Spec §12.4, §12.4.1, §12.4.2, §16.7.5; Bridge Impl Plan (**BF-33**) |
| **D64** | Which `bandwidth_khz` values a set may carry | **125, 250 and 500 only**, the SX1262's points in this range. The parameter table lists them, and any other value is refused with a new §8.12 status, `INVALID_VALUE` (`0x05`). Operator, 2026-09-25, §3.11 | Protocol Spec §12.1, §12.4; `/lib/lran-config/` |
| **D65** | Whether `simnode_diag_enable` gates a bench node's answers | **No.** A bench node's `config/set`, `config/ack`, `config/state` and `cmd/ack` publish whatever the flag says, because each answers a request an operator made. `gate`, `detect`, `battery`, `solar` and `event` stay forbidden. Operator, 2026-09-25, §3.11 | Protocol Spec §16.6; Bridge Impl Plan (**BF-35**) |
| **D66** | How a streaming diagnostic avoids §16.2's retained `/state` | **A new leaf, `log`, never retained.** BF-27's `lran/bridge/diag/rxlog/state` becomes `lran/bridge/diag/rxlog/log`, so every `/state` topic stays retained. Operator, 2026-09-25, §3.11 | Protocol Spec §16.1, §16.2; Bridge Impl Plan §6.6.1 (**BF-27**) |
| **D67** | How Home Assistant recognises a repeat of a bridge event | **The bridge's events carry `boot`, the bridge's boot count, and `(boot, event_id)` is the key**, as `ctx_id` does in a node's key. The bridge keeps no boot count today. Operator, 2026-09-25, §3.11 | Protocol Spec §16.3, §16.7.5; Bridge Impl Plan |
| **D68** | How `CONFIG_ACK` reports an override (**W15**) | **Bit 7 of each result entry's `status` is `OVERRIDE`**, and bits 6:0 carry §8.12's value, as `count`'s bit 7 carries `MORE_FOLLOWS` (D57). Schema `0x12` keeps its ID and every offset. §13.2 routes a resized field to a new schema ID, and the exception is taken because no GateLink exists and every end that decodes `0x12` today can be reflashed. Operator, 2026-09-25, §3.11 | Protocol Spec §7.4, §8.12, §16.7.4; GateLink PRD R-5.3e |
| **D69** | When a node sends `status_reason` `CONFIG_CHANGE` (**W16**) | **When its effective configuration changes and no `CONFIG_ACK` reported the change.** The bridge answers it with a readback. Settled before GateLink M3 by operator decision, 2026-09-25, §3.11 | Protocol Spec §8.7; GateLink PRD |
| **D70** | What the bridge does when a retry draws `REJECTED_CTX` and the node may have executed the request | **An actuation command (`0x00`–`0x0F`), a `REBOOT` or a VE.Direct Restart ends unconfirmed, without §10.3's retry.** The bridge adopts the node's context and reports the request unconfirmed. Every other request keeps the retry. Operator, 2026-09-25, §3.12 | Protocol Spec §10.3, §10.7; Bridge Impl Plan |
| **D71** | How a node reports why it reset | **A `BOOT` event's `detail` carries `reset_cause`**, a new §8.14 enumeration. No layout changes. Operator, 2026-09-25, §3.12 | Protocol Spec §8.9, §8.14; GateLink PRD |
| **D72** | What a node does about an alarm event lost to a reset | **It sends `FIRE_ASSERTED` or `HARD_SHUTDOWN` again at boot while the condition is still present.** A duplicate alert is accepted. Operator, 2026-09-25, §3.12 | Protocol Spec §10.7; GateLink PRD |
| **D73** | Which frame refuses a write-class `HEX_REQ` | **`HEX_RSP(REJECTED_UNAUTHENTICATED)` at §9.4 step 3, and the `COMMAND_ACK` §9.4 names at steps 2, 4 and 5.** Operator, 2026-10-01, §3.13 | Protocol Spec §7.6, §9.4; GateLink PRD R-3.3e |
| **D74** | Whether a `HEX_RSP` repeats its request's `seq` | **Yes, whatever its `status`.** Operator, 2026-10-01, §3.13 | Protocol Spec §7.6; GateLink PRD R-3.3e |
| **D75** | Whether `write_enable/set` is retained | **No.** A bridge ignores a retained one and clears it. Operator, 2026-10-01, §3.13 | Protocol Spec §16.2; Bridge PRD R-3.5c |
| **D76** | Where the VE.Direct topics the spec did not list belong | **§16.2 lists `vedirect/charge/state`. §16.6 publishes a bench node's `hex/response`, `hex/audit` and `write_enable/state` whatever `simnode_diag_enable` says.** Operator, 2026-10-01, §3.13 | Protocol Spec §16.2, §16.6 |
| **D77** | Whether GateLink deploys on a StamPLC whose IN5–IN8 do not read | **Superseded by D83 (2026-10-24):** the premise was a firmware defect, and both StamPLCs read IN5–IN8. Was: **Yes. GateLink reads four inputs, IN1–IN4, and FIRE and the alarm output go unmonitored.** IN5 and IN6 stay in the PRD, the spec and the firmware as placeholders for a later hardware revision. Operator, 2026-10-12, §3.15 | GateLink PRD §3.2.5, R-3.5i; GateLink Impl Plan §3.2 |
| **D78** | A relay sequence whose output write failed | **`ACTUATOR_FAULT`, `0x13` in §8.2.** The bridge reports the command failed and sends it under no new `seq`. Operator, 2026-10-15, §3.16 | Protocol Spec §8.2 |
| **D79** | A sentinel for §7.2.2's `uint8` VE.Direct code fields | **`0xFF` = not available.** An `mppt_err` of `0xFF` triggers no push. Operator, 2026-10-15, §3.16 | Protocol Spec §7.2.2 |
| **D80** | How a node says an input is not sensed | **`node_flags` bit 7: the FIRE and alarm inputs are not sensed.** Operator, 2026-10-15, §3.16 | Protocol Spec §7.2.1, §7.2.8 |
| **D81** | What `CHARGE_INHIBITED`'s `detail` carries | **The deciding path: `0` not stated, `1` BMS, `2` VE.Direct.** Operator, 2026-10-15, §3.16 | Protocol Spec §8.9 |
| **D82** | Where GateLink PRD R-6.4c's Ah drawn travels | **A new schema, `0x13`, GateLink status v2: `0x10` and `ah_drawn_dah`.** Operator, 2026-10-15, §3.16 | Protocol Spec §7.2.10 |
| **D83** | Which inputs GateLink deploys on, now that IN5–IN8 read | **Six. FIRE on IN5 and the 1050's alarm output on IN6**, each sent as an event on its rising edge (PRD G-9, G-10). GateLink never sets `node_flags` bit 7; D80's bit stays in the spec for a node that cannot sense them. D72 and M3 apply again. Supersedes D77. Operator, 2026-10-24, §3.17 | GateLink PRD §3.1.4, §3.2.5, R-3.5i, R-3.5l; GateLink Impl Plan §3.2 |
| **D84** | A sentinel for §7.2.3's `cell_temp_c` | **`INT8_MIN` = not available**, as GateLink already sends under root rule 6. Operator, 2026-10-28, §3.18 | Protocol Spec §7.2.3 |
| **D85** | How `bms_flags` says bits 1–5 are unknown | **They are unknown while `bms_alarms` is `UINT16_MAX`**, written zero and not read; the bridge publishes `null`. No new schema. Operator, 2026-10-28, §3.18 | Protocol Spec §7.2.3, §7.2.7 |
| **D86** | What `BMS_ALARM`'s and `MPPT_ERROR`'s `detail` carry | **`BMS_ALARM`: `bms_alarms` at the event. `MPPT_ERROR`: `mppt_err` in the low byte**, and `0` when a node reports the error clearing. Operator, 2026-10-28, §3.18 | Protocol Spec §7.3, §8.9 |
| **D87** | Whether §10.1's true-entropy rule binds a roll's `ctx_id` | **Yes, and the firmware changes.** GateLink's `ROLL_CONTEXT` and `lran ctx new` draws move to a true source, such as a word drawn during a BLE window and held for the roll. Operator, 2026-10-28, §3.18 | Protocol Spec §10.1; GateLink Impl Plan |
| **D88** | Amends D49: what `APPLIED_NOT_PERSISTED` names | **The store that holds the parameter is absent or a write to it failed.** The spec names no device; a node's plan says which store holds which group. Operator, 2026-10-28, §3.18 | Protocol Spec §8.11; GateLink Impl Plan §6.4 |
| **D89** | Which input board GateLink deploys on | **The repaired v1.1 board**, after Q1 and Q3 are swapped, R1 to R3 changed to 10 kΩ, new firmware per D90, and a brief bench test and soak. v2.0 follows per D91. Operator, 2026-11-03, §3.19 | GateLink handoff; GateLink Impl Plan §3.2 |
| **D90** | How GateLink inhibits an input on the input board | **A config row, `input_mask` (`0x1013`)**: bits 0 to 3 name IN3 to IN6, a named input reads clear below the debounce, the default is 0 and the card holds it. IN1 and IN2 are out of its reach. `node_flags` bit 7 stays unset and HA reads the row from `config/state`, so the spec needs no revision. Operator, 2026-11-03 and 2026-11-11, §3.19, §3.20 | GateLink Impl Plan; `docs/gatelink/gatelink-config.md` |
| **D91** | Input board v2.0's PCB and build date | **The PCB was designed, reviewed, fabricated and fitted.** The operator tested the board and fitted it before the return to the gate on 2026-12-03, and it has run there since. M27 no longer gates it. Operator, 2026-11-03 and 2026-11-04, §3.19. Closed 2026-12-26 on the GateLink engineering log's entries of 2026-12-03 and 2026-12-26 | [`LRAN-Input-Board-v2.0-Brief`](../gatelink/LRAN-Input-Board-v2.0-Brief.md) |
| **D92** | Whether GateLink deploys before the v2.0 input board, and on what | **Temporarily, with no input board**, to gather field data through the freezing weather, the charge-inhibit close-out above all. It amends D89 for that period: `input_mask` is 15, `lran_1_fire` and `lran_1_hard_shutdown` are off as a backstop, and v2.0 replaces the arrangement per D91. The images also carry `display_mode`, the panel's status lines, G2's `0x8D` record and `/ved.log`. Operator, 2026-11-11, §3.20. **Ended 2026-12-03** with the v2.0 input board fitted: `input_mask` is 0 and both automations are on (§3.20) | GateLink handoff and engineering log, 2026-11-11 |
| **D93** | Whether GateLink's charge inhibit stops the MPPT, and where that control lives | **GateLink's firmware stops the MPPT's charger while the pack is too cold to charge**, and restarts it once the pack is warm again. HA does not hold the control. The threshold is `charge_inhibit_temp_c` (`0x1043`), and a new config row disables the action, enabled by default. With no fresh BMS temperature, GateLink restarts the charger. It amends PRD R-3.3b's transport-only rule for this one write. Operator, 2026-11-16 and 2026-12-03, §3.21 | GateLink PRD R-3.3b, R-6.4; GateLink Impl Plan |


### 3.1 Notes on D32 and D33

Both were settled on **2026-08-30**. Their outcomes are written up in the owning
documents; what follows is the part that has no other home.

> **D33 was reopened on 2026-09-06.** This subsection is left as written — it is the record
> of what was decided and why on 2026-08-30, and rewriting it would destroy the thing that
> makes it useful. **§3.3 records what changed.** Read them in that order.

**D32 — RadioLib.** Rejected alternatives: Heltec's own library, convenient on one
board, useless on the StamPLC carrier, and it would have forced a second driver for
GateLink; a raw Semtech HAL, more control than this project needs plus CAD, calibration
and TCXO handling to write from scratch.

*Consequences, and they are standing ones.* **Pin the RadioLib version in every
`platformio.ini`** — a driver shared by four firmwares is not a thing to let float. The
two settings that fail silently on the Heltec V3, **TCXO reference voltage** and
**DIO2-as-RF-switch**, belong in the injected board config (Protocol Spec §12.2) from
the first commit, not discovered per firmware.

**D33 — fixed channel at §15.249 power.** Status is *settled, with standing conditions*.
Losing any one of the three reopens it:

1. TX power stays at or below the 15.249 ceiling. This is **EIRP**: conducted power plus
   antenna gain. With a 2 dBi antenna the conducted figure is around −3 dBm. **Record
   conducted power and antenna gain separately** or the number cannot be audited.
2. Aggregate channel occupancy stays low — a handful of nodes at status cadence.
3. The ambient survey (**M20**) finds no co-channel occupant on the chosen frequency.

**This is not a compliance determination.** Confirm the radio modules' own FCC grant
conditions — antenna type and gain, and what each grant assumes about power and hopping
— **before D1 fixes a number**.

**On the site's existing 915 MHz equipment** (four YoLink temperature sensors and a
switch, on a YoLink hub, all inside the dwelling): this has **no bearing on the
operating mode**. Part 15 compliance is per device; a certified product nearby
establishes that *some* compliant mode exists, not that this one is it. It bears on
channel selection and CAD tuning instead — see §2.1 and Protocol Spec §12.3.

### 3.2 D34 — why a split, and why it lands in the protocol library

Settled **2026-08-31**, closing **W12**. The specification asked "where do steps 4–6
live" as one question; it is two, and asking it as one is why it stayed open.

**Steps 4, 5 and the high-water update in step 6 are validation against receiver
state** — the same logic on every side, no allocation, no I/O, clock injected.
**Dispatch is node behaviour** and stays in the application. `CommandGate::check()`
returns `Execute` / `ReturnCached` / `Reject`; it never executes anything.

*Why `/lib/lran-protocol/` rather than a new library or four applications.*

1. **`Counters` already owns `rx_rejected_seq` and `rx_dup_command`**, and
   `total_dropped()` already sums the first. Until the incrementer shares that
   `Counters` instance, schema `0xF0`'s `rx_dropped` under-reports on exactly the
   frames that move a gate. An incrementer in a different library from the counter
   struct recreates the split that produced the v0.5 naming drift.
2. **`Reassembler` is the precedent and settles the scope question**: per-peer,
   stateful, `now_ms` injected, no allocation, returns a `Status`. `CommandGate` is
   the same shape. If reassembly is in scope, this is.
3. **`Status` must gain `DuplicateCached` and `RejectedSeq`** so `Counters::bump()`
   stays the single mapping point — its `-Werror=switch` guard only works if the
   values are in the enum, which they cannot be from outside the library.
4. A separate `/lib/lran-rx/` would need `Frame`, `Status`, `Counters`, `AckResult`
   and `seq_newer`. A library whose entire surface is another library's types is a
   header with a build system attached.

**Rejected:** leaving it to each application. §10.4 is not advisory — a relay pulse is
not idempotent — and four independent implementations of a replay check is three too
many.

**Consequences.**

> **Three of these consequences were amended on 2026-09-11** — the precondition, the
> cost, and where the high-water mark advances. The list is left as written: it is the
> record of what was decided on 2026-08-31. **§3.2.1 records what changed.** Read them in
> that order.

- **`check` and `record` are two calls.** The cached value is the *result of
  execution*, so one call cannot produce it, and caching before execution would
  return a success ACK for a command that then failed.
- **`check → execute → record` must be atomic with respect to frame arrival**, and is
  recorded as a documented precondition in the manner of `Reassembler`'s monotonic
  clock rather than engineered around. A retry landing inside that window finds no
  cache entry *and* fails the `seq` check, answering `REJECTED_SEQ` where §10.4
  requires the cached ACK. Unreachable on a single-threaded receive loop, which is
  what both sides use. **§10.4 is silent on this window** — a specification gap
  recorded rather than patched locally.
- `dedup_cache_depth` (§10.4, default 8) becomes a `/lib/lran-config/` parameter,
  runtime-settable.
- Cost is **32 B per peer** — the gate holds one `ctx_id` and entries store
  `(seq, result, detail)`. 32 B on a node, 160 B on a five-node bridge.
  `reset_context()` clearing the cache then falls out for free, which is exactly
  §10.4's "lost on reboot, which is correct."

**The deadline is later than the specification implied, and this is the useful part.**
§9.2 makes **every authenticated type bridge → node** — `COMMAND`, `CONFIG` and
write-class `HEX_REQ`. Nodes emit only unauthenticated frames, so **on the bridge
steps 4–6 apply to an empty set today**. The deadline is therefore not "before the
second firmware is written" but **before the first firmware that accepts a
`COMMAND`**: simnode `ROLE_GATELINK` at **B0**, and GateLink **M3**. `ROLE_RANGE`
echoes unauthenticated `PING`, so **W12 does not block the range test firmware**.
Land `CommandGate` as library milestone **P8**, before B0.

### 3.2.1 D34 amended — the execution window, 2026-09-11

**D34 is amended, not reopened.** The split and the placement stand. Three consequences
change, on the recommendations of
[`LRAN-P8-CommandGate-Brief`](./LRAN-P8-CommandGate-Brief.md), which the operator
accepted in full on 2026-09-11 and which is now superseded.

**What was wrong.** §3.2's second consequence rested on a premise: no frame arrives
between `check()` and `record()`, because every receiver runs a single-threaded receive
loop. GateLink Impl Plan §5.2 contradicts it — frames arrive in `lora_task`, commands
dispatch in `app_task`, the relay pulse runs in `io_task`. The library plan compounded
it by having `record()` advance the high-water mark after execution, where spec §9.4
step 6 advances it before dispatch. Together they let a bridge retry arriving mid-pulse
pass step 4 (no cache entry yet) and step 5 (mark not moved) and **execute a second
time**. Spec §9.4 had named the falsifier — *revisit if a receiver ever dispatches
asynchronously* — and nothing tracked it.

**What was decided.**

| # | Question | Decision |
|---|---|---|
| 1 | Where the high-water mark advances | **In `check()`, when it returns `Execute`** — spec §9.4's own order. A command whose execution fails has still consumed its `seq`, and the failure is its cached result |
| 2 | What a retry inside the window receives | **Nothing.** `check()` holds the entry **in flight**; a retry finding it gets the new verdict `InFlight`, is counted in `rx_dup_command` and is not answered. The bridge's next retry receives the real result. Rejected: answering `REJECTED_SEQ`, which has the bridge report "rejected" for a command being carried out; and synchronous execution, which blocks `lora_task` for a pulse |
| 3 | Cache capacity against the 1–32 runtime depth | **32 entries of static storage, depth runtime-settable 1–32.** 128 B per peer — 640 B on a five-peer bridge. §3.2's "32 B per peer" was the default depth's cost, not the range's |
| 4 | Where the amendment is recorded | Here, in Protocol Spec **v0.11** §9.4 and §10.4 (**no wire change**), and in the library plan's §3.10 — in the same branch as P8's code |
| 5 | Sequencing | P8 on its own branch from `main`, independent of B2 |

**Consequences.**

- **`Status` gains three values, not two.** `RejectedSeq` and `DuplicateCached` as §3.2
  said, and **`DuplicateInFlight`**, which also bumps `rx_dup_command`. It is held apart
  so a field log does not read "DuplicateCached" for a frame that received no answer.
- **The precondition is withdrawn**, not restated. Library P8's test suite carries the
  falsifier it never had: a second `check()` before `record()` must return `InFlight`,
  never `Execute`, and that test fails against the API as first specified.
- **An in-flight entry can be evicted** if `dedup_cache_depth` newer commands are
  accepted before it completes. Its retry then falls to step 5 and is refused — never
  executed twice — and `record()` reports the loss so the caller can log it.
- **Still open, and not part of this amendment:** what GateLink's `COMMAND_ACK` waits
  for — pulse complete, or gate confirmed. It sets how often the window is hit, not what
  happens in it. GateLink **M3** needs the answer.

---

### 3.3 D33 reopened — what M21 found, 2026-09-06

**The mechanism worked as designed.** §3.1's standing condition 1 required the modules' own
FCC grant conditions to be confirmed *before D1 fixes a number*. M21 did that, and the
confirmation did not support the premise. Full record in
[`LRAN-M21-FCC-Grant-Findings`](./LRAN-M21-FCC-Grant-Findings.md) and its implementation
companion [`LRAN-M21-Handoff`](./LRAN-M21-Handoff.md).

**What the grants say.** Heltec V3 — `2A2GJ-HTIT`, **finished-product certification, not
modular**, LoRa DSS 125 kHz at ≈13.5 dBm and DTS 500 kHz at ≈13.9 dBm over 902.3–914.9 and
903.0–914.2 MHz respectively, with an **internal 3.0 dBi antenna declared and fixed**.
Seeed Wio-SX1262 — `Z4T-WIO-SX1262`, **single modular approval**, 92 mW (≈19.6 dBm), with
a grant condition that the antenna **must not be co-located or operating in conjunction
with any other antenna or transmitter**.

**Three findings, in order of consequence.**

1. **Neither module is certified under §15.249.** Both are §15.247. D33's premise named a
   different rule section from the one either module was tested against.
2. **D33's operating mode exists inside those grants only at BW500.** Both manufacturers
   split LoRa the same way — 500 kHz as DTS, 125 kHz as DSS, i.e. as frequency hopping. A
   single fixed 125 kHz channel is too narrow for DTS and is not hopping, so it is neither.
   **This is what makes `BW` and the rule section one decision**, and it is D1's fourth
   bound (§2.1).
3. **The grants do not transfer, permanently.** Four independent grounds: LRAN runs custom
   firmware and drives the PHY arbitrarily through RadioLib (D32); the Heltec grant is not
   modular; the Heltec antenna declaration excludes the external antenna every deployment
   and range test uses; and **co-located LoRa, WiFi and BLE are a hard project requirement**,
   which the Wio's modular grant forbids outright. The fourth is recorded as **closed, not
   deferred**, so it is not re-opened later as an option.

**The operative frame is §15.23 (home-built devices)** — not more than five units, personal
use, not marketed, builder expected to follow good engineering practice and aim at the
applicable technical standards. **Corollary, and it is a standing one: no LRAN node may be
represented as FCC certified**, and no "Contains transmitter module FCC ID: …" label may
appear in the README, a LICENSE header, an enclosure label, or HA device metadata.

**D33's chosen ceiling survives its reasoning.** §15.249 was the only rule section
permitting a single fixed narrow channel, and it happens also to be sufficient — the
2026-09-04 walk closed at 0 % PER at all six positions at that ceiling. What is replaced is
the *justification*, not the number.

**One arithmetic correction to §3.1's condition 1.** It states a conducted figure of "around
−3 dBm" from a 2 dBi antenna. The fitted antenna claims **3.0 dBi**, so the conducted
ceiling is **−4 dBm**. The requirement to record conducted power and antenna gain
**separately** is unchanged and is now more important, not less: the findings note uses
*different* gain assumptions for compliance and for link budget, and a single combined EIRP
figure cannot be re-derived into either.

**What reopening D33 does and does not block.** It does not block the range test firmware,
which already clamps to this ceiling and logs both terms. It blocks **D1 fixing a number**,
which was always the gate.

### The clamp is now verified over the air — 2026-09-07

**Until this date, "the number the firmware computed is the number the PA emitted" was
assumed.** `clamp_conducted()` is host tested and the ceiling arithmetic is host tested, but
nothing had ever confirmed the clamp *over RF*. The §7.6 EIRP sanity check closed that gap.

The sweep plan requests `kSx1262MaxDbm` (**+22 dBm**) for its high point and relies entirely
on the clamp to bring it to the ceiling. **A failed clamp would present as a 26 dB step, not
a 5 dB one** — a compliance fault rather than a measurement error.

**Result: the highest conducted power reaching the air was −4 dBm against a −4 dBm ceiling
for the fitted 3.0 dBi antenna, at three tape-measured distances, in three runs, on both
board profiles.** Traces `2026-09-07-eirp-sanity{,-xiao,-swap}.csv` in `docs/rangetest/data/`;
procedure in `docs/rangetest/EIRP-SANITY-CHECK.md`; full account in the range-test
engineering log for 2026-09-07.

**This is evidence for the §15.23 good-engineering-practice record, and it is not a
compliance determination** — that needs a calibrated field-strength meter at 3 m, per
§7.6 §6. What it establishes is that the ceiling this register specifies is the ceiling the
hardware applies.

**A module difference was found and does not disturb the ceiling.** The Wio-SX1262's
`(TX − RX)` sits **3.37 dB below** the Heltec's, reproduced across two runs. Reciprocal RSSI
cannot say whether that is a weaker PA or an optimistic RSSI reading, and **it does not need
to**: a weak PA sits further under the ceiling, and an optimistic RSSI implies the Wio's
transmit equals the Heltec's, which passed the clamp check directly. **Neither reading puts
either module over.** Findings §7.5 had budgeted ~3 dB for the requested-to-connector gap
and left the Wio's share unmeasured; it now has a bound.

**Confirmed in the field 2026-09-09, and it is not a bench artifact.** B1b measured
`init_rssi − resp_rssi` at **−2.91 dB** at G1 (−84 dBm) and **−3.27 dB** at the gate
(−100 dBm), against **−0.15 and −0.43 dB** on two Heltec-Heltec sweeps in the same capture
and −0.51 to −0.85 dB across all six positions of the 2026-09-04 walk. The instrument's own
bias is therefore about 0.5 dB and the module figure sits well outside it, at two geometries
16 dB apart in received power. **The compliance argument above is unchanged** — it already
covered both readings of the asymmetry.

**B1b's Heltec A/B separated the transmit term from the receive term — a first, and the
degeneracy is broken by substitution rather than permutation.** All three of B1b's gate sweeps
put the responder in one place, resting on top of the gate controller enclosure with the
antenna vertical, with one initiator untouched in the office throughout; only the responder
board changed, so path loss cancels. From `sum/2` of **−98.94 dBm** (Wio) against **−89.69**
(Heltec), and the `(init − resp)` figures of −3.27 and −0.43 dB:

| term | value |
|---|---|
| `(TX+RX)_wio − (TX+RX)_heltec` | **−9.25 dB** |
| `(TX−RX)_wio − (TX−RX)_heltec` | **−2.84 dB** |
| **TX_wio − TX_heltec** | **≈ −6.0 dB** |
| **RX_wio − RX_heltec** | **≈ −3.2 dB** |

**Carry the caveats with the numbers.** The sum term rests on **one pair of sweeps**, and
placement at that mount is worth 2.10 dB (sweep 3, still being placed, read −91.79), so each
split term carries roughly **±1 dB**. The difference term is measured twice, at two geometries
16 dB apart, and matches the bench — **split approximate, difference firm.** One repeat,
alternating Wio–Heltec–Wio at the same mount, would settle it.

**The ruling against role permutation is unchanged and still applies.** For any pair,
`P_ij − P_ji = (TX_i − RX_i) − (TX_j − RX_j)`; swapping roles cannot reach the sum term. What
§7 lacked was an absolute reference, and a second node at the same mount turns out to be one.
**Do not run further role permutations.**

**The compliance conclusion above is strengthened, not disturbed.** §7.6 check 3 backed every
measurement out **below** its calculated figure on both boards, so neither transmits above its
setpoint, and a Wio delivering ~6 dB less at the same commanded power sits **further under**
the ceiling. **Check 2's pass on both boards is not in tension with a 6 dB inter-board
difference** — it is a step-size test (5 dB expected against 26 dB for a broken clamp) and is
blind to a common-mode offset in delivered power by design.

**The consequence for GateLink, which is a Wio node.** B1b's gate sweep was taken with the
Wio, so its 0 % PER and every margin figure already carry this penalty — **those are the
deployed numbers.** The new option is that **a Heltec at the gate would see ~9 dB more
margin**, which belongs to GateLink's module choice alongside the SF question in §2.2.

### 3.4 D1 and D33 — what was chosen, 2026-09-10

**Closed on the evidence already in hand. No new measurement was taken, and none was
owed** — §2.1's four bounds had all reported (M6 2026-09-09, M20 2026-09-05, M21
2026-09-06). The options were assembled in
[`LRAN-D1-PHY-Decision-Brief`](./LRAN-D1-PHY-Decision-Brief.md), which is **superseded by
this section** and is kept as the dated record of how the choice was framed.

| Parameter | Fixed at | Why |
|---|---|---|
| Rule section | **§15.249, Envelope A** | Closed 0 % PER at its own ceiling on both bearings. Nothing measured asks for Envelope B |
| `BW` | **125 kHz** | Forced by Envelope A, and fixed in the same motion per §2.1's fourth bound |
| Frequency | **917.4 MHz** | §5.4's two independent scorings agree, and 917.4 wins on the one using all seven sites |
| `SF` | **9** | About 13 dB of tail margin, bought with a runtime-configurable number |
| `CR` | **4/5** | Nothing measured constrains it, and extra FEC does not repair a packet that never arrived |
| TX power | **−4 dBm conducted**, 3.0 dBi antenna | The D33 ceiling. The SX1262's −9 dBm floor measured *worse* — 12.5–25 % PER at SF7 on 2026-09-04 |

**The SF choice is the only contested one, and it was decided on the cost of being
wrong.** W9 wants SF7, which keeps Protocol Spec §12.3's media-access defaults valid as
written. B1b wants SF9, because the worst single SF7 probe at the gate reached a **2.2 dB
margin at −119.0 dBm** against 15 dB of per-test-point RSSI spread, and both node sites are
obstruction-limited rather than distance-limited — seasonal foliage moves a tail that is
already near zero. **SF9's cost is `backoff_max_ms`, a number changed from an HA dashboard.
SF7's risk is a USB reflash at a gate with no OTA**, because PHY parameters are deliberately
not runtime-configurable (Protocol Spec §12.1). Spend the cheap knob to protect the
expensive one.

**A hardware route to the same margin existed and was not taken.** A Heltec at the gate
would see about 9 dB more margin than the Wio-based node. It is a board change against a
configuration change, and the configuration change is cheaper. Recorded because it stays
available if GateLink's radio is ever revisited for another reason.

**What moved with the decision.** Protocol Spec **v0.10** carries all of it: §12.1 states
the fixed parameters, §12.3 raises `backoff_max_ms` to **1500** above SF9's 1107 ms
full-frame airtime, and §15.1's table is confirmed to be on the BW125 / CR 4/5 basis this
decision fixes, closing **M19** and **W7**.

**Two things stay under observation, and neither reopens D1 on its own.**

- **`cad_backoffs` is the instrument for the channel.** M20 measured 125 kHz every 200 kHz,
  so **37.5 % of the band was never looked at** and a transmitter sitting entirely in a gap
  is invisible at any level. §12.3's defaults were also chosen against an empty channel.

  > **That instrument cannot do this job, found 2026-09-17 — see M25.** `cad_backoffs`
  > counts a **busy CAD only**, which the bridge answered the same day with `cad_free`;
  > and a LoRa CAD detects a LoRa preamble **at the configured spreading factor**, so it
  > is blind to the property's Z-Wave and Insteon FSK at any signal level, and to LoRa at
  > another SF. **D33's status is unchanged here** and this is not a reopening — it is the
  > record that the check named against standing condition 3 cannot fire. M25 builds one
  > that can; M26 completes the §3.1 inventory it would be read against.
- **The range-test firmware still transmits on the provisional 915.0 MHz**, which is
  `weather-island`'s own peak. It is a bench instrument and this is not urgent, but a re-run
  on the old channel produces data that will be distrusted later.

---

### 3.4.1 D1's frequency confirmed, and D33's standing condition 3 answered, 2026-09-20

**The operator accepted 917.4 MHz on 2026-09-20, and every parameter in §3.4 stands
unchanged.** [`LRAN-D1-Frequency-Change-Brief`](./LRAN-D1-Frequency-Change-Brief.md)
proposed moving to 917.2 MHz; the brief is **superseded by this section** and is kept as the
dated record of why the question was asked. Its §6 list of what would move is **not
executed**: no constant changes, no boot banner, no test assertion, no specification
revision and no board is reflashed. **`ver` stays 2 and no citation sweep is triggered.**

**The measurement is brief §5's parallel run**, and it is the first direct look at the
chosen channel over a full day. Both receivers ran `firmware/chan-capture/` over the same
24 hours, 2026-09-19T17:56:58Z to 2026-09-20T17:56:58Z, 8,634,999 samples each with one
skipped sample each and no gap. Full reading in
[`LRAN-D1-Parallel-Capture-Analysis`](./LRAN-D1-Parallel-Capture-Analysis.md); the bridge
engineering log's 2026-09-20 entry has the same figures as a dated record.

| | 917.4 MHz | 917.2 MHz |
|---|---|---|
| Occupancy above −110 dBm | **0.2095 %** | **0.3050 %** |
| Hours carrying more occupancy | 0 of 24 | **24 of 24** |
| −90 to −80 dBm buckets | **68** | **713** |

**917.2 MHz fails brief §5.3 test 1** on its occupancy and episodic-source conditions.
Hour-by-hour occupancy on the two channels correlates at **r = 0.978**, so the property's
own activity moves both receivers together and the 917.2 MHz excess is attributable to the
channel rather than to a schedule. The excess is not the receivers' gain difference either:
a source reaching 917.4 MHz 8 dB down would appear in the −100 to −90 dBm band, and that
band tracks across the two files at 838 buckets against 1043.

**The choice is between one characterised occupant and two unidentified ones.** 917.2 MHz
carries an aperiodic source near −89 dBm in **all 24 hours**, not the six the first capture
suggested, and it is unidentified. 917.6 MHz has its own unexplained bursts at −45 to
−47 dBm. 917.4 MHz's only structured occupant is the Davis, whose airtime is now measured.
**Day 2 at 917.6 MHz is not needed for D1**: it was to run only if day 1 ruled out
917.2 MHz, and day 1 ruled 917.2 MHz out instead.

#### D33 standing condition 3 is not met as written, and D33 is not reopened

**§3.1's condition 3 reads "the ambient survey (M20) finds no co-channel occupant on the
chosen frequency."** That is false for 917.4 MHz and has been since 2026-09-18: the
property's **Davis Vantage Pro2** transmits there. §3.1 says losing any one of the three
conditions reopens D33, so this has to be settled rather than noted.

**It is settled by characterising the occupant instead of denying it.** Day 1 measured the
Davis over 660 occurrences: a fitted period of **130.6882 s** with a median residual of
**0.54 s**, a burst of about 6.7 ms, a duty cycle of **0.005 %**, and an overlap with a
maximum-length SF9 frame of about **0.85 %** before any retry. A retry reuses `seq` and goes
out within `backoff_max_ms` = 1500 ms, so it cannot land on the same hop. **That is not a
threat to the link, and no collision mitigation beyond the existing retry is indicated.**

**Condition 3 is therefore restated, and this is the version to test against:**

> **3.** Every co-channel occupant on the chosen frequency is **identified or
> characterised**, and their aggregate airtime leaves the link's measured margin intact. An
> occupant that is neither identified nor characterised reopens D33; a characterised one
> with negligible airtime is recorded here and accepted.

**The Davis is recorded as an accepted occupant under it.** So is the −93 dBm episodic
source, which appears at all three candidate frequencies and therefore separates none of
them — characterised as to airtime, still unidentified as to source.

**Two occupants stay open under this condition and neither reopens D33 on its own**, because
neither is co-channel at a level that touches the margin: the aperiodic −89 dBm source on
917.2 MHz, which is not a frequency LRAN uses; and a single wideband event at
2026-09-20T13:25:22Z that read −42 dBm at 917.4 MHz and −39 dBm at 917.2 MHz in the same
second, one second wide, once in 24 hours.

**What replaced the instrument, and what did not.** §3.4 recorded that `cad_backoffs` cannot
test this condition, and v0.12 recorded that its named check cannot fire. The instrument is
now `firmware/chan-capture/` plus `tools/simctl/rssi_analyze.py`, which sample the channel
directly at about 100 samples a second regardless of modulation or spreading factor.
**M20's own limit is not lifted**: it measured 125 kHz every 200 kHz, so 37.5 % of the band
is still unlooked-at, and every "clear" verdict in §5.4 still carries that bound. What day 1
establishes is the **chosen channel**, continuously, not the band.

**§3.1 and §5.4 are left as written.** They are dated records of what was decided and
measured on 2026-08-30 and 2026-09-06, and this section is where the change lives.
**§5.4's attribution of the 915.8–916.4 MHz cluster is unchanged and still unconfirmed**:
both day-1 receivers were 125 kHz wide and at least 1.2 MHz away, so this measurement says
nothing about that cluster. **M26** still owns it.

**One caveat on the tooling, and it does not affect the figures above.** `periodicity()` in
`tools/simctl/rssi_analyze.py` reports this same Davis as "not periodic" once a capture runs
a full day, through two defects that only appear at that length. It is **unfixed by operator
direction**, since no further capture is planned. Every period and residual quoted here was
computed by seeding a fit with a known period and reading the residuals directly.
`firmware/chan-capture/CLAUDE.md` and the function's own docstring carry the warning.

---

### 3.5 D35–D42 — the spec v0.12 set, 2026-09-16

**Eight questions raised during bridge B3a and simnode B0, decided together because they
were holding B3b.** Each had been recorded in the engineering-log entry that raised it and
left unpatched; `LRAN-Spec-v0.12-Brief` collected them with options, the operator accepted
every recommendation on 2026-09-16, and the brief is **superseded**.

**One property was checked across the whole set, and it holds.** No answer changes a frame
layout, a header field, an enumeration value, a schema or the authentication scope, so
`ver` stays `2` and no test vector regenerates. On a fleet with no OTA that is the
difference between a document change and a walk to every node. Two of the rejected options
would have broken it: spending a `reserved` bit in `COMMAND_ACK` (D36) and raising §3.1's
reassembly cap (D38).

**Three answers are worth reading for their reasoning rather than their outcome:**

- **D41 rejected the obvious answer.** Answering any `src` with an `ERROR` before the
  sender is authenticated makes the receiver a reflection: one spoofed frame, one
  transmission, at a rate the attacker picks, on a channel the whole fleet shares. Silence
  was the other candidate and costs the field diagnosis the counters exist to give. The
  rate-limited middle keeps the diagnosis and bounds the exposure to addresses already in
  the registry.
- **D38 is a contradiction, not a gap.** §11.4 called `CONFIG` fragmentable and §3.1 capped
  a reassembled set at exactly what one frame already carries. Both statements had been
  read many times; neither had been read against the other until BF-6 asked what a repeated
  `CONFIG` does.
- **D40 is the specification catching up to an implementation that was right.** BF-19 could
  not build §14.1's "per node by the bridge" as written and published the aggregate
  instead, recording why. The rule now says what the bridge does.

**Not decisions, and recorded elsewhere.** The ninth question — whether the SX126x can
filter node addresses in LoRa mode — was a fact, not a choice: it is **M24**, verified
against the datasheet, and it costs Protocol Spec §17.1 a mechanism it relied on, now
**W14**.

---

### 3.6 D43–D57 — runtime configuration from Home Assistant, 2026-09-19 and 2026-09-20

**The operator chose the general route on 2026-09-19 (D43) and accepted all eight
recommendations of `LRAN-Config-Set-Brief` the same day**, which is superseded. Six became
D44–D49. The other two were not choices: the bridge's parameter list is written into
Protocol Library Plan §4 for review, and **BF-32** owns the build.

**The property §3.5 checked holds again.** No answer changes a frame layout, a header
field, an enumeration value or the authentication scope. D46 renames schema `0x12`
without changing its value, and D45 defines a reply the specification had left
unwritten, so `ver` stays `2` and no test vector regenerates.

**Two answers are worth reading for their reasoning:**

- **D45 writes down what an implementation already did.** The specification offered three
  ways to request a readback and defined a reply for one. Simnode BF-6 answered the other
  two with an unsolicited `CONFIG_ACK`, which contradicted §9.2's reason for leaving
  `CONFIG_ACK` unauthenticated. The rule now says what the simnode does, and why that is
  safe, as D40 did for BF-19.
- **D44 resolves a disagreement BF-23 had already made moot.** System PRD §9.4 said
  *generated*; Protocol Library Plan §4 said *hand-written, maintained by hand*. BF-23
  generated `/ha/` from the firmware's own `discovery.cpp`, which showed that a
  hand-written table and code-derived outputs are compatible.

**D50–D54 came from the v0.13 read-through the same day**, and the operator accepted each
recommendation. Each fills a gap in §7.4, §8.10, §8.11 or §10.4 that simnode BF-6 had
already filled locally. Four adopt what the simnode does. D52 does not: the simnode answers
`RESTORE_DEFAULTS` with no results, which would leave the bridge unable to republish
`config/state` without a second readback. The read-through also opened **W16**, on when a
node sends `CONFIG_CHANGE`, and left it to GateLink.

**D55 and D56 came from the operator's reading of the brief**, later the same day, and
neither adopts an implementation's behaviour the way D45 and D50–D54 do.

- **D55 generalises `len`.** The operator read it as a unit count and asked which it was.
  Defining it as a byte count that is a multiple of the `ptype`'s width answers both: a
  scalar is one unit, a string is `u8` bytes, and an array needs no new `ptype`. Nothing on
  the wire changes, because every value defined today is one unit wide.
- **D56 reverses a v1 scope decision, and the specification had already named the
  mechanism.** §12.1 said PHY parameters were not runtime-configurable, *"if this is ever
  wanted it needs a commit-and-revert scheme — apply, require a confirmation frame within N
  seconds, otherwise revert."* The operator judged field adaptability worth more than the
  simplicity of a fixed PHY. The scheme is §12.4, and the parameters are declared
  `READ_ONLY` until **BF-33** builds it, so Home Assistant can read the working point before
  it can change it.

**D57 answers W10, on 2026-09-20, and the count is why.** W10 had asked for GateLink's real
parameters to be counted against §7.4's ceilings before `/lib/lran-config/` was designed. The
count: **25 named rows at 171 bytes** of the 193 a `CONFIG_ACK` has for results, which fits one
frame with three `uint16` rows to spare. The rows GateLink PRD R-5.3a and R-5.4 imply but do not
name — the dry-run switch, the buzzer, injection spacing, VE.Direct staleness,
`mppt_write_arm_timeout_s`, `republish_interval_s` — take it to 211 bytes. **The operator decided
on the margin rather than the overflow**: a requirement that every interval, window, threshold and
debounce be configurable will cross three rows during GateLink's implementation, and enumerating
the list now does not bound it. Of the three routes considered — a marked sequence, a paged
`GET_ALL` carrying an offset, and a rule that a node's set must fit one frame — the operator chose
the sequence because it asks the requester to know nothing about how many parameters exist.

**Found in the same pass, and not decisions.** Five passages still described `CONFIG` and
`CONFIG_ACK` as fragmented after D38. Protocol Spec v0.13 corrects them; the brief's §2
lists them.

**Two GateLink documents disagree with D56 and with Library Plan §4**, found while counting
for W10 and not fixed here. They are tracked in
[`docs/gatelink/doc-findings.md`](../gatelink/doc-findings.md) and fixed at the GateLink
milestone, with whatever else its implementation surfaces (operator, 2026-09-20):

- **GateLink PRD §5.3.1 still lists the LoRa PHY parameters as not runtime-configurable**,
  with the reasoning *"changing these from HA means changing the link you are changing them
  over."* **D56 decided the opposite** and §12.4's commit-and-revert is the answer to that
  objection. Those six rows are also the whole of the margin the count above found.
- **`tx_conducted_dbm` and `tx_power_dbm` are one parameter under two names**, the first in
  the GateLink PRD and the second in Library Plan §4, where it becomes a permanent Home
  Assistant `object_id`.

### 3.7 D58 — a forced node context after a bridge restart, 2026-09-23

**The operator accepted §2.3's proposal on 2026-09-23 and answered its three questions.**
The bridge forces each node onto a new context after its own boot, so a command `seq` that
restarted at 1 never meets a dedup cache or high-water mark from before the restart.

1. **A command in the roll window is refused.** Until a node's roll completes, the bridge
   refuses a `COMMAND` or `CONFIG` for that node and names the pending roll as the reason.
   Holding it instead could deliver an `OPEN` to the gate a full poll interval after it was
   pressed.
2. **`ver` stays `2`.** §13.2 needs no bump for an added enumeration value. A node that
   answers `ROLL_CONTEXT` with `REJECTED_UNKNOWN_CMD` is a fault, and the bridge does not
   fall back.
3. **The name is `ROLL_CONTEXT` and the value is `cmd` `0x12`**, in the node-local range,
   with `arg` `0xA5` as its confirmation guard.

**Review before acceptance found three gaps in §2.3, and the operator added all three to
D58.**

- **A roll that does not complete stays pending.** §2.3 covered a lost ACK but not a node
  that never answers. If the bridge's retries of `ROLL_CONTEXT` run out, the bridge counts
  the failure and sends the roll again the next time it hears that node. Commands to the
  node stay refused until a roll completes.
- **A node refuses a roll while a command is in flight.** A command sent before the bridge
  restarted can still be executing when the roll arrives, inside §9.4's execution window.
  Clearing the dedup cache at that moment would drop the command's result. The node answers
  `ACTUATOR_BUSY` instead, and the bridge retries with the same `seq`. Because the roll
  skips §9.4 steps 4 and 5, the retry is processed in full. If the retries run out first,
  the pending-roll rule above applies.
- **The bridge polls every registered node at boot.** Under §2.3, the bridge sent a roll
  only after it next heard the node, which can take one poll interval, 60 s by default. A
  `POLL` to each registered node at boot draws a frame carrying that node's `ctx_id`, so
  the wait before commands work again is one poll exchange instead.

**The specification revision carries D58 and the citation sweep together**, by the
operator's direction on 2026-09-23. D58's rules go into the v0.13 content: §8.1 gains the
value, and §9.4 and §10.2–§10.5 gain the rules above, with a §14.1 counter for rolls. The
same revision moves the header from v0.12 to v0.13 and reconciles the 31 citation sites.
It needs two new W4 vectors: a valid `ROLL_CONTEXT`, and a stale one that fails §9.4
step 2. The revision goes on its own branch, and nothing is built until it merges.

---

### 3.8 D59 — a PHY change moves the fleet in two phases, 2026-09-24

**The operator accepted §2.4's proposal as drafted on 2026-09-24**, and answered its three
questions.

1. **Items 1 to 7 stand as drafted.** Spec v0.14's §12.4.1 to §12.4.4, §8.9 and §16.7
   carry them, and the specification's header moves to v0.14 with them.
2. **The names stand**: `PHY_REVERTED` on the wire, `phy_reverted` as a topic, and the
   bridge's six global rows under the node rows' names.
3. **W17 closes after GateLink deploys, not before.** GateLink deploys with §12.4 as
   written, and the case W17 describes stays open until then.

### 3.9 D60 — two PHY-group cases, accepted 2026-09-24

**Building BF-33's library half found two cases that spec v0.14 reaches only through other
sections.** The operator accepted the library's behaviour for both on 2026-09-24.

1. **`RESTORE_DEFAULTS` keeps the committed PHY group.** §8.10 and D52 have it clear every
   override. Applied to the PHY group on one node, that retunes the node to D1's defaults
   while the bridge and the rest of the fleet stay where they are, which is the stranded
   node §12.4 exists to prevent. `Store::restore_defaults()` keeps the group and writes it
   back to the store after clearing it.
2. **A PHY trial's `CONFIG_ACK` carries `APPLIED_NOT_PERSISTED`.** The trial values are
   applied and are not persisted until confirmation, so the status is true. §12.4.2 step 2
   says `APPLIED_NOT_PERSISTED` does not extend to the PHY group, and that sentence is about
   a node with no usable store. The bridge's step 4 checks only the values.

The specification's §8.10 and §12.4.2 are to say both at the next revision. Until then,
this subsection and Library Plan §4 are where they are written.

### 3.10 D61 — a node counts toward the fleet once deployed or heard, 2026-09-24

**The operator accepted §2.5's proposal as drafted on 2026-09-24**, and answered its three
questions.

1. **Items 1 to 6 stand as drafted.**
2. **The name stands**: `deployed`, id `0x0081`.
3. **The specification's text waits for its next revision**, with D60's two cases. §16.5
   and §16.6 are to say it. Until then, this register is where it is written.

### 3.11 D62–D69 — the spec v0.15 set, 2026-09-25

**The operator answered the seven questions the bridge handoff held for spec v0.15**, and
the W15 design question that followed, on 2026-09-25. Each decision accepted the
recommendation it was offered. Spec v0.15 carries the text of D62–D69, and of D60 and D61,
whose §3.9 and §3.10 said it was owed.

- **D62.** §16.1's optional `<item>` let both topics exist unnamed, as `diag/radio` does.
  They are named because Home Assistant binds entities to them, and a rename would orphan
  those entities, which is §16.2.1's reason for naming `diag/state`.
- **D63.** The engineering log's 2026-09-24 *BF-33 slice 2* entry states the four
  questions. Three adopt what the bridge built. The fourth, a failed commit write, is the
  one change: §16.7.5 says a change that did not commit is reported as an event, and a
  failed write did not commit.
- **D64.** The operator chose a new §8.12 value over `CLAMPED` to the nearest point and
  over `TYPE_MISMATCH`, which reports an encoding fault. A value of 300 would be accepted and stored, and RadioLib's `setBandwidth()`
  would then refuse it at the retune with `RADIOLIB_ERR_INVALID_BANDWIDTH`. A list in the
  table refuses it where every other range check happens.
  §12.4 still holds bandwidth at 125 kHz until an envelope decision (D1's fourth bound).
- **D65.** Gating the answers would leave a bench `config/set` unanswered whenever the flag
  is clear, and a registry row is not taken back (Bridge Impl Plan §4.2a.1, §4.4.3).
  §16.6's purpose is to keep bench data out of Home Assistant's history and away from
  email and SMS. An answer to an operator's own request does neither.
- **D66.** A retained rolling log replays a finished burst as though it were arriving now,
  which is §16.3's argument applied to a topic §16.3 does not cover. A new leaf keeps
  §16.2's rule exceptionless.
- **D67.** A bridge event's `event_id` restarts at 1 after every boot, so `event_id` alone
  repeats. Persisting the counter was the alternative. It costs a flash write per event,
  and a boot key mirrors what a node's `ctx_id` already does.
- **D68.** §8.12's values reach `0x04`, so bit 7 is unreachable by the enumeration, as
  `count`'s top bits are by 32 results. The alternatives were schema `0x13`, with a byte
  per result, and a second readback. Answering it before GateLink exists costs a reflash of
  the bridge and the simnodes. Answering it after would cost a walk to the gate.
- **D69.** Every change the bridge causes is already answered by a `CONFIG_ACK`. The
  value is for the rest: an override lost when the store fails, or a PHY revert
  (§12.4.2 step 6). The operator took W16 now rather than at GateLink M3, for D68's reason.

### 3.12 D70–D72 — a node reset, directed or not, 2026-09-25

**A question about `REBOOT` found that §10.3's resync can execute a request twice.** A
node that resets after it executes a request, and before its ACK is on the air, answers
the bridge's retry with `REJECTED_CTX`. §10.3 step 2 then adopted the new context and sent
the request again, which the node accepted: its dedup cache and `rx_high_water` went with
the reset. For an `OPEN` that is a second relay pulse. For a `REBOOT` whose ACK was lost,
it is a second reboot. The bridge cannot tell this answer from the one a node gives when
it reset before it received the request. The operator took each recommendation offered
on 2026-09-25. Spec v0.16's §10.7 carries the text.

- **D70.** Three answers were offered:
  - **Chosen:** withhold the retry for anything that is not safe to execute twice, and
    report the request unconfirmed. The cost is one case. A command sent to a node that
    reset while idle, before the bridge heard its `BOOT` status, never ran and is not
    retried, so the operator presses again.
  - **Rejected:** the node persists `(ctx_id, seq, result)` before each dispatch and
    answers an old-context retry from it. It is exact, but it costs a nonvolatile write
    per command, and it binds GateLink to a store that D69 already allows to fail.
  - **Rejected:** keep the retry, and state the double pulse in §9.5. That makes root
    rule 2's failure a documented behaviour.

  A VE.Direct Set keeps the retry because writing a register twice writes one value.
  A Restart does not keep it.
- **D71.** The value goes in the `BOOT` event's `detail`, which §7.3 already reserves for
  event-specific use, so `ver`, the schema and every offset stay put. A field in
  `STATUS`'s node block would have needed a new schema ID. Deferring would leave a
  watchdog reset and a directed reboot indistinguishable, which is the case D70 is about.
- **D72.** Events have no ACK, so one queued at a reset is lost. The operator chose a
  possible duplicate alert over a possible missed fire. Persisting the event queue was
  rejected: the replay would travel under a new `ctx_id` and escape deduplication anyway,
  at the cost of a store write per event.

**The spec also now requires `ctx_id` from a true entropy source** (§10.1). That is a
clarification, not a decision. A repeated `ctx_id` would have let a retried `REBOOT` loop
and reopened replay, which is why it came up here.

### 3.13 D73–D76 — four readings B5's code chose, 2026-10-01

**B5's code met four places where spec v0.15 was silent or read two ways.** The operator
chose a reading for each on 2026-09-25, the bridge and simnode built it, and the bridge
engineering log's *B5's spec readings* entry raised them. Spec v0.16 did not take them up.
On 2026-10-01 the operator ruled that each reading, as built, becomes the specification.
Spec v0.17 carries the text, and no code changes.

- **D73.** At §9.4 step 3, a bad or missing MAC draws `HEX_RSP(REJECTED_UNAUTHENTICATED)`,
  the status §8.13 names for that case. Steps 2, 4 and 5 answer with the `COMMAND_ACK`
  §9.4 names. Step 2 keeps the `COMMAND_ACK` because §10.3's resync starts from
  `REJECTED_CTX`. **Rejected:** `COMMAND_ACK(REJECTED_MAC)` at step 3, which would leave
  §8.13's status with no case and change both the bridge and the simnode.
- **D74.** §9.2 already correlated a `HEX_RSP` to its request by `seq`, but §7.6 never said
  the node repeats it. **Rejected:** correlating some other way, which nothing builds.
- **D75.** v0.16 marked `write_enable/{state,set}` retained together. A retained `ON` on
  `set` would re-arm writes at every broker reconnect, which defeats the bridge's second
  gate. The bridge's ignore-and-clear stays, against a client that retains it anyway.
  **Rejected:** keeping `set` retained.
- **D76.** A bench node's `hex/response`, `hex/audit` and `write_enable/state` each answer
  a request an operator made, which is D65's reason for publishing a bench node's answers
  whatever `simnode_diag_enable` says. The bench charge readback is data the bridge asks
  for on its own schedule, so it stays behind the flag. **Rejected:** gating every bench
  VE.Direct topic on the flag, which would leave a bench HEX request unanswered while the
  flag is clear.

### 3.14 D26 and D27 amended — the rev 0.3 carrier, 2026-10-02

**D26 and D27 are amended, not reopened.** Both were written against an earlier carrier
design. The operator adopted the expansion board's rev 0.3 on 2026-10-01, and GateLink
Impl Plan v0.18 defers to it. Two consequences in these rows describe a board that will
not be built. GateLink's `doc-findings` 4 and 5 raised them.

- **D26.** The finding stands: the StamPLC exposes no 3.3 V rail, and **M16** still
  confirms it. The consequence changes. D26 excluded the AMS1117 because `EXT_5V` sits near
  4.76 V under load, too close to 3.3 V for its dropout. Rev 0.3 does not use `EXT_5V`.
  It takes the 12 V bank from Bus pin 1 through a SparkFun BabyBuck AP63357 to 5 V, and an
  AMS1117-3.3 regulates from that ([`gatelink-expansion-board`](../gatelink/gatelink-expansion-board.md)
  §4). The AMS1117 stays in the design, and the dropout comparison no longer applies.
  GateLink PRD v0.15's R-4.3d drops its ≤300 mV dropout limit for the same reason.
- **D27.** Perfboard populated with prefabricated modules still holds. The remaining
  sub-item, a DIN-rail carrier with the perfboard cut to it, is withdrawn by operator
  decision on 2026-10-02. Rev 0.3 mates the carrier directly to the StamPLC on a
  right-angle 2×8 header and supports the far end with a standoff (expansion board §3).
  **M15** is withdrawn with the sub-item. GateLink PRD v0.15's R-4.3f now asks for that
  support instead of a DIN mount.

**Rejected:** a DIN mount for the carrier. It would keep R-4.3f as written, but it would
change expansion board §3, the design the operator adopted.

### 3.15 D77 — GateLink deploys on four inputs, 2026-10-12

**The bench StamPLC is the production unit, and its IN5–IN8 read nothing.** IN5 and IN6
read 0 at 13.4 V and 25.25 V while IN1–IN4 read 1 (GateLink engineering log, 2026-10-11).
Plan §3.2 had put the FIRE terminal on IN5 and the alarm output on IN6. On 2026-10-12 the
operator chose to deploy this unit and stop monitoring both, which leaves four signals for
the four inputs that read.

- **What GateLink reads:** IN1 (OPEN), IN2 (MOVING), IN3 (SAFETY) and IN4 (EXIT). IN3 and
  IN4 reach the 1050's 5 V pulled-up lines through a 2N7000 each (plan §3.2).
- **What stays, as placeholders:** spec §7.2.1's `input_bits` bits 4 and 5, the
  `FIRE_ASSERTED` and `HARD_SHUTDOWN` events, D72's re-send at boot, and the PRD's FIRE and
  hard-shutdown requirements. The firmware keeps its FIRE and alarm path and masks IN5–IN8
  to 0 before the debounce, so neither event can be sent.
- **What does not ship:** G-9's FIRE alert and G-10's hard-shutdown state. Home Assistant's
  *FIRE input* and *Hard-shutdown latch* entities would read a permanent "off" that no
  hardware measured, so the bridge withdraws them while GateLink reads no FIRE or alarm.
- **D72 and M3 go dormant**, not retired: both apply again on hardware whose IN5 and IN6
  read.

**Rejected:** holding the deploy for a replacement StamPLC.

**Superseded by D83 on 2026-10-24** (§3.17). This section is the record of the decision as
taken and is not edited to agree.

### 3.16 D78–D82 — the spec v0.18 set, 2026-10-15

**GateLink's build met five places where spec v0.17 said nothing.** Its handoff carried
each as a question for the next specification revision. The operator chose an answer for
each on 2026-10-15, and spec v0.18 carries the text. None needs a version bump (§13.2).

- **D78.** GateLink's relays sit behind an I²C expander, so a pulse can fail while the
  node runs on. GateLink answered `ACCEPTED` and counted the failure (GateLink Impl Plan
  §5.2). `ACTUATOR_FAULT` puts the failure on the wire, and a dedup replay carries it in
  `detail`. **Rejected:** `ACCEPTED` with a fault code in `detail`, which §6.3 loses on a
  `DUPLICATE_CACHED` replay and which reads as success to a bridge that does not check it.
- **D79.** GateLink already sends `0xFF` for a code missing from a good text block. Without
  the rule, an `mppt_err` of `0xFF` would trigger the non-zero push as an MPPT error. No
  Victron `CS`, `ERR` or `MPPT` code uses 255. **Rejected:** leaving the value unnamed.
- **D80.** Under D77, `input_bits` bits 4 and 5 read 0, which says "not asserted" about
  inputs nothing measured. The flag lets the bridge withhold those entities from the frame,
  in place of a rule naming GateLink. **Rejected:** a text-only rule, which tells the bridge
  nothing on the wire.
- **D81.** GateLink decides the inhibition from the BMS or from VE.Direct and sent `0`.
  Naming the path costs nothing and tells HA which source to trust.
- **D82.** A field added to a schema takes a new schema ID (§13.2), so R-6.4c could not go
  into `0x10`. v2 keeps `0x10`'s 78 bytes and appends the field, and the bridge decodes
  both. **Rejected:** deferring R-6.4c as an open item. The rules for when the count is
  unavailable, and that a reset never restarts it from 0, are this revision's drafting;
  GateLink's PRD defines "charging active" and the current it integrates.

### 3.17 D83 — GateLink deploys on six inputs, 2026-10-24

**D77's premise was a firmware defect.** The AW9523's P1_4–P1_7, the pins IN5–IN8 read
through, do not sample until P1's direction register is written, though the register reads
back as all inputs either way. `io_task` now writes it on its first pass. With that write,
the replacement StamPLC and the original both read IN5 and IN6, and both follow their drive
(GateLink engineering log, 2026-10-24). No StamPLC in hand has a dead port 1.

- **What GateLink reads:** IN1–IN6. IN5, the FIRE terminal, reaches the 1050 through a
  2N7000 like IN3 and IN4, so it inverts. IN6, the alarm output, drives 12 V on an alarm
  and does not invert (GateLink Impl Plan §3.2).
- **What ships:** G-9's FIRE alert and G-10's hard-shutdown state. `FIRE_ASSERTED` and
  `HARD_SHUTDOWN` are sent on the rising edge, and a STATUS on each edge carries
  `input_bits` and `node_flags` bit 5.
- **`node_flags` bit 7 stays in the spec, and GateLink never sets it.** D80 is unchanged:
  the bit describes any node that cannot sense these inputs, and the bridge already makes
  the FIRE and hard-shutdown entities available while it is clear.
- **D72 and M3 apply again.** M3's measurement of IN5's and IN6's idle and asserted
  voltages is still needed before either is connected at the gate.

**Rejected:** keeping four inputs and restoring IN5 and IN6 later. Every firmware change
after install costs a walk to the gate, and FIRE is the one signal the system routes
separately (spec §8.9).

### 3.18 D84–D88 — the spec v0.19 set, 2026-10-28

**Five gaps raised since spec v0.18 waited on a specification revision.** The GateLink,
bridge and HA handoffs carried them as open items. The operator chose an answer for each on
2026-10-28, and spec v0.19 carries the text. None moves a byte, so none needs a version
bump (§13.2).

- **D84.** GateLink sends `INT8_MIN` for a temperature the pack did not report, under root
  rule 6, and the spec named no sentinel. **Rejected:** also making slots at or above
  `cell_count` unavailable. The four temperatures may not all be cell sensors (`bms-protocol`
  §10), so `cell_count` does not say which exist.
- **D85.** `bms_flags` has no spare bit: bits 0–5 and 7:6 are assigned. GateLink does not
  decode `0x8D`, so it leaves bits 1–5 clear and sends `bms_alarms` as `UINT16_MAX`, and the
  bridge published `charge_fet: false` as a state. Bits 1–5 and `bms_alarms` come from the
  same register, so the one sentinel can cover both. **Rejected:** a new schema with a
  validity mask, which costs a schema ID, codec work, vectors and a reflash for one
  undecoded register; and redefining bit 0, which changes a deployed bit's meaning.
- **D86.** Neither event is sent yet, and HA showed the raw value or lagged on the sensor.
  Both fields fit `detail`'s `uint16`. **Rejected:** reserving `BMS_ALARM`'s until `0x8D`
  is decoded. The pass-through needs no decode, and HA can name the bits once the decode exists.
- **D87.** GateLink's boot draw already enables the bootloader's entropy source before BLE
  starts. Its roll draws call `esp_random()` between BLE windows, when it is pseudo-random.
  The spec now says the rule covers a roll, and permits holding a word drawn while the radio
  ran. **Rejected:** relaxing §10.1 for a roll, which would weaken the guarantee the rule
  exists for. The firmware change is a GateLink task.
- **D88.** D49 said "microSD on GateLink", and GateLink's committed PHY group moved to NVS
  (operator, 2026-10-13; GateLink Impl Plan §6.4). **Rejected:** listing both stores in the
  spec, which would make §8.11 track a node plan's storage layout.

### 3.19 D89–D91 — the input board after Q1 and Q2, 2026-11-03

**The rev 1.2 changes are more extensive than a hand-built perf board will survive** (operator). Q2 was
replaced on 2026-11-02 and Q1 is suspect, and the cause is not established (GateLink engineering log,
2026-11-03, *The input board's netlist*). All stages tested good when built, the failures came after
installation, and the stages have never been connected to the 1050.

- **D89.** The sequence is the Q1 and Q3 swap with R1 to R3 changed to 10 kΩ, the firmware of D90, a brief bench test and soak, then deployment.
  The gate returns to service with the MPPT and the pack in the meantime, and the bridge and GateLink stay
  offline until the firmware is ready.
- **Why R1 to R3 change on v1.1.** The operator does not want to damage the 1050, and can replace these
  resistors without a full rebuild. Through the as-built 1K, a failed FET could pull a 1050 line to about
  1.8 V or push it to about 6.8 V. Through 10 kΩ, those estimates become about 4.1 V and 5.5 V. R4 stays 1K.
- **What D89 still leaves on the 1050.** The deployed stages have no gate clamp, and an inhibit does not
  protect the 1050. Its threshold and ratings are not known, so neither estimate is shown to be safe. If the
  gate misbehaves, those field wires come off.
- **D90.** IN3, IN4 and IN5 share one type of drive: a 1050 input pulled high and driven low externally.
  No problem has been observed on IN5. IN6's drive differs: a FET drives 12 V, with no apparent pulldown
  when off. GateLink has no inhibit for any of them today. `node_flags` bit 7 is on the wire and the
  bridge honors it, but GateLink never sets it. The proposal and its open questions, including R-3.5l, are in the
  GateLink engineering log, 2026-11-03, *An input mask goes in*.
- **D91.** The PCB is decided, and it starts from scratch. A hand-built perfboard is acceptable at first
  build and very fragile under rework (operator). Its content is not decided, and the brief lists what the
  review decides.

- **Why Q3 joined the swap.** M27's in-circuit test found its gate leaking about 0.24 mA at 13.2 V, though it still
  switches (GateLink engineering log, 2026-11-03). The operator accepted the swap on 2026-11-03.
- **D90's mechanism.** The review's reasoning is in the GateLink engineering log, 2026-11-03, *The firmware
  revision review*. Masking through a config row lets IN5 and IN6 be masked apart, which bit 7 cannot do.

- **D91's name and content, 2026-11-04.** The operator renamed v1.2 to v2.0, because it is a completely different
  board, so this section's earlier text and earlier records say v1.2. The reviewed schematic takes the brief's changes
  with two differences: R4 stays 10K with a 10K pulldown, and the FETs have no sockets (GateLink engineering log,
  2026-11-04).

**Rejected:** reworking the board on the existing perfboard, which the session's recommendations allowed.

### 3.20 D92 — a temporary deployment with no input board, 2026-11-11

**The operator decided to deploy GateLink before the v2.0 boards arrive, with no input board connected**, so the
field data starts now. Freezing weather is forecast, and the low-temperature charge inhibit (PRD R-6.4) has never
been seen at the gate. The v2.0 boards are being fabricated (D91), and GateLink's firmware for them follows when they
are ready to install and test.

- **What D92 amends.** D89 deploys on the repaired v1.1 board. D92 deploys with none, until v2.0 replaces the
  arrangement. D89's repair is not needed for this period.
- **Why the mask is mandatory.** With no board, IN3, IN4 and IN5 read asserted (`kInputsActiveLow`). The bench showed
  it on 2026-11-11: with the mask still 0, a boot sent `FIRE_ASSERTED` to production. `input_mask` is 15, set on the
  bench and restored from the card after a reset (GateLink engineering log, 2026-11-11).
- **What the mask leaves.** A dead card plus a reset returns the mask to 0, and the FIRE pushes with it. The HA
  automations `lran_1_fire` and `lran_1_hard_shutdown` are therefore off for the period.
- **IN1 and IN2 stay in service.** Whether `EXCOM_COM`'s 12 V reaches the StamPLC through the input board was never
  traced, and that terminal feeds all eight inputs. The operator expects the gate's harness to keep it fed. **Falsified
  by:** IN1 or IN2 not following the gate once the harness is powered on the bench or at the gate.
- **What the images add for the period**, by the operator's choice on 2026-11-11: `display_mode`, which puts PRD R-4.7
  into effect; status lines for VE.Direct, the BMS and the radio; G2's `0x8D` record; `/ved.log`; and the bridge's B2.
- **Ended 2026-12-03 by the operator**, on the bench, before GateLink returns to the gate. The v2.0 input board is
  fitted, and IN3 to IN6 each switched their own bit. `input_mask` is 0, and `automation.lran_1_fire_asserted` and
  `automation.lran_1_gatelink_hard_shutdown` are on in production HA. D89's arrangement, with v2.0 in place of the
  repaired v1.1 board (D91), applies again. IN1 and IN2's falsifier above still waits on the gate's harness
  (GateLink engineering log, 2026-12-03).

### 3.21 D93 — charge inhibit stops the MPPT, in GateLink's firmware, 2026-12-03

**The operator decided that GateLink's firmware stops the MPPT's charger while charging is inhibited for cold**, rather
than relying on the BMS to open its charge FET. The decision was made on 2026-11-16 and recorded here on 2026-12-03,
when the production unit came to the bench for the v2.0 boards. Until now GateLink observed the inhibit and enforced
nothing (PRD §6.4), and the 2026-11-16 engineering-log entry left firmware and HA both open.

- **Why the BMS is not enough.** Community input is that a BMS-only inhibit can be inaccurate, and that a BMS opening
  its charge FET during real PV charging can damage the MPPT. The operator rates that risk as low. On 2026-11-16 the
  MPPT sat in absorption at 14.21 V with the pack below 0 °C (GateLink engineering log, 2026-11-16).
- **Why the MPPT's own cut-off is no backstop.** Its low-temperature cut-off, `0xEDE0` at 5 °C, did not act on
  2026-11-16, and the MPPT reported no temperature. Victron community answers say the 75/15's internal sensor serves
  temperature compensation only, and that the cut-off needs a battery temperature from a paired device over VE.Smart
  networking. GateLink's pairs with none. That is community material, not checked against the 75/15's manual.
- **Why firmware and not HA.** GateLink already decides the inhibit locally (`charge_inhibit.cpp`). An HA automation
  would depend on the bridge, the link and HA on the coldest mornings, and would have to arm the write-enable switch
  for each write, defeating its auto-expiry (D75).
- **The threshold is `charge_inhibit_temp_c` (`0x1043`)**, so the indication HA shows and the action agree. No second
  temperature row is added.
- **A new config row disables the action, enabled by default**, so it can be switched off from HA without a reflash
  (root rule 8). With it disabled, GateLink reports the inhibit as before and writes nothing.
- **With no fresh BMS temperature, GateLink restarts the charger.** The BMS is then the only protection left, and a
  long outage of the readings does not stop all charging.
- **What it amends.** PRD R-3.3b makes GateLink a transport for HEX, writing nothing of its own. D93 adds one exception:
  GateLink may write the charger's on/off control, with two values and no other register. The bridge's three gates
  still govern every write HA requests.

**What the PRD revision settled, 2026-12-03** (GateLink PRD v0.32, R-6.4f to R-6.4i):

- **The register is `0x0200`, the device mode.** The 75/15 read `0x01` and took a Set to `0x04` on the bench (GateLink
  engineering log, 2026-12-03). Whether the mode survives the MPPT losing power is not established.
- **R-6.4b's inference does not act**, because a charger it stopped would clear it and be started again. That was this
  section's open question, and the PRD answers it for the operator's acceptance on the PR.
- **The clearing rule is charge inhibit's 1.0 °C release band**, and writes are at least a minute apart.
- **Each write goes to GateLink's console and fault log.** Nothing new reaches HA but the config row's switch.

**Falsified by:** the MPPT staying in bulk or absorption with the action enabled and the coldest pack sensor at or below
`charge_inhibit_temp_c`, or the 75/15's manual giving it a battery temperature source of its own.



| # | Decision | Why retired |
|---|---|---|
| **D2** | RX duty-cycle period and preamble length | Retired for GateLink when the night/low-PV profile was dropped — the saving was ~0.36 Ah/day against 100 Ah usable. **The design is preserved** as a reserved feature in Protocol Spec §17.1 and this decision **reopens only if WellLink is battery powered (D19)** |
| **D9** | PV-aware profile thresholds | Same — went with the night profile |
| **D10** | Rx-boosted gain on or off | **Retired as a power question.** The difference is 1.1 mA, or 0.026 Ah/day. It remains a **link** question: if the range test shows any benefit from the +3 dB, take it (**D1**) |

> **Why retired decisions stay listed.** Each of these appears in older material and in
> the research archive. A reader following a reference from that material needs to land
> on an explanation, not a gap — and in D2's case, on the fact that the design still
> exists and where it went.

---

## 5. Measurement backlog

Ordered by consequence. Every `TBM` in the document set has a row here.

### 5.1 Blocking or high-consequence

| # | Measurement | Blocks | Owner |
|---|---|---|---|
| M1 | **Gate controller branch current in all four gate states**, by inline meter or shunt on a mA range, or by low-range clamp with ten turns through the jaw and the reading divided by ten. LED lights separately accounted. **Deferred 2026-12-26.** Reopens if the pack's SOC trends down at the gate, or a load is added | **The top item — power-budget credibility.** First clamp figures fail their own sanity check | GateLink Impl Plan |
| M2 | **`MOVING` behaviour at the open limit and through the auto-close countdown**. **Deferred 2026-12-26.** HA has read `open_countdown` and `open_held` since 2026-12-03, so the states resolve in use; the waveform is unmeasured. Reopens if HA reports a hold that did not happen, or misses one | Hold detection and the `hold_confirm_ms` default. If MOVING dips at the open limit, the confirmation timer must absorb it | GateLink Impl Plan |
| M3 | **IN5 (FIRE) and IN6 (alarm) idle and asserted voltages**. **Deferred 2026-12-26.** IN6's off state is answered: the 1050's alarm output read 0 V at the gate, not driven and connected to the input board (GateLink log, 2026-12-26, *Correction*). The asserted voltages are not recorded. Reopens with the fire and hard-shutdown tests of WD-24 | Sense polarity and idle state. Not a damage risk — the inputs are rated 5–36 V — but wiring them the wrong way round inverts an emergency alert. **Active again by D83 (2026-10-24)**, after dormancy under D77. **Polarity measured at the gate, by operator report of 2026-11-02:** IN5 signals as SAFETY and EXIT do, and IN6 floats until it drives 12 V, which matches `kInputsActiveLow`'s `0x1C`. No voltages are recorded. Still open: IN6's off state with the 10K fitted (GateLink log, 2026-10-25), at GL2 | GateLink Impl Plan |
| ~~M4~~ | ~~**MPPT VE.Direct TX low excursion under a 10 kΩ load to GND**, preferably on a scope~~ **CLOSED 2026-10-08 without the scope**, on the operator's decision: the carrier's own path received the MPPT's text and HEX through the BSS138 (D25). A DVM read the high side only | **D25**, closed | GateLink Impl Plan |
| M5 | ~~**BLE RSSI to the BMS from the final StamPLC mounting position**~~ | **Superseded by M23 (2026-09-06)**, which asks the question the confirmed enclosure stack actually poses: multiple positions and orientations inside a reverberant steel cavity, with the Stamp-S3A's own antenna. M5's single-position wording predates that | GateLink Impl Plan |
| ~~M6~~ | ~~**Range and RSSI at ~500 ft on both bearings.**~~ **CLOSED 2026-09-09. Both bearings measured, and "~500 ft" was a guess that the measurements retire — see *M6's distances* below.** Procedure for the §7.6 precondition is `docs/rangetest/EIRP-SANITY-CHECK.md`; the reader is `tools/rangetest/eirp_check.py`. **Record conducted TX power in dBm**, not a RadioLib power index — the Heltec (≈13.9 dBm) and Wio (≈19.6 dBm) certified powers differ by ~6 dB and an index does not carry between them. ~~**Run the M21 findings note §7.6 short-range RSSI/EIRP sanity check first**~~ — **DONE 2026-09-07, all four checks PASS.** Heltec pair plus §7's Wio repeat, three tape-measured distances, traces `2026-09-07-eirp-sanity{,-xiao,-swap}.csv`. **The precondition is met and M6 is unblocked.** It also discharges §7.4's antenna-counterpoise uncertainty to the extent that check can — it rules out a *gross* gain error, not the 3.0 dBi vendor claim itself. **Partly answered:** the 2026-09-04 walk closed at six positions to 106 m along the gate bearing at the −4 dBm ceiling. ~~**The last ~46 m is unwalked — B1b**~~ — **B1b RAN 2026-09-09 and the gate bearing is answered.** The gate closed **192/192, 0 % PER at all 24 configurations** on the deployed pairing (Heltec V3 indoors at the bridge's target location, XIAO+Wio at the gate controller), at both −9 and −4 dBm conducted, zero error counters. Trace `2026-09-09-b1b-walk-gate.csv`. **Margin on the mean is 17–25 dB of SNR; the SF7 tail is not — one probe reached a 2.2 dB margin at −119.0 dBm**, which is a new constraint on D1's SF choice and pulls against W9's. **G2 is the 2026-09-04 walk's P1, and the deployed GateLink antenna lands within 6 in of it** — so B1b measured the link where the node will radiate rather than near it, which is a stronger answer to M6's question than any position on the earlier walk. **THE WELL BEARING IS ALSO ANSWERED, AND WAS ALL ALONG.** Operator confirmation 2026-09-09: **the 2026-09-04 walk's P3 is survey site 3, `welllink-well`** — a **Heltec pair**, initiator indoors at the bridge's real target location, through the NW wall plus the barn, **2.08 % PER over 192 probes** at the D33 ceiling (init −99.5 / resp −98.7 dBm). The trace's position map names no site, so the only well-bearing measurement this project has sat in a committed file under a number. **No well walk is owed.** Two corrections came with it, both in the range-test log's 2026-09-09 entry: **P3 is ~100 m out and its recorded fix is wrong rather than coarse** (two points sharing one arcsecond cell at 35N are at most 40.0 m apart), and **"the barn costs most" is false** — recomputed at 100 m its excess loss is 25.1 dB, fourth of six. **Carry into WellLink:** P3 is the thinnest margin any node site showed and the only position in that walk with any `phy_crc_err`. **M6's own wording overstates one bearing** — the gate is ~500 ft, the well is ~100 m and is obstruction-limited rather than distance-limited, so a 500 ft walk there would measure a place no node occupies. **CLOSED 2026-09-09**, on the operator's decision that the "~500 ft" in its own wording was a guess and never a measurement. Distances below. First positions recorded in decimal degrees; still not a path-loss model, because the house end is behind a wall on an arcsecond-era fix | **D1**, bridge antenna siting | Range Test Tasks |
| M20 | ~~**Ambient RSSI sweep of 902–928 MHz**, run at the bridge location **and** at the most distant node location~~ | **Field work done (2026-09-05).** R11 re-walk, seven sites, 902.0–927.8 MHz in 200 kHz bins, 130/130 bins, `dropped = 0`; committed as `docs/rangetest/data/2026-09-05-survey-campaign-r11.csv`. One confirmed in-channel occupant (`weather-island`, −80 dBm at 915.0), strongest near-band neighbour `gatelink-gate` at −66 dBm on 914.0, floor −115 to −118 dBm and uniform, every occupant bursty, no carrier anywhere in the band. **Residual done (2026-09-06)** by `tools/rangetest/survey_reintegrate.py`, output committed as `docs/rangetest/data/2026-09-06-m20-reintegration.csv`. **M20 is closed.** Results in §5.4 | **D1's frequency** (Protocol Spec §12.1) and **D33 standing condition 3** | Range Test Tasks |
| ~~M7~~ | ~~**BMS pack-current sign convention**, captured once under charge and once under load~~ **CLOSED 2026-10-10.** Bit 15 set means discharging, and the magnitude is the low 14 bits in 0.1 A. Raw `0xC028` read −4.0 A under load and `0x4012` read +1.8 A on charge, matching the WattCycle app. Bit 14 is set in all three states and is not the sign. `bms-protocol` §6 has the capture | Protocol Spec §18, **W6**, which stays open until a spec revision states the convention | GateLink Impl Plan |

### 5.1.1 M6's distances — the "~500 ft" was a guess, and both nodes are closer

**Closed 2026-09-09.** M6 asked for "range and RSSI at **~500 ft** on both bearings." That
figure was **estimated before any node was walked to** and never measured. The walks put both
node sites at **roughly 85–100 m**, so the requirement overstated the range it was written to
test by nearly a factor of two.

| Site | Distance from the bridge | How it is known |
|---|---|---|
| **GateLink**, the gate controller | **~87 m (285 ft)** | Two independent derivations agreeing: the bridge's arcsecond fix against G2's decimal fix gives 87.6 m, and the 2026-09-04 excess-loss table lists P1 — the same spot — at 85 m. The bridge fix carries about ±20 m of arcsecond quantisation |
| **WellLink**, the well | **~100 m (330 ft)** | Operator figure, 2026-09-09. **Its recorded fix is wrong**, not merely coarse — see the range-test log's 2026-09-09 entry |

**Neither node is at 500 ft and the requirement is retired rather than reworded**, because
what M6 was really asking — *does the link close where the nodes will live* — is answered at
the distances that exist:

| Bearing | Result |
|---|---|
| **Gate** | **B1b, 2026-09-09.** 192/192, **0 % PER** at all 24 configurations on the deployed pairing, within 6 in of where the antenna will sit |
| **Well** | **Walk P3, 2026-09-04.** 2.08 % PER over 192 probes, Heltec pair, at the D33 ceiling |

**Read the margins as distances only with care.** Both sites are obstruction-limited rather
than distance-limited: the gate path carries a 24 in trunk, the well path a barn, and every
path crosses the bridge's exterior wall. **The excess loss over free space is 25–29 dB at the
obstructed positions and 10 dB at the clear one** — which is the term that matters here, not
the range.

**What a corrected distance does not change.** Nothing in D1, D33 or the link budget was
derived from the 500 ft figure; the decisions rest on measured RSSI, SNR and PER at the actual
sites. The figure appeared in scene-setting prose — the System PRD, the Bridge Implementation
Plan's B1a row, the repository README and root `CLAUDE.md` — all corrected in the same change.
**Archived document revisions keep it**, as dated records of what was believed.

### 5.2 Informative

| # | Measurement | Informs | Owner |
|---|---|---|---|
| M8 | **Whether the 12 V lamp output also tracks the auto-close countdown**. **Deferred 2026-12-26.** Reopens if OUT2 is wanted for something else | Viability of the lamp as a backup MOVING source if OUT2 is ever wanted elsewhere. If it does not track, it is not a drop-in | GateLink Impl Plan |
| M9 | Real EXIT→SAFETY gap times, by driving the vehicle. **Deferred 2026-12-26.** Reopens if a normal crossing is reported with no direction | `detect_sequence_window_ms` default | GateLink Impl Plan |
| M10 | Exit wand hold / de-assert behaviour with a stationary vehicle. **Deferred 2026-12-26.** Reopens if a standing vehicle produces repeated detections | Debounce and re-trigger lockout. Some wands de-assert after a hold time, producing repeated edges from an idling vehicle | GateLink Impl Plan |
| M11 | Which loop input the loop detector occupies; whether EDGE is in use. **Deferred 2026-12-26.** Partly answered: both loops run in series into one channel of the DSP-7LP (GateLink log, 2026-12-16). Which 1050 input it occupies, and whether EDGE is in use, are not recorded. Reopens when another 1050 input is needed | Spare-capacity record | GateLink Impl Plan |
| M12 | ~~Node supply current via the onboard INA226~~ | **Done (2026-10-06).** **It cannot measure it.** The INA226's bus voltage reads VIN, and its shunt carries neither the node's supply nor the carrier's Bus pin 1 draw: with a DVM in series on VIN, a 5.6 mA load on Bus pin 1 left it at 0 mA (GateLink engineering log). The budget rows it was to close stay open. GateLink PRD v0.17 drops node current from R-4.4b, and V-11 reads the BMS's overnight ΔSOC | GateLink Impl Plan |
| M13 | Enclosure temperature, seasonal, across LM75 + MPPT + BMS. **Deferred 2026-12-26.** Reopens in summer, with D29 | **D29** | GateLink Impl Plan |
| M14 | ~~One week of MPPT yield (H19/H20/H21) and battery Vmin baseline before install~~ | **Done (2026-10-26).** The MPPT's own daily history holds ten consecutive days on the gate's 50 W panel. The charger reached absorption and float on each of them, yield was 0.08–0.10 kWh against 0.04–0.05 kWh of load, and battery Vmin stayed at 12.48 V or above, with no error recorded (GateLink engineering log) | GateLink Impl Plan |
| M15 | ~~DIN-rail carrier selection, then cut the perfboard to it~~ | **Withdrawn (2026-10-02)** with D27's sub-item. The carrier is supported by its header and a standoff, not a DIN carrier (§3.14) | GateLink Impl Plan |
| M16 | StamPLC IO schematic, netlist-level 3.3 V check. **Deferred 2026-12-26.** Reopens if a design draws on the StamPLC's 3.3 V rail | Confirms **D26**; cannot change it | GateLink Impl Plan |
| M27 | **Why Q1 and Q2 failed:** Q1 in circuit with its gate state recorded, the removed Q2, and gate leakage and threshold on unused parts from the batch. **In-circuit test done (2026-11-03):** Q1's and Q3's gates leak, and Q4's shows no leak near that size (GateLink engineering log). **Deferred 2026-12-26.** The removed Q1 to Q3 were discarded (operator, 2026-12-26), so only tests on unused parts from the batch remain possible. v2.0 replaced the board that failed. Reopens if a v2.0 input stage fails | **D91**, and the bench method | [`LRAN-Input-Board-v2.0-Brief`](../gatelink/LRAN-Input-Board-v2.0-Brief.md) |

### 5.3 Administrative

| # | Item | Blocks |
|---|---|---|
| M17 | ~~**Copyright holder name for the LICENSE file**~~ | **Done (2026-09-08).** **Robert J. Lee.** `LICENSE` written at the repo root; placeholder replaced in every source file. **D31 resolved.** `THIRD_PARTY_NOTICES.md` (System PRD §11.3) written the same day |
| M21 | ~~**Confirm the SX1262 modules' own FCC grant conditions**~~ | **Done (2026-09-06).** Both grants recorded in `LRAN-M21-FCC-Grant-Findings`. Heltec `2A2GJ-HTIT` — finished-product, **not modular**, ≈13.9 dBm DTS, internal 3.0 dBi antenna declared and fixed. Seeed `Z4T-WIO-SX1262` — single modular approval, 92 mW, **no-co-location condition**. **Neither is §15.249**, and the fixed-channel no-hopping mode exists in both grants only at BW500. **D33 reopened** (§3.3); **D1 gains a fourth bound** (§2.1). Backlog gains M22 and M23 |
| M18 | ~~Protocol test vectors — fixed key, known frames, expected MACs and CRCs~~ | **Done.** `/tools/vectors/` holds 72 vectors from an independent Python generator, passing on host and on target with zero divergence. Protocol Spec **W4 is closed**; §13.2's standing requirement to regenerate on every protocol change continues to apply |
| M19 | ~~Airtime table regeneration once D1 fixes SF/BW/CR~~ | **Done (2026-09-10).** D1 fixed SF9 / BW125 / CR 4/5, and §15.1's table was already computed on that basis — the SF9 column needed confirming against §12.3's backoff window rather than recomputing. Protocol Spec v0.10 marks SF9 the operating point and raises `backoff_max_ms` to 1500. **W7 closed with it** |
| M24 | ~~**Whether the SX126x can filter node addresses in LoRa mode**~~ | **Done (2026-09-16).** **It cannot.** In SX1261/2 Rev 1.1 (`DS.SX1261-2.W.APP`, December 2017) `AddrComp` is GFSK `PacketParam5` (Table 13-56) with `NodeAddrReg` `0x06CD` and `BroadcastReg` `0x06CE` (Tables 13-57, 13-58), all under §13.4.6.1 **GFSK Packet Parameters**; the LoRa packet parameters in §13.4.6.2 are preamble length, header type, payload length, CRC type and invert-IQ (Tables 13-66 to 13-70) — **no address parameter, no address register**. Raised by **BF-16** and carried unverified through two revisions. **Protocol Spec v0.12 withdraws the §12.1 requirement**; addressing is §14 stage 5, in software. **§17.1 loses the silicon discard it assumed for duty-cycled nodes — now W14**, owed before WellLink is built on that profile and moot if **D19** makes WellLink mains-powered |
| M22 | ~~**Bridge LoRa packet error rate with WiFi idle vs. saturated.** Run a sustained MQTT or iperf flood while the bridge receives a known `PING` sequence; compare PER and RSSI against the WiFi-idle baseline~~ | **Done (2026-09-23).** **The policy stands.** A UDP blaster held the bridge's WiFi at 16 to 19.5 Mbps through two interleaved sweeps at a 2000 ms gap. The bridge lost 0 of 482 idle frames and 2 of 480 loaded ones, both in a gap holding a bridge transmission, the idle arm's known signature. RSSI and SNR did not move. **R-4.4c's antenna separation is not called for.** The bench ran at about −22 dBm, so it cannot see desense near sensitivity; R-4.4b's diagnostics at the gate are the check that would reopen this | Bridge Impl Plan §8.1.3 |
| M23 | **BLE RSSI to the BMS from the Stamp-S3A at its final mounting position**, inside the plastic enclosure inside the closed **steel** gate-controller enclosure, ~6–8 in from the pack. Sample **at least three positions and two orientations** — both ends share one reverberant cavity, so the risk is a standing-wave null, not attenuation. In the same session, measure **LoRa-to-BLE isolation** by logging BLE RSSI with the LoRa transmitter keyed and unkeyed. **Deferred 2026-12-26.** Reopens if the BMS link's daily mean RSSI falls toward its minima, or the enclosure, the pack or the mounting changes | **D28**, superseding **M5**. Prior figures (−80 dBm, and −50 to −60 dBm) both used a Heltec V3 rather than the Stamp-S3A's internal antenna. Run before committing the mounting hardware; it does **not** gate M6 or B1b. A poor reading is a cable, connector and null question before it is an antenna verdict | GateLink Impl Plan |
| M25 | ~~**Long-duration channel occupancy at 917.4 MHz, measured at the bridge**~~ | **Done (2026-09-20).** **The channel carries one periodic occupant, the property's Davis Vantage Pro2**, at about 6.7 ms every 130.6882 s — a 0.005 % duty and about 0.85 % overlap with a maximum-length SF9 frame. `lora_task`'s sampler was not the instrument in the end: it was moved into `lib/lran-link/` as `ChanMonitor` and given a listen-only firmware, `firmware/chan-capture/`, so several receivers could sample different frequencies over the same hours without the bridge's own polls in the data. Measured first on 2026-09-18 over M25's own hours, then over **24 hours on 2026-09-19 to 2026-09-20** beside 917.2 MHz. **D33 standing condition 3 is answered and restated in §3.4.1**, and the Davis is recorded there as an accepted occupant. The 917.2 MHz and 917.6 MHz captures and the −93 dBm episodic source are in the same section; the bridge engineering log's 2026-09-18 to 2026-09-20 entries have every number | Bridge Impl Plan |
| M26 | **Confirm the frequencies and power classes of the property's Z-Wave and Insteon equipment**, and add them to the §3.1 inventory. Z-Wave matters most: the classic US band is near 908.4 MHz at low power, while Z-Wave Long Range uses 912 MHz and 920 MHz and permits far higher power. **Deferred 2026-12-26.** Reopens if the PHY channel is reconsidered, or a new occupant raises the bridge's loss | **Still open, and no longer gating D1 or D33.** §3.1's inventory records YoLink only — *"four YoLink temperature sensors and a switch, on a YoLink hub, all inside the dwelling"*. The operator identified Z-Wave and Insteon on 2026-09-17 and neither appears anywhere in this repository. **What changed on 2026-09-20:** D1's channel and D33's condition 3 were settled by measuring 917.4 MHz directly for 24 hours rather than by reasoning from the inventory, which is the stronger evidence and does not depend on this row. What still needs it: **§5.4's attribution of the 915.8–916.4 MHz cluster**, the loudest thing in the M20 campaign and still only guessed at as the YoLink hub — both day-1 receivers were 125 kHz wide and at least 1.2 MHz away, so that capture says nothing about it. Z-Wave stayed below −110 dBm at 917.4 MHz across all 24 hours, and the ZEN17's 30 s reporting leaves no 30 s grid in any capture | Decision Register |

---

### 5.4 M20's re-integration — the channel evidence for D1, 2026-09-06

Derived from `2026-09-05-survey-campaign-r11.csv` by
`tools/rangetest/survey_reintegrate.py`; the tool is host-tested and refuses a trace
without hold discipline, because it ranks channels by peak. **No new field work was
required and none should be done** — re-walking to answer this would have been an
expensive, invisible mistake.

**The finding that changes D1, and it was not in the occupant inventory.** There is an
occupant cluster at **915.8–916.4 MHz**, seen at six of seven sites and by a wide margin
the loudest thing in the campaign: **−54 dBm at `bridge-house` on 916.0**, 62 dB above the
floor, with −86 and −80 dBm at `gatelink-gate` on 915.8 and 916.4. `bridge-house` was
measured indoors at the bridge's target location and the YoLink hub is inside the dwelling,
which is the obvious candidate — **unconfirmed, and it does not need confirming to be
avoided.**

This matters because it sits exactly where a reasonable person moves *to*. The inventory
recorded `weather-island` at −80 dBm on 915.0 as the one confirmed in-channel occupant, and
915.0 is the range test's provisional frequency; **nudging a few hundred kHz off it lands
in something 26 dB stronger.** By contrast the 915.0 signal appears at `weather-island`
only — every other site reads floor there — so it is local to that site, while the
915.8–916.4 cluster is property-wide.

**Envelope A — 125 kHz candidates in 915.2–923.0 MHz.** Scored on the worst peak across
sites, then on the strongest neighbour within ±600 kHz, since a candidate reading floor
next to a −54 dBm burst is an untested channel rather than a quiet one.

| Candidate | Worst peak, all seven | Worst peak, deployed sites | Nearest strong neighbour |
|---|---|---|---|
| **917.4 MHz** | −110.0 dBm | −111.0 dBm | −104 dBm at 917.0 |
| **917.2 MHz** | −109.0 dBm | −111.0 dBm | −104 dBm at 917.0 |
| **917.6 MHz** | −105.0 dBm (`propane-tank`) | **−112.0 dBm** | −104 dBm at 917.0 |
| 918.2 MHz | −109.0 dBm | −109.0 dBm | −103 dBm at 918.8 |
| *915.8 / 916.0 / 916.4* | *−78 / −54 / −80 dBm* | — | **the cluster above — avoid** |

**917.2–917.6 MHz is the recommendation**, and the two scorings agree on it. It is ~1.2 MHz
clear of the 915.8–916.4 cluster, its floor is the campaign-wide −116 dBm, and its nearest
neighbour of any strength is −104 dBm.

**Envelope B — the eight US915 500 kHz channels.** Their centres are exactly the DTS grant
range's endpoints, 903.0 + 1.6 MHz × k. Integrated floor is ≈ **−110 dBm**, i.e. 6.0 dB
above the per-bin −116 — the bandwidth penalty a BW500 receiver pays before any occupant.

| Channel | Integrated floor | Worst peak | |
|---|---|---|---|
| **909.4 MHz** | −109.6 dBm | **−107.0 dBm** | **clear — the pick if Envelope B is ever triggered** |
| 911.0 MHz | −110.3 dBm | −102.0 dBm | clear, second choice |
| 906.2 / 907.8 | −110.0 dBm | −96 / −89 dBm | occupied |
| 903.0 / 912.6 / 914.2 / 904.6 | ≈ −110 dBm | −79 / −77 / −66 / −64 dBm | **strong occupants — do not use** |

**Half the Envelope B grid is unusable**, including 914.2 MHz, where `gatelink-gate` — the
site GateLink will occupy — sees −66 dBm. That is worth carrying into any future Envelope B
trigger: the fallback is real but it is not a free eight-channel choice.

**One limit that post-processing cannot lift.** The survey measured 125 kHz every 200 kHz,
so **37.5 % of the band was never looked at** and a transmitter sitting entirely in a gap
is invisible at any level. Absence of a peak was already weak evidence (`data/README.md`);
the gaps make it weaker. This bounds every "clear" verdict above and is a reason to keep
`cad_backoffs` under observation after D1 rather than treating the channel as settled.

---

## 6. Changelog

- **v0.43** — **The register goes dormant with the project**, 2026-12-26 (wind-down plan, WD-11). D91 closes, because
  v2.0 is fitted and running at the gate. D19 is parked. D28 and D29 stay open, each with its latest reading. M1–M3,
  M8–M11, M13, M16, M23, M26 and M27 are deferred, each with what reopens it. M27's removed parts were discarded. §2 says that its subsections are
  history.

- **v0.42** — **D92 ended**, 2026-12-03: the v2.0 input board is fitted, `input_mask` is 0, and the FIRE and
  hard-shutdown automations are on again (§3.20).

- **v0.41** — **D93 decided**, 2026-12-03: GateLink's firmware stops the MPPT's charger while charging is inhibited
  for cold, on `0x1043`'s threshold, with a disable row enabled by default. It amends PRD R-3.3b for that one write
  (§3.21).

- **v0.40** — **D90 closed and D92 decided**, 2026-11-11. D90's row is `input_mask`, with no spec revision. D92 deploys
  GateLink temporarily with no input board, amending D89 for that period (§3.20).

- **v0.39** — **Input board v1.2 becomes v2.0**, by operator decision 2026-11-04, and its reviewed schematic narrows
  D91 to the PCB design and the build date. The brief moves to `LRAN-Input-Board-v2.0-Brief`.

- **v0.38** — **M27's in-circuit test recorded**, 2026-11-03: Q1's and Q3's gates leak. M27 stays open. **D89 now
  swaps Q3 as well as Q1, and D90's mechanism is chosen.** Its row's name and any spec revision stay open.

- **v0.37** — **D89 resolved on 2026-11-03:** GateLink deploys on the repaired v1.1 input board. **D90 and
  D91 opened:** how firmware inhibits IN3 to IN6, and input board v1.2's content and build date. **M27
  added** for the Q1 and Q2 failures. §3.19 has the reasoning.

- **v0.36** — **M3's polarity measured at the gate**, by operator report of 2026-11-02, and it
  matches the firmware. IN6's off-state check stays open for GL2.

- **v0.35** — **D84–D88 resolved on 2026-10-28**, the spec v0.19 set: `cell_temp_c`'s
  sentinel, `bms_flags` bits 1–5 unknown with `bms_alarms`, `detail` for `BMS_ALARM` and
  `MPPT_ERROR`, true entropy at a roll's draw, and D49 amended by D88. §3.18 has the
  reasoning, and spec v0.19 carries the text.

- **v0.34** — **M14 closed on 2026-10-26** on the MPPT's own history: ten days on the gate's
  50 W panel, each reaching absorption and float.

- **v0.33** — **D83 resolved on 2026-10-24, superseding D77.** GateLink deploys on six
  inputs. D77's premise was a firmware defect: IN5–IN8 do not sample until P1's direction
  register is written, and both StamPLCs read them once it is. D72 and M3 apply again
  (§3.17). The *Adding a decision* line named D77 as the highest issued, which D78–D82 had
  overtaken; it now names D83.

- **v0.32** — **D78–D82 resolved on 2026-10-15**, the spec v0.18 set: `ACTUATOR_FAULT`,
  `0xFF` for the VE.Direct code fields, `node_flags` bit 7, `CHARGE_INHIBITED`'s `detail`,
  and schema `0x13` for R-6.4c. §3.16 has the reasoning, and spec v0.18 carries the text.

- **v0.31** — **D77 resolved on 2026-10-12.** GateLink deploys on the StamPLC whose IN5–IN8
  do not read, with four inputs. FIRE and the alarm output go unmonitored, and their
  requirements stay as placeholders. D72 and M3 are dormant (§3.15).

- **v0.30** — **M7 closed on 2026-10-10.** The pack current's sign is bit 15, not bit 14,
  and its unit is 0.1 A, not 10 mA. W6 stays open in the spec until a revision states it.

- **v0.29** — **D25 and M4 closed on 2026-10-08.** The BSS138 stays in both VE.Direct
  directions. M4 closes on the carrier's in-circuit result rather than a scope reading, by
  the operator's decision.

- **v0.28** — **M12's row names its outcome**: GateLink PRD v0.17 drops node current
  from R-4.4b. No decision changes.

- **v0.27** — **M12 done on 2026-10-06**: the StamPLC's INA226 reads VIN but not the
  node's current or the bank's. No decision changes.

- **v0.26** — **D44 links `docs/gatelink/gatelink-config.md`**, which it cited as
  `/docs/gatelink-config.md`, a path that does not exist. No decision changes.

- **v0.25** — **D26 and D27 amended on 2026-10-02** to describe the rev 0.3 carrier. D26
  no longer excludes the AMS1117, because the carrier feeds it from its own 5 V buck
  rather than from `EXT_5V`. D27's DIN-rail sub-item is withdrawn, and **M15** with it.
  §3.14 has the reasoning, and GateLink PRD v0.15 carries the requirement changes.

- **v0.24** — **D73–D76 resolved on 2026-10-01**: four readings B5's code chose become the
  specification. They settle which frame refuses a write-class `HEX_REQ`, that a `HEX_RSP`
  repeats its request's `seq`, that `write_enable/set` is not retained, and which VE.Direct
  topics §16.2 and §16.6 list. §3.13 has the reasoning, and spec v0.17 carries the text.

- **v0.23** — **D70–D72 resolved on 2026-09-25**: a request that may have executed before
  a node reset is not retried under §10.3, a `BOOT` event reports the reset cause, and a
  node sends active alarms again at boot. §3.12 has the reasoning, and spec v0.16 carries
  the text.

- **v0.22** — **D5's fallback taken.** The bridge moved to espMqttClient on 2026-09-25
  (BF-37). D5's outcome records it; the decision itself is unchanged.

- **v0.21** — **D62–D69 resolved on 2026-09-25**, the spec v0.15 set: two topics named,
  four PHY-change answers, bandwidth's legal points, bench answers published whatever
  `simnode_diag_enable` says, a `log` leaf, a boot key for bridge events, **W15** closed by
  a `status` bit and **W16** by a rule. §3.11 has the reasoning, and spec v0.15 carries the
  text, with D60's and D61's.

- **v0.20** — **D61 proposed and resolved on 2026-09-24**: a bridge per-node row,
  `deployed`, keeps a provisioned node that is not deployed out of the polls and the PHY
  fleet until it is heard. §2.5 and §3.10 have the reasoning. The specification's text
  waits for its next revision.
- **v0.19** — **D60 resolved on 2026-09-24**: `RESTORE_DEFAULTS` keeps the committed PHY
  group, and a PHY trial's `CONFIG_ACK` carries `APPLIED_NOT_PERSISTED`. §3.9 has the
  reasoning. The specification's text waits for its next revision.

- **v0.18** — **D59 proposed and resolved on 2026-09-24**: how §12.4's PHY
  commit-and-revert moves a fleet. §2.4 has the gaps, the proposal and three questions, and
  §3.8 the operator's answers: accepted as drafted, with **W17** left until after GateLink
  deploys. Spec v0.14 carries the text.

- **v0.17** — **M22 done on 2026-09-23.** Saturating the bridge's WiFi cost no measurable
  LoRa PER, so the Bridge PRD's R-4.4 policy of no mutual exclusion stands and R-4.4c's
  antenna separation is not called for. §5.3's row carries the numbers and the limit: the
  bench cannot see desense near sensitivity. Bridge Impl Plan §8.1.3 is the write-up.

- **v0.16** — **D58 resolved on 2026-09-23.** The operator accepted §2.3's `ROLL_CONTEXT`
  and answered its three questions: a command in the roll window is refused, `ver` stays
  `2`, and the name and value stand. Review added three rules, which the operator accepted:
  a roll that does not complete stays pending, a node answers `ACTUATOR_BUSY` to a roll
  while a command is in flight, and the bridge polls every registered node at boot. New
  **§3.7** records them, and §2.3 gains a note pointing there.

- **v0.15** — **D58 proposed, open**: how the bridge resumes commanding a node after its own
  restart. The bench found on 2026-09-23 that a bridge restart reuses command `seq` values a
  surviving node has seen. The operator chose the direction the same day, a forced new node
  context. New **§2.3** carries the proposed mechanism and three questions awaiting the
  operator's answer. §1's highest issued decision number moves to **D58**.

- **v0.14** — **D17's row no longer says spec §5.3 reads `(LoRaBridge)`**; spec v0.10 changed it on 2026-09-10 and the row was not updated. **D43–D56 resolved: runtime configuration from Home Assistant.** The
  operator chose the general `config/set` route and accepted every recommendation of
  `LRAN-Config-Set-Brief` on 2026-09-19; the brief is **superseded**. New **§3.6** carries
  the reasoning. **D50–D54** followed from the v0.13 read-through the same day, filling five
  gaps in `CONFIG` semantics. **D55 and D56** followed from the operator's reading: `len`
  becomes a byte count that is a multiple of the `ptype`'s width, and the PHY parameters
  become runtime-configurable under §12.4's commit-and-revert. **D42 is amended**: its deferred `config/*` payloads are now D48's. No
  frame layout changes, so `ver` stays `2`. **D57 closes W10 on 2026-09-20**: a `GET_ALL`
  answer too large for one frame becomes several `CONFIG_ACK` messages marked
  `MORE_FOLLOWS`, and §3.6 carries the count that settled it — GateLink's named parameters
  reach 171 of 193 bytes, three rows short of the ceiling. §1's highest issued numbers are
  corrected to **D57** and **M26**; v0.12 added M25 and M26 without updating them.

- **v0.13** — **D1's frequency confirmed on 24 hours of measurement, and D33's standing
  condition 3 answered.** The operator accepted **917.4 MHz** on 2026-09-20 and declined
  `LRAN-D1-Frequency-Change-Brief`'s proposed move to 917.2 MHz, which measured busier in
  **24 of 24 hours** in brief §5's parallel run. **No parameter changes**, so brief §6's
  list is not executed: no constant, no boot banner, no test assertion, no specification
  revision, no board and no citation sweep. **D33 is not reopened**, but condition 3 was
  false as written — 917.4 MHz does carry a co-channel occupant — so new **§3.4.1**
  restates it around characterising occupants rather than finding none, and records the
  Davis as accepted at a 0.005 % duty. **M25 is done**: the instrument became
  `firmware/chan-capture/` rather than `lora_task`'s sampler. **M26 stays open and stops
  gating D1 and D33**; what still needs it is §5.4's unconfirmed attribution of the
  915.8–916.4 MHz cluster. §3.1 and §5.4 are left as written, being dated records. The
  brief is superseded. Highest issued numbers are unchanged at **D42** and **M26** — this
  revision mints no decision. Bridge engineering log, 2026-09-20; full reading in
  `LRAN-D1-Parallel-Capture-Analysis`.

- **v0.12** — **M25 and M26 added; §3.4 gains a note against its own instrument.** The
  operator identified Z-Wave and Insteon on the property on 2026-09-17, neither of which
  §3.1's inventory records, and neither of which a LoRa CAD can detect. **No decision
  changes status**: the entries record that D33 standing condition 3's named check cannot
  fire, and schedule the measurement that would let it. Bridge engineering log,
  2026-09-17.

- **v0.11** — **D35–D42 resolved: the spec v0.12 set.** Eight questions raised during
  bridge B3a and simnode B0, collected in `LRAN-Spec-v0.12-Brief` and accepted by the
  operator on 2026-09-16; the brief is **superseded**. New **§3.5** carries the reasoning,
  including the property checked across the whole set — no answer changes a frame layout,
  so `ver` stays `2` and no vector regenerates. **M24 is done**: the SX126x cannot filter
  node addresses in LoRa mode, verified against the datasheet, which withdraws a §12.1
  requirement and opens **W14** against §17.1. Protocol Spec **v0.12** carries every
  outcome. Highest issued numbers are now **D42** and **M24**.

- **v0.10** — **D34 amended, not reopened.** A review found that `CommandGate` as the
  library plan specified it would execute a bridge retry twice on a receiver that
  dispatches on another task, which GateLink's plan does. The operator accepted
  `LRAN-P8-CommandGate-Brief`'s recommendations on 2026-09-11: the high-water mark
  advances in `check()`, a retry inside the execution window is in flight and not
  answered, and cache storage is sized for the 1–32 range at 128 B per peer. **New
  §3.2.1** records it; §3.2 is left as written with a pointer, and the D34 row carries the
  amendment inline in the form D17's took. **No decision changes state.** Protocol Spec
  **v0.11** carries the outcome; library milestone **P8** implements it. The brief is
  **superseded**. What GateLink's ACK waits for stays open and is recorded in §3.2.1.

- **v0.9** — **D1 is closed, and D33 closed with it.** SF9, BW 125 kHz, CR 4/5, 917.4 MHz,
  −4 dBm conducted with the fitted 3.0 dBi antenna, inside Envelope A. Both rows moved from
  §2 to §3 and **§3.4 records what was chosen and why**; §2.1 and §2.2 keep their numbers and
  their wording, with a pointer added, because 22 documents cite them. The two decisions
  close together because §2.1's fourth bound makes `BW` and the rule section one decision.
  **The SF tie-break is the substance:** W9 wants SF7 and B1b's 2.2 dB fade tail wants SF9,
  and SF9's cost is a runtime-configurable `backoff_max_ms` while SF7's risk is a USB reflash
  at a gate with no OTA. `LRAN-D1-PHY-Decision-Brief` is **superseded**, not edited to agree.
  **M19 done and W7 closed** — §15.1's table was already on the BW125 / CR 4/5 basis, so it
  needed confirming rather than recomputing. Protocol Spec **v0.10** carries §12.1, §12.3's
  1500 ms window and §15.1. **The range-test firmware still sits on the provisional
  915.0 MHz**, recorded in §3.4 as the one loose end this decision creates.

- **v0.8** — **D1's row gains a pointer, and its status does not change.** All four bounds
  named in §2.1 have reported — M6 2026-09-09, M20 2026-09-05, M21 2026-09-06 — so D1 is now
  a decision to make rather than a measurement to run, and nothing in the register said that
  in one place. The evidence was spread across §2.1, §2.2, §5.4, the M21 findings, Protocol
  Spec §12 and §15, and the range-test log's 2026-09-09 entry;
  [`LRAN-D1-PHY-Decision-Brief`](./LRAN-D1-PHY-Decision-Brief.md) assembles it and
  recommends a working point. **The brief decides nothing and this file remains the only
  place D1's status is recorded** — when D1 closes, this row changes and the brief is marked
  superseded rather than edited to agree.

- **v0.7** — **D17 amended: the bridge is `Bridge Node`, not `LoRaBridge`.** The register
  recorded the name the project used before its own document set settled on **Bridge
  Node**, and because this is the only place a decision's status lives, the two names ran
  side by side across every document until an audit found them. `lran-bridge` remains the
  firmware target and **"LoRa Bridge" remains the HA device name**, a user-visible string
  rather than a second node name. Retired across the live document set in System PRD
  v0.11. **No decision changed state**, and no other decision is affected.
  **One live instance is left on purpose:** Protocol Spec §5.3's node-table gloss reads
  `(LoRaBridge)`. Changing it bumps the specification to v0.10 and makes all 21 binding
  citations stale, which is a large mechanical change to buy a name gloss, so it is
  **deferred to the next substantive specification revision** and recorded in D17 so it is
  not lost. Archived documents keep the old name throughout, as superseded records should.

- **v0.6** — **D31 closed: the copyright holder is Robert J. Lee.** `LICENSE` written at
  the repo root with the MIT text and `Copyright (c) 2026 Robert J. Lee`; the `<holder>`
  placeholder replaced in the 87 source files that carried it, and in `secrets.h.example`
  and `tools/vectors/embed.py`'s emitted header. **M17 is marked done** and **D11's row
  updated** — D11 itself has been resolved since v0.1 and only its dangling "holder name
  outstanding" note needed changing. **The first public push is no longer blocked**, with
  one caveat that was recorded rather than glossed and then discharged: System PRD §11.3
  also requires `THIRD_PARTY_NOTICES.md`, an attribution obligation of the MIT and BSD
  components rather than a D31 residual. It is now written, and it records what is actually
  in a build rather than restating §11.1 — auditing the two against each other turned up
  **two components in the build that §11.1 lists nowhere** (Unity, and the ThingPulse
  SSD1306 driver) and an **LCD row that names the wrong package** (M5GFX, MIT with
  LovyanGFX BSD-2-Clause inside it, resolved through M5StamPLC). Those are findings about
  the build, not decisions, so they live in the notices file's §3.
  **Header correction:** this file's header still read **v0.4** while §6 already carried a
  **v0.5** entry — the v0.5 edit bumped the changelog and not the header. Corrected here by
  numbering this revision **v0.6**, not by renumbering v0.5.
- **v0.5** — **M20 closed.** Its M21 residual is done as post-processing on the committed
  R11 trace — `tools/rangetest/survey_reintegrate.py`, host-tested, output committed as
  `2026-09-06-m20-reintegration.csv` — and the results are in new **§5.4**. The
  re-integration found an occupant cluster at **915.8–916.4 MHz** that the original
  inventory missed, including a **−54 dBm** peak at `bridge-house` on 916.0, 62 dB above
  the floor and the loudest signal in the campaign; it sits exactly where a small move off
  the provisional 915.0 MHz would land. **917.2–917.6 MHz is the Envelope A
  recommendation** on both the all-sites and deployed-sites scorings, and **909.4 MHz** is
  the Envelope B pick — with the finding that **half the US915 500 kHz grid is unusable
  here**, 914.2 MHz included, where the GateLink site sees −66 dBm. D1's frequency now has
  a ranked, reproducible answer rather than a survey to read.
- **v0.4** — **M21 closed, D33 reopened, D1 amended, D28's outlook improved.** Neither
  radio module is certified under §15.249 — both carry §15.247 DTS **and** DSS grants — and
  D33's fixed-channel, no-hopping mode exists inside those grants **only at BW500** within
  903.0–914.2 MHz. Two envelopes are documented in `LRAN-M21-FCC-Grant-Findings`;
  **Envelope A (§15.249) is the plan of record**, and the reason is measured rather than
  modelled: the 2026-09-04 gate-bearing walk ran at its **−4 dBm conducted ceiling** with
  the confirmed 3.0 dBi antenna and closed at 0 % PER across all six positions, while the
  same walk at −9 dBm — the SX1262's hard floor — lost 12.5–25 % at SF7. Envelope B is
  retained behind three explicit triggers. **D1 gains a fourth bound** tying `BW` to the
  rule section (§2.1), and **§2.2** records what M21 changed for D1 and D28 as a dated
  entry rather than by editing their rows. Recorded separately in **§3.3**: the grants
  **do not transfer** — custom firmware, a non-modular Heltec grant, an external antenna
  outside the Heltec declaration, and a co-location requirement the Wio's modular grant
  forbids — so the operative frame is **§15.23 home-built**, permanently, and no node may
  be represented as FCC certified. §3.1 is left as written and annotated, per the rule that
  a dated record is corrected by a new entry rather than rewritten. Backlog: **M20's field
  work is marked done** (the 2026-09-05 R11 re-walk) with its M21 amendment reduced to
  post-processing of the committed trace; **M6 gains the conducted-power and sanity-check
  requirements** and records how far the walk actually reached; **M5 is superseded by M23**;
  **M21 closes**; and **M22** (bridge LoRa PER under WiFi load) and **M23** (BLE RSSI and
  LoRa isolation inside the steel enclosure) are added.
- **v0.3** — **D34 added, closing Protocol Spec W12**: §9.4 steps 4–6 are **split**
  rather than placed whole — steps 4, 5 and the state half of 6 become
  `lran::CommandGate` in `/lib/lran-protocol/`, dispatch stays in the application.
  Reasoning in **§3.2**, including the finding that changes the schedule: §9.2 makes
  every authenticated type bridge → node, so **steps 4–6 apply to nothing on the
  bridge today** and the real deadline is the first firmware that accepts a `COMMAND`
  — simnode B0 and GateLink M3, **not** the range test. Two consequences worth
  carrying: `dedup_cache_depth` becomes a `lran-config` parameter, and §10.4 is
  **silent on the check/execute/record window**, recorded here as a specification gap
  rather than patched locally.
- **v0.2** — **D32 and D33 merged in** from a standalone entries file, which is now
  deleted; a second file holding decisions is exactly the split this register exists to
  prevent. **D32** fixes RadioLib as the SX1262 driver for every firmware in the repo.
  **D33** closes Protocol Spec **W5** — a single fixed channel, no hopping, at or below
  the §15.249 power provisions — and is recorded as *settled with standing conditions*
  rather than as a bare outcome, because the power ceiling is **EIRP** and a later move
  to higher conducted power, a larger fleet, or a co-channel occupant each reopens it.
  Their rationale beyond a table cell is in **§3.1**. **D1 is amended, not closed**: new
  **§2.1** records the three things that now bound it, the most consequential being that
  **range test results do not close D1 on their own** — the frequency needs the ambient
  survey and the power needs D33's grant conditions. Backlog gains **M20** (ambient RSSI
  sweep at both ends, blocking D1's frequency and D33's third standing condition) and
  **M21** (module FCC grant conditions); **M18 is marked done** with W4's closure; M6's
  owner moves to the range test tasks document. Parent link repaired for the `docs/`
  reorganization.
- **v0.1** — Initial release. Extracted from `lran-prd-v0_8` §13 and §13.1 so that
  decision churn no longer requires editing the system overview, and so that a single
  status is authoritative rather than restated across six documents. Content carried
  forward unchanged in substance; **D1–D31 retain their numbers**. Reorganized into
  open / resolved / retired sections, since a flat table of thirty-one rows in which
  twenty-two are done buries the six that need attention. Added an owner column mapping
  each decision to the document where its outcome is written up. The measurement backlog
  is renumbered **M1–M19** and split by consequence — previously it was an unordered
  list whose "top item" was identified only in prose.

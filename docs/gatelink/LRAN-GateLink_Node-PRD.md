# LRAN GateLink Node PRD

**Document:** `LRAN-GateLink_Node-PRD`
**Version:** 0.33
**Node:** `GateLink`, node ID `0x01`
**Status:** Requirements settled. Several field measurements outstanding.
**Parent document:** [`LRAN-System-PRD`](../LRAN-System-PRD.md)
**Binding protocol:** [`LRAN-Protocol-Specification`](../shared/LRAN-Protocol-Specification.md) **v0.19**
**Companion:** [`LRAN-GateLink_Node-Implementation-Plan`](./LRAN-GateLink_Node-Implementation-Plan.md)
**Last updated:** 2026-12-26

> **This document states goals and requirements only.** Part numbers, pin maps, wiring
> detail, firmware architecture and bring-up procedure live in the implementation plan.
> Frame layouts and enumerations live in the protocol specification and are never
> restated here.

---

## Table of contents

1. [Overview](#1-overview)
2. [Goals and non-goals](#2-goals-and-non-goals)
3. [Interfaces and protocols](#3-interfaces-and-protocols)
4. [Hardware requirements](#4-hardware-requirements)
5. [Firmware requirements](#5-firmware-requirements)
6. [Power requirements](#6-power-requirements)
7. [Home Assistant entity requirements](#7-home-assistant-entity-requirements)
8. [Safety requirements](#8-safety-requirements)
9. [Test and verification requirements](#9-test-and-verification-requirements)
10. [Changelog](#10-changelog)

---

## 1. Overview

### 1.1 What GateLink is

A remote LRAN node roughly **87 m (285 ft)** from the house, controlling and monitoring a
solar-powered driveway gate installation. It presents the gate to Home Assistant as a
`cover` with a hold-open mode, reports gate and solar and battery state, transports
charge-controller configuration in both directions, and detects and classifies vehicle
traffic through the gate.

It is, architecturally, a **discrete-I/O device plus two serial transports**: it reads
debounced contacts, drives momentary relays, parses a VE.Direct stream, and polls a BLE
battery BMS. It decodes no proprietary bus.

### 1.2 Installation context

The **gate controller, charge controller, battery and GateLink all share a single
existing enclosure.** The gate motors are mounted externally on the gate itself and are
driven through dedicated motor ports on the controller — **no motor resides inside the
enclosure.**

Four consequences shape requirements elsewhere in this document:

- All signal runs — accessory I/O, VE.Direct — are short, inches to a couple of feet.
- Motor current enters the enclosure only via the controller's own supply and motor
  terminals, so worst-case ground offset on signal lines is negligible.
- The BLE battery BMS sits within inches of the node.
- **The enclosure is outdoors.** It sees sub-freezing winter mornings and summer solar
  gain, and the host platform is rated 0–40 °C (§4.5, **D29**).

### 1.3 Installed equipment GateLink interfaces to

| Equipment | Role |
|---|---|
| Nice/Apollo **1050** control board | Gate operator. Retains all safety authority (§8) |
| Victron **MPPT 75/15** charge controller | PV charging; telemetry and configuration source |
| **12 V 100 Ah LiFePO4** pack with BLE BMS | Node supply, and the only good SOC source |
| **Diablo DSP-7LP** loop detector | Two safety loops wired **in series** into one channel, producing a **single** dry contact |
| Self-contained **exit wand** sensor | At least 20 ft further inside the gate than the inside safety loop |
| Remote keypad, panel keyswitch + pushbutton, handheld remote | Existing human controls, all preserved (§3.1) |
| 2 × 2 W LED lights | Night-only lighting. **Not** controlled by GateLink, but dominant in the power budget (§6) |

---

## 2. Goals and non-goals

### 2.1 Goals — gate control

- **G-1. Momentary open.** Open the gate; the controller's auto-close returns it.
  Analogous to pressing open on a remote.
- **G-2. Open and hold.** Open the gate and hold it open until instructed to close.
  **The common case** — deliveries, contractors, guests.
- **G-3. Close.** Release the hold, or close immediately.
- **G-4.** All commands SHALL be issued through the controller's **documented accessory
  inputs**, replicating what a human control panel does.

### 2.2 Goals — monitoring

- **G-5. Gate state** — open, closed, moving — from the controller's programmable relay
  outputs.
- **G-6. Hold state observed, not assumed.** An open gate with nothing counting down to
  auto-close is a held gate, **whoever held it**.
- **G-7. Vehicle detection and direction-of-travel classification** from the existing
  safety-loop and exit-wand contacts, tapped directly.
- **G-8. Alert on vehicle detection while the gate is being held open.** This is the
  **primary operational requirement** behind G-7.
- **G-9. Immediate, separately routable alert on any FIRE assertion.**
- **G-10. Hard-shutdown / entrapment alarm state** reported.
- **G-11. Full charge-controller status**, plus **read/write access to all its
  configuration registers**, with GateLink acting as transport only.
- **G-12. Battery health and state of charge** from the pack BMS.

### 2.3 Goals — configurability and development

- **G-13. Every timing interval, window and threshold GateLink uses SHALL be settable
  at runtime from HA**, without reflashing and without a walk to the gate.
- **G-14.** Built-in bench debug tooling sufficient to exercise every code path
  **without moving a large motorized gate**.

### 2.4 Non-goals (v1)

- **BusT4.** The controller's protocol bus is not used. See
  [`LRAN-Research-Archive`](../archive/LRAN-Research-Archive.md).
- **OTA.** GateLink is USB-only. This constrains the protocol (Protocol Spec §13.1) and
  is the reason G-13 exists.
- **Gate position reporting** (percentage open). Discrete states only — §7.3.
- **Stop, partial open, step-by-step and block/release** as HA commands. Terminals for
  some of these remain free.
- **Controlling more than one gate operator or charge controller.**
- **Replacing or modifying the controller's own safety logic.** §8.
- **Firmware power optimization as a design driver.** §6.3.

---

## 3. Interfaces and protocols

### 3.1 Gate controller — documented accessory I/O

GateLink drives and reads the controller **exclusively through terminals the
manufacturer documented for third-party use.** Nothing is reverse-engineered, nothing
touches a 24 V rail, and nothing depends on a bus being awake.

#### 3.1.1 Design principle — present as a control panel

Every command is a **momentary dry-contact closure** on an input the controller already
expects a human device to drive; every status read is a dry contact the controller
already provides for signalling accessories.

Two consequences are requirements in their own right:

- **R-3.1.1a. All GateLink outputs SHALL be momentary pulses on normally-open
  contacts.** No maintained assertions anywhere. There is no relay state that, if
  welded or stuck, holds the gate in an abnormal condition. Hold-open is a **latched
  state inside the controller**, set and cleared by pulses, not a wire held down.
- **R-3.1.1b. All existing human controls SHALL be paralleled, never replaced.** Adding
  a dry contact in parallel with an existing one costs nothing and preserves every
  manual path — keypad, keyswitch, remote, front panel.

#### 3.1.2 Output requirements — four momentary relays

| Relay | Function | Serves |
|---|---|---|
| K1 | **OPEN and LOCK** | G-2 |
| K2 | **UNLOCK** | G-3 |
| K3 | **Momentary open** | G-1 |
| K4 | **Immediate close** | G-3 |

- **R-3.1.2a.** Pulse width SHALL be `relay_pulse_ms`, default **500**, runtime
  configurable. The controller's internal input debounce is undocumented and nothing in
  the design is sensitive to a longer closure; 500 ms buys actuation margin for free.
- **R-3.1.2b.** GateLink SHALL never assert two conflicting relays simultaneously, and
  SHALL enforce a minimum inter-pulse spacing.
- **R-3.1.2c.** K2 SHALL precede K4 whenever the gate is held — a locked controller
  ignores a close command. GateLink sequences this automatically; HA sees a single
  "close" operation.

#### 3.1.3 Wake is solved by construction

The controller wakes on **command-class** inputs — those that cause an action or state
change — and not on conditioning inputs that merely qualify motion already in progress.
Every relay in §3.1.2 drives a command-class input, so **the pulse that carries the
command is also the pulse that wakes the board** (**D21**).

- **R-3.1.3a.** No dedicated wake mechanism, wake relay, or fail-safe-STOP wiring SHALL
  be required, and nothing SHALL depend on the controller's standby configuration.
- **R-3.1.3b.** **Standby SHALL remain enabled** on the controller (**D20**). It is the
  largest single lever in the power budget (§6.2).
- **R-3.1.3c.** GateLink SHALL allow `post_wake_settle_ms` (default **500**) after a
  pulse before evaluating state, and SHALL NOT conclude a command failed until at least
  `command_confirm_timeout_s` (default **5**) has elapsed.

#### 3.1.4 Input requirements — six isolated inputs

| Input | Source | Reads |
|---|---|---|
| IN1 | OUT1 relay, programmed **OPEN** | Gate is at the fully-open position |
| IN2 | OUT2 relay, programmed **MOVING** | Gate is in motion **or** open with the auto-close timer running |
| IN3 | Loop detector contact, paralleled | Safety loops (either loop) |
| IN4 | Exit wand contact, paralleled | Exit wand |
| IN5 | FIRE terminal, sensed | Someone used the keypad FIRE code |
| IN6 | Alarm output, sensed | Hard shutdown / entrapment latch |

> **GateLink reads all six inputs (D83, 2026-10-24).** D77 had made IN5 and IN6
> placeholders because the deploying StamPLC's IN5–IN8 read nothing. That was a firmware
> defect, and both StamPLCs read them once it was fixed (Implementation Plan §3.2).

**R-3.1.4a. Gate and hold state SHALL be derived from IN1 and IN2 as follows:**

| IN1 (OPEN) | IN2 (MOVING) | State |
|---|---|---|
| 0 | 0 | **Closed and idle** — the only state in which the controller can sleep |
| 0 | 1 | **Moving** — opening from closed, or closing once past the open limit |
| 1 | 1 | **Open, auto-close countdown running** — the gate will close on its own |
| 1 | 0 | **Open and held** — nothing is counting down, so a lock is in force |

> **The bottom row is the one that carries this design.** `OUT = Moving` stays
> energized through the auto-close countdown, not merely during motion. An open gate
> with no countdown is therefore a gate somebody locked open — and **it does not matter
> who**: LRAN's own OPEN+LOCK, the programmed handheld remote, the keyswitch, or the
> keypad FIRE code all land in the same observable state. This makes hold state a
> *measurement* rather than a flag the firmware hopes is still true, and it is what
> lets G-8's alert cover manual holds (**D18**).

> **A gate stopped partway also reads 0/0, so it reports as closed.** IN1 and IN2 carry only
> OPEN and MOVING, and no input senses the closed limit. On 2026-12-26 the operator stopped a
> closing gate by hand, and HA showed `closed` for 35 s until the next command (engineering
> log). **`closed` therefore means "not fully open and not moving", and is not proof that the
> gate is shut.** One obstruction sends no alert, because the 1050 raises its alarm output only
> after two in a row.

- **R-3.1.4b.** A hold SHALL NOT be declared until a stable 1/0 reading has persisted
  for `hold_confirm_ms` (default **2000**). The 1/1 state is briefly re-entered at the
  start of a close cycle before the gate leaves the open limit, and whether MOVING dips
  momentarily at the open limit is **`TBM`** (M2). The same timer absorbs both.
- **R-3.1.4c.** Direction of travel during motion SHALL be inferred from the previous
  stable state, which GateLink tracks. This is sufficient for the `cover` entity.
- **R-3.1.4d.** **Acquisition SHALL be by polling, not interrupt**, at `input_poll_ms`
  (default **100**, configurable 20–500), with debounce expressed as
  `input_debounce_samples` (default **2**) — two consecutive agreeing reads.

> **Why 100 ms is generous, not marginal.** Direction discrimination (§3.2) operates on
> windows of seconds to tens of seconds; the closest pair of events of interest is
> separated by at least 20 ft of driveway; and the controller's own inputs are debounced
> in hardware. 100 ms leaves three orders of magnitude of margin and gives the I/O task
> room to be preempted by BLE or VE.Direct work without missing an edge. The interval
> may also be **stretched at runtime** if the timing budget ever gets tight — a
> configuration change, not a reflash.

- **R-3.1.4e.** GateLink SHALL publish the raw debounced input bits alongside every
  derived state, so that a derivation bug is diagnosable from a logged frame without a
  firmware change or a walk to the gate.

### 3.2 Vehicle detection — **REQUIRED**

#### 3.2.1 Installed detection hardware

| Signal | Source | Position | Semantics |
|---|---|---|---|
| **SAFETY** (IN3) | Loop detector | Two loops, one outside and one inside the gate, wired **in series** into one channel | **Single** dry contact. Asserts when a vehicle is over **either** loop. The two loops are *not* separately observable |
| **EXIT** (IN4) | Self-contained wand sensor | **At least 20 ft** further inside the gate than the inside safety loop | Separate dry contact |

Both contacts are tapped **in parallel** with their existing connections to the
controller.

#### 3.2.2 Direction classification

| First rising edge | Then | Classification |
|---|---|---|
| `EXIT` | `SAFETY` | **EXIT** — vehicle departing |
| `SAFETY` | `EXIT` | **ENTRY** — vehicle arriving |
| either | *(no second edge within window)* | `UNDETERMINED` |
| both within one debounce period | — | `UNDETERMINED` |

Four properties of the installed topology shape the logic:

1. **The window must be large.** A departing vehicle trips EXIT, then waits for the
   gate to open before reaching SAFETY. Gaps of 10–30 s are normal.
2. **SAFETY cannot distinguish inside from outside.** A traversal produces one
   continuous SAFETY assertion spanning both loops, not two separable pulses. **The
   classifier must not attempt to read structure inside a single SAFETY assertion.**
3. **EXIT is also an actuator.** The wand's assertion causes the controller to open the
   gate, so an open transition shortly after an EXIT rising edge is self-evidently
   exit-triggered.
4. **Wand hold behaviour must be characterized** (**M10**). Some self-contained wands
   de-assert after a hold time even with a vehicle stationary above them, which would
   produce repeated edges from an idling vehicle.

#### 3.2.3 Requirements

- **R-3.2.3a.** GateLink SHALL represent the instantaneous state of SAFETY and EXIT as
  discrete booleans in the status payload.
- **R-3.2.3b.** GateLink SHALL derive direction of travel from the rising-edge ordering
  in §3.2.2.
- **R-3.2.3c.** A detection event SHALL trigger an **immediate unsolicited push**,
  independent of the poll schedule.
- **R-3.2.3d.** Classification SHALL be implemented as a state machine with an explicit
  idle-reset condition, so that partial traversals — a vehicle pulls up to the wand and
  reverses; a vehicle stops on the loops and waits — resolve to `UNDETERMINED` rather
  than corrupting the next real traversal.
- **R-3.2.3e.** Configurable parameters: `detect_sequence_window_ms` (default
  **60000**), `detect_sequence_idle_ms` (default 10000), `input_debounce_samples`
  (default 2), `held_open_alert_repeat_s` (default 0 = one alert per detection).
  `held_open_alert_repeat_s` is a **rate limit**, by operator decision 2026-10-13. At 0,
  every detection while HELD_OPEN alerts. Above 0, a detection within that many seconds
  of the last alert sends `VEHICLE_DETECTED` instead and sets `detect_flags` bit 4
  (Protocol Spec §7.2.5). The limit filters the double alert from a vehicle towing a
  trailer.
- **R-3.2.3f.** After a detection resolves as a traversal, a new detection SHALL NOT start
  until SAFETY and EXIT have both been clear for `detect_sequence_idle_ms`. Each edge in
  that time restarts it. Property 2 above holds for a vehicle long enough to span both
  loops. A small vehicle can clear one before reaching the other, so SAFETY pulses twice,
  and on the way out the second pulse otherwise starts a false partial entry (engineering
  log, 2026-11-02).

> **What R-3.2.3f costs.** A trailer inside that time is part of the crossing it follows,
> which is the wanted result. A second vehicle inside that time is not counted either, and
> if the first raised the held-open alert, the second raises none. A partial detection
> does not wait, so a vehicle that backed off a sensor does not hide the next one.

#### 3.2.4 Held-open alert — the primary operational requirement

The need: *the gate is sometimes deliberately left standing open — deliveries,
contractors, guests — and in that state any vehicle movement through it should notify by
email and SMS from HA.*

- **R-3.2.4a.** The gate is **HELD_OPEN** whenever §3.1.4 reports a confirmed hold,
  **whatever the source** — LRAN's own command, the handheld remote, the keyswitch, the
  keypad FIRE code, or a hold observed across a reboot and therefore unattributable.
- **R-3.2.4b.** While HELD_OPEN, any rising edge on SAFETY or EXIT SHALL:
  1. Raise a `vehicle_while_held_open` alert in an **immediate event push**, carrying
     the hold source.
  2. Include the direction classification if available at push time, and **send a
     follow-up refining the same event** when classification completes.
- **R-3.2.4c. There SHALL be no arming delay.** Alerts fire on the first edge, with no
  dead window.

> **Why no arming delay.** With hold state *observed* rather than inferred, there is no
> risk of firing on a normal traversal: a routine pass leaves the auto-close countdown
> running, which asserts IN2, which is not a hold. An earlier revision carried a
> 30-second arming delay that existed solely to suppress false positives from an
> inferred "statically open" condition. Measuring the condition removes the need for it.

- **R-3.2.4d.** Because this drives email and SMS, the event SHALL be delivered as a
  **non-retained** message (Protocol Spec §16.3), not solely as a retained
  `binary_sensor` state. Retained sensors replay on HA restart and on discovery
  refresh, which would produce spurious 2 AM notifications. **The binary sensor is for
  dashboard visibility; the event is the automation trigger.**

#### 3.2.5 FIRE is an emergency, not a mode

The keypad's FIRE code is used **only for testing and in a real fire emergency.** It is
not a routine hold-open mechanism, and treating an assertion as merely another way to
hold the gate open understates it.

- **R-3.2.5a.** Any rising edge on IN5 SHALL generate an **immediate, independent event
  push on its own topic**, non-retained, regardless of gate state — in addition to
  recording the hold source when the gate is open.
- **R-3.2.5b.** GateLink **senses** FIRE and **never asserts it** (§8).

> Keeping FIRE separate from the held-open event lets HA route it differently. This is
> the one signal in the system that should be allowed to wake someone up.

### 3.3 Charge controller — VE.Direct

- **R-3.3a.** GateLink SHALL continuously parse the ~1 Hz **text protocol** stream,
  cache the latest complete snapshot, and watch the charger error field.
- **R-3.3b.** GateLink SHALL support the bidirectional **HEX protocol** for read and
  write of all charge-controller configuration and status registers, acting as
  **transport only** — it SHALL NOT interpret register semantics, hold a register
  cache, or replay writes. **One exception (D93):** R-6.4f's write of the charger's
  device mode, which GateLink makes on its own.
- **R-3.3c.** Text and HEX SHALL be multiplexed on one UART. **The text protocol SHALL
  NOT be disabled**; the 1 Hz stream is the primary telemetry source.
- **R-3.3d.** One outstanding HEX transaction at a time. On timeout
  (`hex_timeout_ms`, default 1000) GateLink SHALL return an explicit timeout status
  rather than silence.
- **R-3.3e.** GateLink SHALL enforce the write-authentication rule: HEX Set and Restart
  commands require a valid MAC (Protocol Spec §7.6). This is one of three independent
  gates on charge-controller writes; the other two are enforced on the bridge. GateLink
  SHALL answer a refused write-class request with the frame spec §7.6 names for the step
  that refused it (**D73**), and every `HEX_RSP` SHALL repeat its request's `seq`
  (**D74**).
- **R-3.3f.** GateLink SHALL publish an explicit **staleness flag** when no complete
  text frame has arrived within timeout.

> **Why write protection is a safety requirement and not a convenience.** Writing charge
> parameters under LiFePO4 is a **battery-damage path**. Re-enabling temperature
> compensation or equalization on a lithium pack is exactly the kind of one-character
> mistake that is invisible until the battery is harmed.

### 3.4 Battery BMS — BLE

- **R-3.4a.** On `bms_poll_s` (default **300**), GateLink SHALL connect over BLE, read
  state of charge, pack voltage, pack current, cell voltages, temperatures and
  alarm/protection flags, then **disconnect**.
- **R-3.4b.** GateLink SHALL de-initialize the BLE controller between polls rather than
  leaving the stack resident.
- **R-3.4c.** BMS alarm or protection flags SHALL trigger an immediate unsolicited push.
- **R-3.4d.** A failed BLE connection SHALL NOT block or delay any other node function.
  BMS data is published with a **staleness age**; consumers treat absence as unknown,
  **not as zero**.
- **R-3.4e.** The connect/read/disconnect cadence SHALL leave the BMS reachable from a
  phone between polls. The pack accepts **one connection at a time**, so a persistent
  connection would lock the vendor app out entirely. At the default interval the BMS is
  free ~98% of wall-clock time, and an HA switch SHALL allow polling to be suspended.
- **R-3.4f.** GateLink SHALL publish the **BLE link RSSI** as ongoing evidence for
  **D28**.

> **Why the BMS and not the charge controller.** LiFePO4 has a famously flat discharge
> curve — roughly 13.2–13.3 V across 20–80% SOC — so voltage-derived SOC is close to
> meaningless through the middle of the range. The charge controller compounds this: it
> measures **charge** current only, so coulomb counting on discharge is unavailable from
> it. **The BLE BMS is the only good SOC source in the base BOM** (**D15**).

- **R-3.4g. SOC provenance SHALL be published.** The fallback chain is `bms_ble` →
  `smartshunt` → `voltage_coarse`, and which one is in use is a runtime condition. An
  SOC figure whose provenance is invisible is worse than no SOC figure.

### 3.5 LoRa and the bridge

GateLink is a LoRa endpoint. All framing, addressing, authentication, sequencing,
fragmentation and media-access behaviour is defined in
[`LRAN-Protocol-Specification`](../shared/LRAN-Protocol-Specification.md) and is **not restated
here**. Node-specific obligations:

- **R-3.5a.** GateLink is node `0x01` and emits status schema `0x13`, event schema
  `0x11`, config schema `0x12` and health schema `0xF0`. Schema `0x13` is `0x10` plus
  R-6.4c's count (Protocol Spec §7.2.10, **D82**).
- **R-3.5b.** GateLink SHALL transmit on: a poll request; gate or hold state change;
  non-zero charger error, where `0xFF` means not available and is not an error (Protocol
  Spec §7.2.2, **D79**); vehicle detection; FIRE assertion; hard-shutdown alarm; BMS
  alarm; configuration change; boot.
- **R-3.5c.** GateLink SHALL verify MAC, context and sequence before pulsing any relay,
  before applying a configuration change, and before passing a HEX write.
- **R-3.5d.** GateLink SHALL deduplicate commands on `(ctx_id, seq)` and return the
  cached ACK rather than pulsing twice. **A relay pulse is not idempotent**; the bridge
  retrying an ACK it never received must not move the gate again. A command whose relay
  write failed SHALL be answered `ACTUATOR_FAULT`, and its cached ACK carries that result
  (Protocol Spec §8.2, **D78**).
- **R-3.5e.** GateLink SHALL take a new context when the bridge sends `ROLL_CONTEXT`, and
  SHALL refuse the roll with `ACTUATOR_BUSY` while a command is still executing (Protocol
  Spec §10.6, **D58**). A bridge restart resets the bridge's command `seq`; without the
  roll, GateLink would answer the bridge's next commands from its dedup cache and never
  run them.

**A reset, directed or not** (Protocol Spec §10.7, **D70–D72**). A watchdog, a panic or a
brownout can reset GateLink at any moment, including between a relay pulse and its ACK.
The bridge does not resync a command that may have run (D70). These requirements cover
the node's side:

- **R-3.5f.** GateLink SHALL send the `COMMAND_ACK` for an accepted `REBOOT` and reset
  only once that frame is on the air (Protocol Spec §8.1).
- **R-3.5g.** GateLink SHALL send a `BOOT` event after every boot, carrying the reset
  cause in `detail` (§8.14, **D71**). A directed reboot reads `REBOOT_COMMAND` only if
  GateLink records its intent before it resets, in memory that survives a software reset.
- **R-3.5h.** GateLink SHALL draw `ctx_id` from a true entropy source (§10.1), at boot
  and at every roll (**D87**). The boot draw may come before BLE starts, so GateLink
  enables the entropy source for it. A roll may come between BMS windows, with BLE down.
  **Verified by** `ctx_id` logged across consecutive reboots of each cause in §8.14 that
  the bench can produce, and across consecutive rolls, with no repeat, and by reading each
  draw's call site.
- **R-3.5i.** GateLink SHALL send `FIRE_ASSERTED` or `HARD_SHUTDOWN` after its `BOOT`
  status when the condition is present at boot (**D72**). An event queued at a reset is
  lost, and a second alert is the accepted price of never missing a fire.
- **R-3.5j.** **No relay may energize from reset until the firmware drives it.** The
  relay drivers SHALL hold every output off through the boot ROM and a watchdog reset,
  whatever state the ESP32's pins pass through. A pulse at boot is an unauthenticated
  gate command. **Verified by** each relay's contact observed on a logic analyzer through
  a power cycle and a watchdog reset. The analyzer sees the contact, not the coil, so a
  coil glitch shorter than the relay's operate time does not show; the operator accepted
  that limit on 2026-10-28 (engineering log, 2026-10-07). A brownout is out of scope: the pack's BMS cuts off near
  10 V and the node runs down to at least 5.25 V, so VIN reaches the reset point only if
  the BMS and the battery have both failed.
- **R-3.5k.** GateLink SHALL reset the SX1262 through its reset line at every boot. An
  ESP32 reset does not reset the radio, which can be left transmitting or on a PHY trial's
  settings.
- **R-3.5l.** GateLink SHALL set `node_flags` bit 7 while its FIRE and alarm inputs are
  not sensed (Protocol Spec §7.2.8, **D80**). Under **D83** they are sensed, so GateLink
  does not set it. Otherwise
  `input_bits` bits 4 and 5 read 0, which says "not asserted" about inputs nothing
  measured. **An input `input_mask` names is the exception (D90):** it reads 0 in
  `input_bits` and bit 7 stays unset, because bit 7 cannot mark IN5 and IN6 apart. HA reads
  the mask from `config/state` to tell a masked input from a clear one.

---

## 4. Hardware requirements

Part numbers, pin assignments and wiring detail are in the implementation plan. These
are the requirements those choices must satisfy.

### 4.1 I/O requirement

**Four momentary dry-contact relay outputs and six inputs, two of which are 12 V
voltage-sense.** This is the requirement that drives platform selection.

### 4.2 Host platform

- **R-4.2a.** The host SHALL be an **M5Stack StamPLC** (Stamp-S3A / ESP32-S3FN8).

> **Why this is a requirement rather than an implementation choice.** The I/O profile in
> §4.1 is met **natively** by an industrial controller — four SPDT relays on screw
> terminals, eight opto-isolated 5–36 V inputs, 6–36 V supply input, DIN mount — and met
> by a bare radio module only with an external relay module, per-channel resistive
> dividers with clamp diodes, and a 12 V→USB-C adapter bolted on. The platform choice
> **removes three subassemblies and every hand-built discrete circuit from the design**,
> which is a long-standing project preference. The cost is that the platform has no
> radio, which §4.3 addresses.

- **R-4.2b.** Relays, inputs, buttons and indicators sit behind I²C expanders and
  therefore consume **no general-purpose GPIO**. The design SHALL preserve that
  property; anything that spends GPIO on I/O breaks the radio pin budget.
- **R-4.2c.** Nonvolatile state SHALL live on **microSD**, not onboard flash, so a node
  rebooting repeatedly under a marginal supply does not wear internal flash.
- **R-4.2d.** The microSD SHALL be **optional by design**: absent, the node runs on
  firmware defaults and accepts runtime configuration into RAM only.

### 4.3 Radio

- **R-4.3a.** LoRa SHALL be an **external SX1262 module, 915 MHz, SPI**, on a carrier
  board.
- **R-4.3b.** The module SHALL switch its RF path with **DIO2 and at most one GPIO**.
  The chosen module needs that GPIO, because its maker does not tie DIO2 to the RF
  switch, and the carrier's pin map assigns one to it. A module that requires separate
  TXEN and RXEN lines is excluded, and so are most PA/LNA "long range" variants.
- **R-4.3c.** The module SHALL run from 3.3 V and SHALL state its **TCXO voltage** —
  the radio driver must be given the correct value or the radio will not calibrate.
- **R-4.3d.** The carrier SHALL provide a **local 3.3 V regulator**. The host exposes
  **no 3.3 V rail** (**D26**). Its 5 V expansion rail sits near 4.76 V under load, so a
  regulator fed from that rail needs dropout ≤300 mV. A regulator fed from the 12 V pack
  through a step-down on the carrier does not.
- **R-4.3e.** The LoRa antenna SHALL be **outside the steel gate-controller enclosure**,
  via an SMA bulkhead on that enclosure. See §4.3.1 for the full RF path, which crosses
  two bulkheads, and for what depends on it.
- **R-4.3f.** The carrier SHALL be **supported at the end away from its header**, by a
  standoff or bracket, not free-floating on the header (**D27**). The SMA bulkhead and
  the VE.Direct cable both pull on the board, and an outdoor enclosure that sees a
  seasonal thermal cycle is no place for something hanging on a connector.
- **R-4.3g.** The SX1262 reset SHALL NOT be wired to the host's shared peripheral reset
  line. A radio driver pulsing that line would also reset the display and an I/O
  expander — **and therefore risks disturbing relay state.**
- **R-4.3h.** The node SHALL enforce **strict mutual exclusion between LoRa transmit and
  BLE activity**, via one shared interlock rather than two independent schedulers. The BMS
  poll and the LoRa TX path are inches apart inside a metal cavity (§4.3.1); this is cheap
  here and, unlike on the bridge, there is nothing that requires a continuously held radio
  link. **See the Bridge PRD for why the bridge deliberately does not do this** — the
  asymmetry is a decision, not an oversight.
- **R-4.3i.** TX power SHALL be configured as **two runtime parameters**,
  `tx_power_dbm` and `antenna_gain_dbi`, never one combined EIRP figure, and the
  firmware SHALL compute EIRP from them and **refuse to transmit above the configured
  envelope ceiling**. The envelope itself (Protocol Spec §18.2) is a runtime parameter, and
  a bandwidth/power combination valid in one envelope and not the other SHALL be rejected.
  GateLink has no OTA: a compile-time ceiling is a walk to the gate.

### 4.3.1 The enclosure stack and the RF path

Confirmed **2026-09-06**. Recorded as requirements because two separate analyses now depend
on this arrangement, and a mechanical change made for unrelated reasons would silently
invalidate them.

```
steel gate-controller enclosure  (outdoors, at the gate)
├── 1050 gate controller, MPPT charge controller, Reno loop detector
├── 100 Ah LiFePO4 pack + BMS              ← the BLE target, 6-8 in away
└── plastic GateLink enclosure             ← RF-transparent
    └── StamPLC + carrier
        └── Wio-SX1262 IPEX
              -> SMA-female bulkhead on the PLASTIC enclosure
              -> SMA male-to-female jumper
              -> SMA-female bulkhead on the STEEL enclosure
              -> 19 cm stick antenna, claimed 3.0 dBi, vertical, OUTSIDE
```

- **R-4.3.1a.** The LoRa antenna SHALL be a **vertically mounted 19 cm stick of nominally
  3.0 dBi**, and that gain figure SHALL be what is written into `antenna_gain_dbi`
  (R-4.3i). It is the direct term in the EIRP calculation and the conducted ceiling that
  follows from it is **−4 dBm** (Protocol Spec §18.2).
- **R-4.3.1b.** The **steel** enclosure SHALL remain conductive and substantially closed.
  **What would falsify the analyses that rest on it:** replacing it with a non-conductive
  enclosure, cutting a large aperture, or moving the LoRa antenna inboard of it. Any of
  those invalidates the LoRa-to-BLE isolation argument (M21 handoff §4) and the premise
  that makes the EIRP figure meaningful at all. **The tracked check is M23**, which
  measures the isolation term directly.
- **R-4.3.1c.** The **plastic** inner enclosure carries no RF analysis and may be changed
  freely. It is transparent at both 915 MHz and 2.4 GHz. Recorded so that a later reader
  does not treat the two enclosures as interchangeable.
- **R-4.3.1d.** The internal LoRa run SHALL use **properly shielded assemblies with sound
  connectors**, kept short and routed away from the motor harnesses. It is the one radiator
  that sits *inside* the cavity with the BLE receiver and the BMS, and leakage there has
  nowhere to go. **A poor BLE reading at M23 is a cable and connector question before it is
  an antenna verdict.**
- **R-4.3.1e.** Feedline and connector loss across the two bulkheads (0.5–1.5 dB) SHALL be
  assumed **0 dB for compliance** and **1.5 dB for link budget**. Never one figure for
  both, and never the flattering one for compliance.

### 4.4 Supply

- **R-4.4a.** GateLink SHALL be powered **directly from the 12 V LiFePO4 pack** through
  an inline fuse to the host's VIN terminal block. No intermediate 12 V→5 V adapter.
- **R-4.4b.** The node SHALL measure and publish **its supply voltage** from the onboard
  INA226, whose bus voltage reads VIN (measurement M12). **No provision exists for
  measuring the node's own current, and none is planned.** The INA226's shunt sits on the
  host's 5 V output, which GateLink does not use, so `node_ma` carries its unavailable
  sentinel. Node consumption stays a budget figure, checked against the bank at V-11.
  Node current was a nice-to-have, never a requirement.
- **R-4.4c. Nothing SHALL depend on a clean shutdown or on RAM surviving a power
  event.** Unlike a lead-acid pack, which sags, a LiFePO4 pack goes to **zero volts at
  the terminals** when the BMS opens. GateLink will not brown out gracefully; it will
  drop dead and reboot when the BMS re-closes.

> This is benign for the gate interface: all relays de-energize and assert nothing, and
> the gate's true state — including whether it is being held open — is readable from
> IN1/IN2 the moment the node returns. Short of a wiring fault there are exactly two
> ways this node loses power: the pack BMS opens, or the inline fuse blows. The first
> announces itself days ahead through BMS telemetry (§3.4); the second is
> catastrophic-only.

### 4.5 Environment

- **R-4.5a.** The host is specified **0–40 °C** and the enclosure is outdoors. **This
  is a deliberate, instrumented exceedance, not an oversight** (**D29**).
- **R-4.5b.** GateLink SHALL publish **all three available temperature sensors** — the
  host's own, the charge controller's, and the pack's — and log them across a full
  season before any thermal mitigation is fitted.

> **The concern is the high end.** At the cold end the exposed parts are electrolytics,
> the LCD (which ghosts badly when cold and is a debug aid, not a functional dependency)
> and RTC crystal accuracy — none of them things the system depends on, and the exposure
> is a few hours of a winter morning. At the hot end the concern is real and cumulative:
> a sealed box in summer sun is the case that shortens component life. Mitigation is a
> ladder — verify the existing screened vents, then shade, then a thermostatic fan —
> and a decision to climb it should rest on **logged maxima, not a datasheet number**.
> The pack's own low-temperature charge inhibition (§6.4) makes enclosure temperature a
> value the system wants regardless, so instrumenting D29 costs nothing extra.

### 4.6 Detector power

- **R-4.6a.** The loop detector SHALL be powered from an **ungated** supply terminal, so
  that it remains live during controller standby.

> Without this, the held-open alert is unimplementable: the gate standing open is
> precisely when the controller sleeps, and a detector on gated power would be dark —
> and it would not matter how GateLink acquired the contact. Cost is ~1 mA continuous,
> 0.02 Ah/day. **Secondary benefit, independent of LRAN:** inductive loop detectors
> need time to tune after power-up, and continuous power removes the window where the
> detector was powering up cold at the moment a gate cycle began. *(Already done in the
> field — see the implementation plan's integration observations.)*

### 4.7 Display

- **R-4.7a.** The display SHALL be **off by default in all normal operating modes**.
- **R-4.7b.** A user button SHALL toggle it, starting an inactivity timer
  (`display_timeout_s`, default 60); a press while on SHALL blank immediately.
- **R-4.7c.** The display SHALL power on and **remain on, ignoring the inactivity
  timer, whenever any debug mode is active**, returning to manual behaviour when the
  last debug mode exits (**D6**).
- **R-4.7d.** Only the **backlight** is switched; the panel stays initialised.
- **R-4.7e.** `display_mode` (**D92**) SHALL select the behaviour: `2`, the default, is
  R-4.7a to R-4.7c; `1` keeps the backlight on; `0` keeps it off, and neither a button nor
  a debug mode lights it. The backlight is lit at boot, so a reset shows the boot page for
  one `display_timeout_s`.

> An earlier design switched display *rail power*, which required full re-initialisation
> after every cycle — a known way to build a display that works exactly once. Switching
> the backlight retires that failure mode entirely.

---

## 5. Firmware requirements

### 5.1 Responsibilities

1. **Command driver** — pulse K1–K4 on authenticated command; enforce pulse width and
   inter-pulse spacing; never assert conflicting relays.
2. **State reader** — debounce IN1–IN6; derive gate **and hold** state; maintain the
   hold source.
3. **Detection and direction classification** (§3.2).
4. **VE.Direct text reader** — parse continuously, cache, watch the error field.
5. **VE.Direct HEX transport** — multiplex with the text stream; enforce the write
   rule. **No local interpretation of register semantics.**
6. **BLE BMS client** — duty-cycled connect / read / disconnect.
7. **LoRa endpoint** — receive commands, transmit status/ACK/event; CAD and backoff
   before transmit; fragmentation for oversized payloads.
8. **Trigger and cache logic** (R-3.5b).
9. **Authentication** (R-3.5c, R-3.5d).
10. **Configuration management** (§5.3).
11. **Power management** — WiFi **off**; BLE **duty-cycled**; **backlight off** in
    normal operation. No light-sleep, no RX duty-cycling (§6.3).
12. **Debug tooling** (§5.4).

### 5.2 Scheduling requirement

- **R-5.2a. The I/O service SHALL NOT be starved by any blocking call.** Inputs are
  polled and relay pulses are timed in firmware, both over the same I²C bus. BLE
  polling, VE.Direct HEX round-trips and LoRa transmission SHALL NOT run inline with the
  I/O loop — put I/O on its own task or a strict cooperative slot.

> The 100 ms poll relaxation (R-3.1.4d) makes this far less delicate than a 10–20 ms
> poll would, but the requirement stands: **a relay pulse whose trailing edge is late is
> a command of the wrong length.**

### 5.3 Configuration management

- **R-5.3a. Every timing interval, window, threshold and debounce value GateLink uses
  SHALL be changeable at runtime, from HA, without reflashing** (G-13). GateLink has no
  OTA, it is ~87 m away, and reflashing means a laptop and a walk.
- **R-5.3b.** Configuration SHALL be carried by an **authenticated** frame pair. A
  parameter that changes how the gate is driven is a command.
- **R-5.3c.** Three layers: **defaults compiled into firmware**, **overrides on
  microSD** loaded at boot, **live values in RAM**.
- **R-5.3d.** A change SHALL be applied to RAM immediately, then written to SD. **With
  no card fitted, or an unwritable one, the change SHALL still be applied and still
  ACKed — reported explicitly as applied-but-not-persisted.**

> A deliberate degradation, in two directions at once: a missing card must never make
> the node unconfigurable, **and HA must never be told a value was saved when it was
> not.** The persistence status is published as a diagnostic sensor, so a node quietly
> running unsaved configuration is visible rather than surprising.

- **R-5.3e.** GateLink SHALL publish its **full effective configuration** on boot, on
  change, and on request, with each value marked `default` or `override`. A
  restore-defaults command SHALL clear every override except the committed PHY group
  (spec §8.10, **D60**). The marking is the node's own, carried by each `CONFIG_ACK`
  result's `OVERRIDE` bit (spec §7.4, **D68**).
- **R-5.3f.** Unknown keys SHALL be rejected individually with a reason, never silently
  ignored; the remainder of the set still applies. Out-of-range values SHALL be
  **clamped to the documented range with the clamp reported**, not applied quietly.
- **R-5.3g.** microSD SHALL also carry on-node logging and retained counters — which is
  the point: repeated writes stay off internal flash (R-4.2c).

#### 5.3.1 What is *not* runtime-configurable

- **The HMAC key** and any other secret. Flash only, provisioned over USB.
- **LoRa PHY parameters, except through commit-and-revert.** Changing these from HA
  means changing the link you are changing them over, and one mismatch leaves the node
  unreachable until someone walks to it with a laptop. **D56** therefore allows a PHY
  change only through Protocol Spec §12.4's commit-and-revert: the old settings are
  persisted before the radio is retuned, confirmation is a frame received on the new
  settings, and both ends revert on silence. Protocol Library Plan §4 declares the six
  rows, `READ_ONLY` until that path is built. **D59** adds three points for this node
  (spec §12.4.2). A PHY change arrives only as a fleet operation from the bridge's topic.
  **Without a usable nonvolatile store, GateLink refuses the PHY group** with `READ_ONLY`,
  because a committed change it cannot persist would be lost at the next reboot. That store
  is NVS, not the microSD, so a missing card does not block a change (operator,
  2026-10-13). A revert is reported with `EVENT` `PHY_REVERTED`.
- **Node ID and schema versions**, which are contractual.

### 5.4 Debug and bench tooling requirements

- **R-5.4a. Relay dry-run mode.** A switch that makes GateLink **log and publish every
  relay pulse it would have issued without energizing anything.** This is the single
  most valuable debug feature: command logic can be exercised end to end — HA → LoRa →
  bridge → node → decision — **without moving a large motorized gate.**
- **R-5.4b. Input injection.** Synthetic assertions on IN1–IN6 in configurable order and
  spacing. **SHALL cover the long cases** — 30 s EXIT→SAFETY gaps and partial
  traversals — since those are exactly what a driveway test is slowest to reproduce.
- **R-5.4c. Packet loopback**, both RF (echo received frames) and internal (feed
  transmitted frames back into the receive parser with no radio).
- **R-5.4d. Dummy status push** — synthetic VE.Direct and gate-state data exercising the
  full pipeline without real hardware. Synthetic frames SHALL be **marked as synthetic
  all the way into HA history.**
- **R-5.4e. On-node logging to microSD**, leveled and rotating, so a fault occurring
  while the LoRa link is down is still recoverable afterwards.
- **R-5.4f.** Leveled serial logging.
- **R-5.4g.** Entering any debug mode SHALL light the display (R-4.7c).

---

## 6. Power requirements

### 6.1 Source

- **R-6.1a.** 12 V **100 Ah LiFePO4**, 50 W panel, MPPT 75/15. **100% of nameplate
  capacity is usable.**

| | Previous (75 Ah lead-acid) | Current (LiFePO4) |
|---|---|---|
| Usable | 37.5 Ah (50% derate) | **100 Ah** |
| Daily draw | ~7.3 Ah | **~7.0 Ah** |
| Autonomy at zero harvest | ~5.1 days | **~14.3 days** |
| Winter harvest ratio | 1.45× | **~1.5×** |

- **R-6.1b.** The charge controller SHALL be reconfigured for LiFePO4 **before the pack
  is first charged** — battery type user-defined, equalization **disabled**, temperature
  compensation **0 mV/°C**, absorption and float per the pack specification. Final
  values recorded in `docs/gatelink/mppt-config.md`.

> **Sequencing note.** This must happen before LRAN exists, so initial reconfiguration
> is done with the vendor app over a USB cable. **LRAN's HEX path is for ongoing
> adjustment and verification** — and for reading configuration back to confirm it has
> not drifted — not for initial setup. On boot GateLink reads the charge parameters so
> that a wrong profile is visible in HA rather than latent.

### 6.2 Standby is the largest lever

- **R-6.2a.** Controller standby SHALL be retained (R-3.1.3b), and the OUT terminal
  programming SHALL be chosen so that the **resting state — closed and idle — remains
  free to sleep.**

| Programming | Standby is inhibited… | Verdict |
|---|---|---|
| `OUT = Closed` | whenever the gate is closed — i.e. nearly always | **Never use.** Effectively disables standby |
| `OUT = Open` | only while the gate stands open | **Chosen for OUT1.** Bounded, zero in the resting state |
| `OUT = Moving` | while moving, or counting down | **Chosen for OUT2.** Standby-neutral — the board is awake in both conditions anyway |

> **Any energized OUT relay prevents standby** (**D23**). The coil is a load the board
> will not carry while asleep, so programming an OUT terminal is also a decision about
> when the controller is allowed to sleep — and the wrong choice is quietly expensive.
> Disabling standby outright would cost roughly 19% of winter harvest and contradict the
> manufacturer's own solar guidance.

- **R-6.2b.** The **residual cost is the hold-open case**: while the gate is held, OUT1
  is energized and the controller runs at active current for the duration. This is
  unavoidable — any programming that reports "open" must hold a coil while open — and it
  is bounded, self-limiting, and visible in telemetry.

### 6.3 Firmware power optimization is not a design driver

- **R-6.3a.** GateLink SHALL prefer the **simple, always-on, low-latency design** in
  every case. No light-sleep, no RX duty-cycling, no night profile.

> **Findings that support this.** The two 2 W LED lights are ~57% of site consumption —
> more than every other load combined — so real headroom comes from LED runtime, not
> firmware. A bigger battery does not fix a harvest deficit; it extends the
> ride-through, and what 100 Ah bought is **cloud tolerance and time to notice.** The
> RX duty-cycling design would have saved ~0.36 Ah/day — **0.36% of usable capacity** —
> against real costs in complexity, latency and overnight data continuity. And the
> radio is not the constraint anyway: continuous LoRa receive adds ~5 mA on top of an
> ESP32-S3 that dominates at tens of mA, and the MCU stays awake regardless to parse the
> 1 Hz VE.Direct stream. *(The duty-cycling design is preserved as a reserved feature in
> Protocol Spec §17.1, for a possibly battery-powered WellLink.)*

### 6.4 Low-temperature charge inhibition

The pack's BMS blocks charging below approximately 0 °C. This is correct behaviour and
is accepted — the reserve covers it. **But it must be observable**, because its symptom
— a battery not recharging on a sunny day — is otherwise indistinguishable from a
failing panel or charge controller.

- **R-6.4a.** GateLink SHALL publish a **charging-inhibited** indication, derived from
  the BMS flag and pack temperature when available.
- **R-6.4b.** GateLink SHALL ALSO be able to infer it **from VE.Direct alone**, for the
  case where BLE is unavailable:

  > PV voltage at least 1 V above battery voltage **AND** charger state is
  > bulk/absorption **AND** battery current ≈ 0 **AND** battery voltage not rising,
  > sustained for `charge_inhibit_confirm_s` (default 300) ⇒ **charging inhibited**

  The test is PV *voltage*, not PV power: a charger whose battery takes nothing harvests
  nothing, so its PV power reads 0 W in exactly the case this requirement detects
  (engineering log, 2026-10-27). The 1 V margin is the PV voltage above battery that
  Victron's SmartSolar manuals give as the floor for charging once it has started; the
  75/15's own figure has not been checked.

- **R-6.4c.** GateLink SHALL maintain a **cumulative Ah drawn since charging was last
  active**, so a multi-day cold event shows consumed reserve rather than just a boolean.
  It travels as `ah_drawn_dah` in status schema `0x13` (Protocol Spec §7.2.10, **D82**),
  which leaves this document to define "charging active" and the current integrated.
  Both are operator decisions of 2026-10-28.

  > **Charging active** ⇔ charger state is bulk, absorption or float **AND** VE.Direct
  > battery current > 0

  > **Ah drawn** = BMS remaining capacity at the last read while charging was active
  > **minus** BMS remaining capacity at the latest read, floored at 0

  The count reads 0 while charging is active. **No current is integrated.** The count is
  the fall in the BMS's own remaining-capacity figure, which steps in 0.1 Ah. Neither
  current GateLink reads can carry its own standing draw of about 44 mA. `pack_ma` steps
  in 0.1 A, so that draw reads 0, and a cold night integrated from it would read 0 Ah
  (engineering log, 2026-10-27). VE.Direct's battery current never sees the draw at all,
  because GateLink takes its supply from the pack, not from the charger's load output
  (R-4.4a).

  **The count is a lower bound on the charge drawn, not a measure of it**, by operator
  decision of 2026-11-02. Across 19.3 h on GateLink's load alone, which should draw about
  0.8 Ah, the BMS's remaining capacity fell 0.1 Ah (engineering log, 2026-11-02). Why it
  under-counts is not established, and no larger load has been checked, so a multi-day
  cold event may have used much more reserve than the count shows. **Falsified by** a
  count larger than the charge a known load drew from the pack.

  With no reference reading, GateLink sends `UINT16_MAX`. A short charge between two BMS
  reads keeps the last reference, so a passing cloud does not blank the value. Charging
  that outlasts two BMS polls with no read drops it (operator, 2026-11-02). A
  reset loses the reference reading, so GateLink sends `UINT16_MAX` from then until
  charging is next active (Protocol Spec §7.2.10).
- **R-6.4d.** Upgrading the panel does not help while charging is inhibited, and the
  documentation SHALL say so where a panel upgrade is discussed.
- **R-6.4e.** GateLink SHALL name the path that decided an inhibition in
  `CHARGE_INHIBITED`'s `detail`: `1` for the BMS (R-6.4a), `2` for VE.Direct (R-6.4b)
  (Protocol Spec §8.9, **D81**).

**Since D93, GateLink also stops the charger.** A BMS-only inhibit may be inaccurate, and a
BMS opening its charge FET under real PV charging may damage the MPPT. The 75/15's own
low-temperature cut-off needs a battery temperature it does not have, and did not act on
2026-11-16 (Decision Register §3.21).

- **R-6.4f.** While the coldest pack sensor of a fresh BMS read is at or below
  `charge_inhibit_temp_c`, GateLink SHALL turn the MPPT's charger off through its
  device-mode register, `0x0200`. Once that sensor reads more than 1.0 °C above the
  threshold, it SHALL turn the charger on again. It SHALL write only when a read of the
  register differs from the mode it wants, and SHALL read the register again at least
  every 10 minutes. R-6.4b's inference does not act: a charger it stopped would clear it
  and be started again.
- **R-6.4g.** A config row, `charge_control_enable` (`0x1047`, default on), SHALL disable
  R-6.4f. Disabled, GateLink SHALL write nothing to the MPPT, except to turn on a charger
  its own last write turned off.
- **R-6.4h.** With no fresh BMS temperature, GateLink SHALL want the charger on. The BMS is
  then the only protection left, and a long outage of the readings must not stop all
  charging.
- **R-6.4i.** GateLink SHALL log each write of R-6.4f and R-6.4g, and each failed one, to
  its console and its card's fault log. The bridge's audit topic records only the writes
  the bridge passes.

---

## 7. Home Assistant entity requirements

Entity *types and sources* are requirements; discovery payloads and topic strings are
implementation. Topic grammar and retention rules are in Protocol Spec §16.

### 7.1 Control surface (**D8**)

**A `cover` with `device_class: gate` is the primary control surface** — native
open/close UI, voice-assistant support, dashboard cards, standard `cover.*` services.
Driven from real IN1/IN2 state, non-optimistic.

| HA operation | GateLink action |
|---|---|
| `cover.open_cover` | G-1 — momentary open |
| `cover.close_cover` | G-3 — release, then immediate close (`CLOSE` with `arg` 1) |
| `switch.turn_on` ("Hold gate open") | G-2 — open and lock |
| `switch.turn_off` ("Hold gate open") | Unlock; auto-close then closes |

**The cover always closes at once.** ▼ sends spec §8.1's `CLOSE` with `arg` 1, release
then immediate close, and there is no setting to change that. The release-only path is
the hold switch turned off, which lets auto-close finish the job (operator, 2026-10-28).

**The cover shows a direction that IN1 and IN2 cannot see.** Protocol Spec §8.3 infers
direction during motion from the previous stable state, and the bridge does that
inference: `MOVING` after `CLOSED` is opening, and after `OPEN_COUNTDOWN` or `OPEN_HELD` it
is closing. With no stable state remembered, after a bridge restart mid-travel, it shows
open rather than guess. Three limits follow from the wiring. After an obstruction or a
safety reversal the direction stays wrong until the next stable state. A closing gate
reads `OPEN_COUNTDOWN` until it leaves the open limit, so "closing" appears late. A gate
stopped partway shows as closed, and its next movement shows as opening in either direction
(R-3.1.4a).

**A `switch` rather than a second cover.** Hold-open is a persistent *mode*, not a
momentary action, and a switch models a mode correctly — it shows current state, it is
togglable from a dashboard, and it can be used as an automation condition. A button
would lose the state.

**The switch reflects the gate, not just LRAN.** Its state comes from the observed hold
derivation, so a hold set from the handheld remote or the keyswitch shows as on. Turning
it off releases the hold regardless of who set it, which is the behaviour a user expects
from a switch that claims to show one.

`cover.stop_cover` is **not implemented in v1**; the entity may omit stop or expose it
as unavailable.

### 7.2 Required entities

**Gate control and state**

| Entity | Type | Source |
|---|---|---|
| Gate | `cover` (gate) | IN1/IN2 |
| Hold gate open | `switch` | derived hold state |
| Hold source | `sensor` (text, diagnostic) | derived |
| Gate state | `sensor` (text, diagnostic) | IN1/IN2 |
| Auto-close pending | `binary_sensor` | IN2 while IN1 asserted |
| Held open by keypad | `binary_sensor` | IN5 |
| **FIRE asserted** | **`event`, non-retained** | IN5 — **route separately** |
| Hard shutdown | `binary_sensor` (problem) | IN6 |
| Movement cause | `sensor` (text) | derived |

**Vehicle detection**

| Entity | Type | Source |
|---|---|---|
| Safety detector | `binary_sensor` (occupancy) | IN3 |
| Exit wand | `binary_sensor` (occupancy) | IN4 |
| Last traversal direction | `sensor` (text) | derived |
| Last traversal time | `sensor` (timestamp) | derived from age |
| Vehicle while held open | `binary_sensor` (problem) | **dashboard visibility only** |
| **Vehicle while held open** | **`event`, non-retained** | **the automation trigger for email/SMS** |

**Battery and solar**

| Entity | Type | Source |
|---|---|---|
| Battery SOC | `sensor` (%) | BMS |
| Battery SOC source | `sensor` (text, diagnostic) | node — honest about provenance |
| Pack voltage / current | `sensor` | BMS |
| Battery voltage, charge current | `sensor` | MPPT |
| Pack temperatures | `sensor` ×4 | BMS |
| Cell voltages | `sensor` ×N (diagnostic) | BMS — publish on change |
| BMS alarm / protection flags | `binary_sensor` ×N | BMS |
| Cycle count / capacity | `sensor` (diagnostic) | BMS |
| **Charging inhibited** | `binary_sensor` (problem) | derived (§6.4) |
| BMS BLE polling | `switch` | node |
| Panel voltage / power, yield today | `sensor` | MPPT |
| Charge state, charger error | `sensor` (text/code) | MPPT |
| MPPT config readback | `sensor` ×N (diagnostic) | MPPT via HEX |
| MPPT config write enable | `switch` | **bridge-enforced** |

**Node health, environment, configuration, diagnostics**

| Entity | Type | Source |
|---|---|---|
| Node supply voltage | `sensor` (diagnostic) | INA226, reading VIN |
| Enclosure temperature | `sensor` | LM75 |
| MPPT temperature | `sensor` (diagnostic) | MPPT |
| Node uptime, boot count | `sensor` (diagnostic) | node |
| BMS link RSSI | `sensor` (diagnostic) | node — evidence for **D28**, and the continuous dataset **M23** reads a trend from. Required, not optional: a cavity null that develops after install shows here as a trend rather than as a silent failure |
| LoRa RSSI / SNR, missed polls, protocol version | `sensor` (diagnostic) | bridge |
| Commonly-tuned parameters | `number` (config) ×N | §5.3 |
| Configuration persisted | `binary_sensor` (diagnostic) | false ⇒ running unsaved config |
| Restore defaults | `button` | §5.3 |
| Relay dry-run | `switch` (config, diagnostic) | §5.4 |
| Poll interval | `number` (config) | bridge |

A `number` entity is required **per commonly-tuned parameter**, plus a raw key/value
path for the long tail. **Do not attempt to model every parameter as an entity.**

### 7.3 Position reporting — deferred

**v1 will not report position.** Time-based estimation on a gate that can be stopped,
reversed or obstructed produces confident wrong answers, and **a cover that lies about
being 40% open is worse than one reporting discrete states.**

---

## 8. Safety requirements

- **S-1. The gate controller remains the safety authority.** Obstruction, photocells and
  detector logic stay with the operator. LRAN issues commands through documented
  accessory inputs and *observes* detector state; **it must never be relied on to
  prevent unsafe motion.** §3.2 is a monitoring and notification feature, not a safety
  feature.
- **S-2. No safety interlock is bypassed.** FIRE was explicitly rejected as a command
  path because it **clears hard shutdown** — a latched entrapment state that must
  require human intervention. A remote path that cleared it would put an invisible
  bypass around a UL325 interlock. GateLink *senses* FIRE and *reports* hard shutdown; it
  never asserts either.
- **S-3. No lock-out hazard.** SHADOW was likewise rejected as a hold mechanism: it also
  *maintains a closed gate closed*, so a stuck assertion with the gate shut would prevent
  anyone — keypad, wand, remote, GateLink — from opening it.
- **S-4. No maintained assertions.** Every output is a momentary pulse on a
  normally-open contact. An unpowered, crashed or removed GateLink asserts nothing and
  the gate behaves exactly as it does today.
- **S-5. The privileged control gets the key.** The panel keyswitch drives OPEN+LOCK and
  the unsecured pushbutton drives UNLOCK. The reverse would let anyone who reaches the
  controller box hold the gate open indefinitely — a security defect at the panel.
- **S-6. Two independent manual UNLOCK paths are required and provided** (**D24**): the
  handheld remote already programmed with UNLOCK, and the panel pushbutton. **Plain STEP
  does not override a lock**, so without these a crashed GateLink would leave a held gate
  with no manual release. Both are recorded in `docs/gatelink/1050-config.md`.
- **S-7. GateLink SHALL NOT unlock the gate on boot.** An earlier design pulsed UNLOCK
  at startup to clear a lock a previous instance might have left. **That is withdrawn.**
  GateLink reads the real hold state at boot, adopts it, and marks the source unknown if
  it cannot attribute it. **Closing a gate that a person deliberately held open — after
  a power blip, with nobody watching — is the worse failure**, and releasing a hold stays
  an explicit act.
- **S-8. The held-open alert notifies; it does not close the gate.** No automatic close
  behaviour is initiated by LRAN beyond explicit HA commands.
- **S-9. Configuration changes are authenticated** (R-5.3b).
- **S-10. Fuse the battery tap.** A 100 Ah LiFePO4 delivers far higher short-circuit
  current than the lead-acid pack it replaces.
- **S-11. Charge-controller configuration is a remotely writable, battery-affecting
  path.** The three independent gates on writes are safety requirements, not
  conveniences.
- **S-12. Do not rely on graceful shutdown** (R-4.4c).
- **S-13. Measure IN5 and IN6 before connecting them** (**M3**). Both are voltage-sense,
  not dry contact, and the alarm output supplies fused 12 V. The inputs are rated
  5–36 V so there is no damage risk, but the measurement is required to get the sense
  polarity right — and IN5 is an emergency signal. **Active again by D83**: run it before
  IN5 and IN6 are connected at the gate.
- **S-14. The host is operated outside its temperature rating** (R-4.5a). This is a
  deliberate, instrumented exceedance. **If seasonal logging shows sustained excursions,
  mitigate — vents, shade, fan — or revisit the platform. Do not rationalise.**
- **S-15. The controller's protocol bus is not connected in v1.** Its connector carries
  24 V on an adjacent pin.
- **S-16. Grounding discipline.** Bring GateLink ground and the charge-controller signal
  ground to battery negative at a **single common point**, and keep motor-terminal wiring
  physically separated from signal grounds.

---

## 9. Test and verification requirements

*What must be proven. The procedure, the ordering and the acceptance criteria are in the
implementation plan.*

### 9.1 Verification requirements

| # | Must be proven | Why it is not optional |
|---|---|---|
| **V-1** | The radio works on the carrier board at the chosen pin map, TCXO voltage and RF-switch mode, with the 3.3 V rail holding under transmit load | Until this passes, GateLink has no radio. Failure is a documented trigger for reconsidering the co-processor fallback (**D30**) |
| **V-2** | The §3.1.4 state table holds against **real gate cycles**, driven by the keypad **and** by the handheld remote's OPEN+LOCK — in particular that MOVING stays asserted through the auto-close countdown, and that `hold_confirm_ms` rejects the transient 1/1 at the start of a close | The entire hold-observation design rests on this. It is measured, not assumed (**M2**) |
| **V-3** | Direction classification against the long cases — 30 s EXIT→SAFETY gaps, partial traversals, a vehicle stopped on the loops | The failure mode is a corrupted *next* traversal, which is invisible in a short test |
| **V-4** | The held-open alert fires on the first edge, for every hold source including a manual one, with no arming delay | This is G-8, the primary operational requirement |
| **V-5** | Held-open and FIRE events **fire exactly once and do not replay on HA restart or discovery refresh** | These drive email and SMS. A replay is a 2 AM notification about last Tuesday |
| **V-6** | VE.Direct **text parsing and HEX round-trip**, including write rejection when unauthenticated or disarmed | The round-trip is the proof that the charge controller accepts our drive level, which the vendor does not document. **Prove it; do not assume it** |
| **V-7** | The BMS client decodes the live pack in agreement with the reference implementation, and BLE RSSI is adequate at the **final mounting position and orientation**, sampled at **three positions and two orientations** | **D28**, via **M23**. Both ends share one steel cavity (§4.3.1), so the risk is a standing-wave null rather than attenuation, and a single reading cannot distinguish them. The same session measures LoRa-to-BLE isolation with the transmitter keyed and unkeyed |
| **V-8** | Every command path from HA, with **relay dry-run enabled first** | Command logic must be validated before anything can move the gate |
| **V-9** | Both manual UNLOCK paths, **before the first real hold-open** | **S-6**. A held gate with no manual release is the failure this guards against |
| **V-10** | Configuration round-trip: set every parameter, confirm the ACK, power-cycle, confirm the override survived — **then repeat with the microSD removed** and confirm the change still applies and is honestly reported as unpersisted | R-5.3d has two halves and the second one is the one that gets skipped |
| **V-11** | Measured daily consumption against budget, from the BMS's overnight ΔSOC. That is the bank's consumption, gate operator included, not the node's alone | The node cannot measure its own current (R-4.4b) |
| **V-12** | Seasonal enclosure-temperature log across all three sensors | **D29** closes on logged maxima, not on a datasheet |

### 9.2 Staged validation requirement

- **R-9.2a.** Validation SHALL proceed in stages that are **individually safe**, with a
  **read-only phase before any output is connected**: inputs wired and relays physically
  disconnected, validating state derivation, hold detection and direction against real
  gate cycles driven by existing controls. This phase **cannot move the gate.**
- **R-9.2b.** Relays SHALL then be wired with **dry-run enabled**, and dry-run disabled
  only after every command path has been exercised and both manual UNLOCK paths
  confirmed.
- **R-9.2c.** Any rewiring that would leave an **unsecured control able to assert a
  privileged function**, even transiently, SHALL be completed **before** the terminals
  are reprogrammed — not after.

### 9.3 Bench tooling requirement

- **R-9.3a.** Every verification in §9.1 except V-2, V-7 and V-11 SHALL be reachable
  **without a functioning gate installation**, using the §5.4 tooling — input injection,
  dry-run, loopback, dummy status, and simulated peripherals.

> This is not a convenience. Development that requires an ~87 m walk and a moving gate
> for every iteration will not get the iteration count it needs.

---

## 10. Changelog

- **v0.33** — **R-3.1.4a and §7.2 state that a gate stopped partway reads as closed**, seen at
  the gate on 2026-12-26. No requirement or firmware change.

- **v0.32** — **D93: GateLink stops the MPPT's charger while the pack is too cold to
  charge.** New R-6.4f to R-6.4i, and R-3.3b's one exception. The threshold is
  `charge_inhibit_temp_c`; `charge_control_enable` disables the action (operator,
  2026-11-16 and 2026-12-03).

- **v0.31** — **R-3.5l's exception for a masked input** (D90): bit 7 stays unset, and HA
  reads `input_mask`. **New R-4.7e, `display_mode`** (D92), and R-4.7 is now built. Both
  arrive with D92's temporary deployment (operator, 2026-11-11).
- **v0.30** — **R-6.4c states when the count is unavailable** as the firmware already
  behaves: only with no reference reading. No firmware change (operator, 2026-11-02).

- **v0.29** — **R-3.2.3f: a crossing holds off the next detection** until both sensors have
  been clear for `detect_sequence_idle_ms`. The wire format and the parameter table do not
  change (operator, 2026-11-02, after a bench run logged a false partial entry).
- **v0.28** — **R-6.4c's count is a lower bound.** Its check ran: the BMS's remaining
  capacity fell 0.1 Ah across 19.3 h on GateLink's load alone, against about 0.8 Ah expected
  (engineering log, 2026-11-02). The wire field and the firmware do not change.
- **v0.27** — R-3.5a drops "GateLink sends `0x10` until that count is built", because it now
  sends `0x13`. **R-5.3g and R-5.4e are met in purpose, not as worded:** GateLink's fault log
  rotates and survives a link outage, has no levels, and retains counters only as periodic
  lines (Impl Plan §6.4).
- **v0.26** — **§7.1's cover always closes at once**, and §7.2 drops the Close immediately
  switch (operator, 2026-10-28). ▼ sends `CLOSE` with `arg` 1, and the hold switch turned
  off is the release-only path. §7.1 also states the cover's direction inference and its
  two limits (Protocol Spec §8.3; HA Integration Plan §5, F1).

- **v0.25** — **Protocol specification v0.18 → v0.19.** R-3.5h covers a roll's draw as
  well as the boot's (**D87**), and its check reads each call site, because a log without
  a repeat cannot show the source was a true one. **D84** names the `INT8_MIN` GateLink
  sends for a missing temperature, **D85** the `bms_alarms` rule it already follows, and
  **D86** what `BMS_ALARM`'s and `MPPT_ERROR`'s `detail` carry. **D88** rewords D49 to fit
  the stores GateLink already uses.

- **v0.24** — **R-6.4c defines "charging active" and the count**, by operator decision
  2026-10-28. That unblocks **D82**'s schema `0x13`. Charging is active while the MPPT is
  in bulk, absorption or float with battery current above 0. `ah_drawn_dah` is the fall in
  the BMS's remaining capacity since then, not an integrated current, because `pack_ma`
  cannot carry GateLink's 44 mA draw and VE.Direct's current never sees it. **R-3.2.3e**
  states that `held_open_alert_repeat_s` is a rate limit (operator, 2026-10-13).
  **R-3.5j** is verified by a logic analyzer on the contacts, with the coil-glitch limit
  stated (operator, 2026-10-28).

- **v0.23** — **R-6.4b tests PV voltage, not PV power**, by operator decision 2026-10-27.
  On the bench, a full pack took no charge and the MPPT stayed in bulk with PV at 15–20 V,
  yet reported 0 W. The power test could never hold while the battery current was about
  zero.

- **v0.22** — **IN5 and IN6 are read again**, by operator decision 2026-10-24 (**D83**,
  superseding D77). D77's dead port 1 was a firmware defect. G-9, G-10, §3.2.5, R-3.5i, S-13
  and the three IN5/IN6 entities in §7 apply to the first release. R-3.5l stands, and
  GateLink does not set the bit.

- **v0.21** — **Protocol specification v0.17 → v0.18.** R-3.5a names status schema
  `0x13` (**D82**), and R-6.4c names its `ah_drawn_dah` field but does not yet define
  "charging active" or the current integrated. R-3.5b takes **D79**: `0xFF` in
  `mppt_err` is not a charger error. R-3.5d takes **D78**'s `ACTUATOR_FAULT` for a failed
  relay write. New **R-3.5l** sets `node_flags` bit 7 while D77 holds (**D80**), and new
  **R-6.4e** names the deciding path in `CHARGE_INHIBITED` (**D81**). W6's sign, positive
  for charge, needs no requirement here.

- **v0.20** — **§5.3: GateLink keeps its committed PHY group in NVS**, by operator
  decision 2026-10-13, so a missing microSD no longer refuses a PHY change. A card that
  failed after a commit would otherwise strand the node on D1's defaults.

- **v0.19** — **IN5 and IN6 become placeholders**, by operator decision 2026-10-12 (D77).
  The deploying StamPLC's IN5–IN8 read nothing, so GateLink reads four inputs. G-9, G-10,
  §3.2.5, R-3.5i, S-13 and the three IN5/IN6 entities in §7 are deferred to a hardware
  revision, not withdrawn. A keypad FIRE hold cannot be attributed meanwhile.

- **v0.18** — **R-3.5j drops the brownout leg**, by operator decision 2026-10-10. VIN
  comes from the WattCycle pack, whose BMS cuts off near 10 V, and GateLink ran at
  5.25 V, the bench supply's floor, without a reset (engineering log, 2026-10-07). A VIN
  low enough to brown the ESP32 out means the BMS and the battery have both failed, which
  no node-side failsafe can answer.

- **v0.17** — **R-4.4b drops the node's own current.** Measurement M12 found the
  INA226's shunt does not carry the node's supply, and the host's schematic puts it on the
  5 V output, which GateLink does not use. No other current sensor is planned. The INA226
  still gives the supply voltage. §8's entity table loses node current, and **V-11** now
  measures the bank's consumption through the BMS's overnight ΔSOC.

- **v0.16** — **R-6.1b and S-6 name `docs/gatelink/`** for `mppt-config.md` and
  `1050-config.md`, which they placed under `/docs/`. The Implementation Plan already uses
  the `docs/gatelink/` path for `1050-config.md`. Neither file is written yet. No
  requirement changes.

- **v0.15** — **Three radio requirements describe the rev 0.3 carrier**, which the operator
  adopted on 2026-10-01. R-4.3b allows the one RF-switch GPIO the Wio-SX1262 for XIAO
  needs, where it forbade any. R-4.3d keeps the ≤300 mV dropout limit only for a regulator
  fed from the host's 5 V rail, which rev 0.3 does not use. R-4.3f asks for a standoff or
  bracket at the carrier's far end instead of a DIN mount, by operator decision on
  2026-10-02. Decision Register v0.25 amends D26 and D27 to match (§3.14). This closes
  `doc-findings` findings 3, 4 and 5. §4.2's note no longer says the platform aligns
  GateLink with AquaLink, which is outside the LRAN fleet (System PRD v0.30 §3.5).

- **v0.14** — **R-4.3i calls the conducted transmit power `tx_power_dbm`**, the name
  Protocol Library Plan §4 declares at `0x0114`, where this document said
  `tx_conducted_dbm`. The table's name becomes a permanent Home Assistant `object_id`;
  this one had no other consumer. This closes `doc-findings` finding 2. The rest of
  R-4.3i is unchanged and not yet met: the table holds no `antenna_gain_dbi` row and no
  envelope row (operator, 2026-10-01). GateLink's own parameters are declared in
  `lib/lran-config/` and listed in [`gatelink-config.md`](./gatelink-config.md), which is
  generated from the table (task L4).

- **v0.13** — **Protocol specification v0.16 → v0.17.** R-3.3e takes **D73** and **D74**:
  a refused write-class `HEX_REQ` is answered at the step that refused it, and a `HEX_RSP`
  repeats its request's `seq`. The simnode's `ROLE_GATELINK` already answers both ways.
  D75 and D76 bind the bridge's topics, not this node.

- **v0.12** — **Protocol specification v0.15 → v0.16.** New **R-3.5f–R-3.5k** cover a
  reset, directed or not (spec §10.7): `REBOOT` acknowledged before the reset, a `BOOT`
  event carrying the reset cause (**D71**), `ctx_id` from true entropy, active alarms sent
  again at boot (**D72**), relays held off through a reset, and the radio reset at boot.
  The bridge no longer resyncs a command that may have run (**D70**), so R-3.5d's
  deduplication is no longer the only guard against a second pulse.

- **v0.11** — **Protocol specification v0.14 → v0.15.** R-5.3e takes two changes: a
  restore-defaults keeps the committed PHY group (**D60**), and each value's marking comes
  from the `OVERRIDE` bit (**D68**, closing W15). Spec §8.7 now says when GateLink sends
  `CONFIG_CHANGE` (**D69**, closing W16), which was GateLink M3's to decide.

- **v0.10** — **Protocol specification v0.13 → v0.14.** §5.3.1 gains D59's three points
  for GateLink: PHY changes arrive only as a fleet operation, a node without a usable
  microSD refuses them, and a revert is reported with `EVENT` `PHY_REVERTED` (spec §8.9,
  §12.4.2). Spec **W17** stays open until after GateLink deploys, by operator decision.

- **v0.9** — **Protocol specification v0.12 → v0.13.** **§5.3.1 no longer lists the PHY
  parameters as not runtime-configurable**: **D56** allows a change through spec §12.4's
  commit-and-revert. This fixes finding 1 of `doc-findings.md`, which the operator
  brought forward to this sweep on 2026-09-23. **New R-3.5e**: GateLink takes a new
  context on `ROLL_CONTEXT` and refuses one while a command is executing (spec §10.6,
  **D58**). What else reaches this node: the configuration payloads (§16.7, **D43–D49**),
  a readback that may span several `CONFIG_ACK` messages (§7.4.1, **D57**), and two open
  items that are GateLink's to answer, **W15** (`CONFIG_ACK` cannot say whether a value
  is a default or an override, which R-5.3e needs) and **W16** (when a node sends
  `CONFIG_CHANGE`, which R-3.5b's *configuration change* trigger needs). Finding 2, the
  transmit power's two names, stays deferred to the GateLink milestone.

- **v0.8** — **Protocol specification v0.11 → v0.12.** Two things reach this node.
  **`CONFIG` and `CONFIG_ACK` are single-frame in v1** (§11.4): §3.1's reassembly cap and
  the single-frame payload cap are both 196 B, so fragmenting them could never carry more
  — a configuration larger than one frame is **several messages**, with no atomicity
  across them, and the full-set readback this node's requirements imply must fit 21 result
  entries or be split. **A repeated `CONFIG` is answered from the dedup cache** (§7.4),
  which is also a correct readback because the ACK carries effective values. Decision
  Register **D37**, **D38**.

- **v0.7** — **Citation refresh; no requirement changed.** Protocol specification
  **v0.10 → v0.11**, which answers the check/record window this node's own design opens:
  GateLink receives in `lora_task` and pulses in `io_task`, so a bridge retry can arrive
  mid-pulse. Under v0.11 it is counted in `rx_dup_command` and not answered, and the
  high-water mark advances before dispatch, so it can never pulse the relay a second time
  (D34 amended 2026-09-11). Where the two gate calls run is design, and Impl Plan §5.2 v0.8
  carries it, with what the `COMMAND_ACK` waits for left open for **M3**. Nothing on the
  wire moved: `ver` stays at `2` and no vector regenerates.

- **v0.6** — **Citation refresh; no requirement changed.** Protocol specification
  **v0.9 → v0.10**, which fixes the PHY parameters **D1** had been deferring: 917.4 MHz,
  SF9, BW 125 kHz, CR 4/5, −4 dBm conducted with a 3.0 dBi antenna, under §15.249
  Envelope A. **This node is a consumer of all of it and decides none of it.** Two parts
  reach GateLink directly. **`backoff_max_ms` now defaults to 1500** rather than 500,
  because a maximum `PING` at SF9 runs 1107 ms — §12.3. And **the fade tail at the gate is
  what chose SF9**: the worst single SF7 probe in B1b reached 2.2 dB of margin at
  −119.0 dBm, measured within 6 in of where this node's antenna will sit. **R-4.3.1a's
  3.0 dBi antenna and the −4 dBm conducted ceiling are unchanged**, and Envelope B stays a
  fallback whose triggering would reopen **D28** in the same motion. Nothing on the wire
  moved: `ver` stays at `2` and no vector regenerates.

- **v0.5** — **The enclosure stack is confirmed and recorded as requirements.** New
  **§4.3.1** documents the arrangement — a plastic GateLink enclosure inside the steel
  gate-controller enclosure, which also holds the pack and BMS 6–8 in away, with the LoRa
  antenna outside the steel via two bulkheads and a jumper — and states what would falsify
  the analyses resting on it, with **M23** as the tracked check. **R-4.3.1a–e** fix the
  antenna at a nominally 3.0 dBi 19 cm stick, require the steel enclosure to stay
  conductive and closed, note explicitly that the *plastic* inner enclosure carries no RF
  analysis and may be changed freely, require shielded internal assemblies because the LoRa
  feedline is the one radiator inside the cavity with the BLE receiver, and split the
  feedline-loss assumption between compliance and link budget. **R-4.3h** requires strict
  LoRa/BLE mutual exclusion — the Bridge PRD §4.4 records why the bridge deliberately does
  not — and **R-4.3i** requires TX power as two runtime parameters with a firmware EIRP
  clamp and a runtime envelope. **V-7** is rewritten for M23's multi-position sampling: both
  ends share one reverberant cavity, so the risk is a standing-wave null rather than
  attenuation and a single reading cannot tell them apart. The BMS-RSSI diagnostic entity
  is made explicitly required. Binding protocol advanced to **v0.9**.

- **v0.4** — Citation refresh only. Protocol specification **v0.7 → v0.8**, which closes **W9** (the full-size and fragmented `PING` bench runs both passed over RF on 2026-09-05) and changes **no frame layout, header field, authentication scope or schema length**; no vector regenerates. **This node is a consumer of both halves.** §11.5 named `CONFIG_ACK` crossing the single-frame boundary on GateLink as the reason W9 mattered now rather than hypothetically; that path has now run over the air. The requirement is unchanged. Note also that §11.2's late-fragment rule remains untested at range — W9 saw no late fragments, but at 1 m of bench, which is not evidence about the 500 ft path this node sits at the end of.
- **v0.3** — Citation refresh only. Protocol specification **v0.6 → v0.7**, which captures **D34** (Protocol Spec W12: §9.4 steps 4–5 become `CommandGate` in `/lib/lran-protocol/`, dispatch stays in the application) and changes **no frame layout, header field, authentication scope or schema length**. **This node is a consumer**: GateLink accepts `COMMAND`, so `CommandGate` binds it at **M3**. The requirement it implements — a retried command must not pulse the relay twice — is unchanged and was already stated.
- **v0.2** — Housekeeping revision; **no requirement changed**. Binding protocol
  citation moves **v0.2 → v0.6**. Reconciled first: this document names schema IDs
  (`0x10`, `0x11`, `0x12`, `0xF0`) and nothing else about the wire, and none of those
  IDs changed across v0.3–v0.6, so **nothing was found to conflict**. Cross-document
  links repaired for the `docs/` reorganization.
- **v0.1** — Initial release. Extracted from `lran-prd-v0_8` §1.4, the gate-specific
  parts of §2, §4.2, §4.5–4.7, §5, §7.2–7.4, §8.1/§8.3/§8.4, §11 and §14. **Restated as
  requirements throughout**: v0.8 interleaved requirements with wiring detail, part
  numbers, pin budgets and bench procedure, which is what made it hard to review as a
  specification. Everything implementation-level moved to
  [`LRAN-GateLink_Node-Implementation-Plan`](./LRAN-GateLink_Node-Implementation-Plan.md);
  bench findings and current measurements moved there as integration observations; the
  load inventory and monitoring plan moved there, with §6 keeping the source, the
  findings and the low-temperature requirements. All frame, enumeration and topic detail
  removed in favour of references to
  [`LRAN-Protocol-Specification`](../shared/LRAN-Protocol-Specification.md) v0.2. Decision
  statuses removed in favour of references to
  [`LRAN-Decision-Register`](../shared/LRAN-Decision-Register.md). BusT4 material moved to
  [`LRAN-Research-Archive`](../archive/LRAN-Research-Archive.md). **Added:** numbered requirement
  identifiers (R-*, G-*, S-*, V-*) so implementation and test artifacts can cite them;
  §9 restructured from a procedure into twelve verification requirements plus the staged
  and bench-reachable constraints. **No design change.**

# LRAN Home Assistant Integration Implementation Plan

**Document:** `LRAN-HA-Integration-Implementation-Plan`
**Version:** 0.32
**Artifact:** `/ha/packages/`, `/ha/dashboards/` and the check that ties them to discovery
**Binding specification:** [`LRAN-Protocol-Specification`](./LRAN-Protocol-Specification.md) **v0.19**
**Requirements:** [System PRD](../LRAN-System-PRD.md) §6.2 and §10, [GateLink PRD](../gatelink/LRAN-GateLink_Node-PRD.md) §3.2 and §7, [Bridge PRD](../bridge/LRAN-Bridge_Node-PRD.md)
**Status:** **Draft.** Operator choices taken 2026-10-25; H0, H1 and H2 done 2026-10-25; H3 done 2026-10-26; H4 partly done 2026-10-26; H5 done 2026-10-27; H4b done 2026-10-28; H9, H6 and H7 done 2026-10-28; bridge tasks F1–F4 built 2026-10-28; Fluvy chosen and H11 done 2026-10-30; H12 built 2026-11-01; LRAN Configuration's views and the additional recipients built 2026-11-01; tier 5 parked 2026-11-02; H10 steps 2 to 5 done on production 2026-11-02; scheduled gate events built, tested and reviewed on the sandbox 2026-11-21, and ported to production 2026-11-21; the first open issues built 2026-12-05 (`LRAN-Open-Issues`, OI-1 to OI-7)
**Last updated:** 2026-12-26
**Handoff and log:** [`docs/ha/HANDOFF.md`](../ha/HANDOFF.md), [`docs/ha/engineering-log.md`](../ha/engineering-log.md)

> **Everything HA-side lives in this repository and reaches an install as files.** While the
> operator is production's only user, a change goes straight to production (§12.1). The
> dashboards, helpers, scripts and automations live in this repository as YAML, so the
> production install is a copy and a reload, not a rebuild by hand. The bridge's discovery
> configs are the other half, and they are already generated from the firmware (`ha/README.md`).

---

## Table of contents

1. [Scope](#1-scope)
2. [Operator choices, 2026-10-25](#2-operator-choices-2026-10-25)
3. [Rules this plan inherits](#3-rules-this-plan-inherits)
4. [What the sandbox shows today](#4-what-the-sandbox-shows-today)
5. [Bridge-side work the dashboards need](#5-bridge-side-work-the-dashboards-need)
6. [Repository layout and installation](#6-repository-layout-and-installation)
7. [Shared plumbing](#7-shared-plumbing)
8. [Dashboards](#8-dashboards)
9. [Automations](#9-automations)
10. [History and the recorder](#10-history-and-the-recorder)
11. [Tasks](#11-tasks)
12. [Porting to production](#12-porting-to-production)
13. [Open questions](#13-open-questions)
14. [Changelog](#14-changelog)

---

## 1. Scope

This plan covers what Home Assistant does with the entities and events the bridge already
publishes: dashboards, helpers, notification routing and automations. It covers GateLink
and the bridge. WellLink gets the same treatment when its PRD defines entities; until then
its entities appear only on the Network view (§8.2).

The plan does not change any MQTT topic or payload. The specification owns those (spec
§16). Where a dashboard needs an entity the bridge does not publish, §5 lists it as bridge
work under the requirement that already asks for it.

GateLink Impl Plan **GL8** verifies the integration on the production broker. The tasks
here come before GL8, so that GL8 verifies the finished dashboards and automations
together with the entities. The bridge handoff asked for this plan before GL8.

## 2. Operator choices, 2026-10-25

| Question | Choice |
|---|---|
| Dashboard layout | **Four dashboards** (operator, 2026-11-01). *Gate* and *Vehicles* are for everyone. *LRAN Status* and *LRAN Configuration* are admin only (§8). Until then there were *Gate*, *LRAN* and an admin-only *LRAN maintenance*. *Gate Schedule*, for everyone, was added 2026-11-21 (§8.5) |
| Card set | ~~**Core cards only.** Nothing to install on production, and no HACS dependency to keep current~~ **Superseded 2026-10-30:** the operator chose Fluvy (`acosta290/fluvy`) for production, theme and cards, for one look across HA. The LRAN dashboards use Fluvy's cards wherever Fluvy has one (task H11) |
| Fluvy version | **Pinned at v1.11.3**, the latest release on 2026-10-30. Three releases came out on 2026-10-28, so an update is taken deliberately, once the sandbox has run it |
| Fluvy scope | **Everywhere.** Fluvy's *Scope* setting restyles the sidebar and HA's own pages as well as the dashboards, on the sandbox as on production |
| Dashboard source | **YAML-mode files in the repository, unchanged** (§6). Fluvy's card editors cannot save to a YAML dashboard, so its cards are written from its documentation |
| Gate command confirmation | **Not required** (operator, 2026-10-30). The Gate dashboard's three actions send with no confirmation dialog (§8.1). The gate's own controls have never asked for one |
| Gate control entity | **Fix it in the bridge.** Discovery publishes the D8 `cover` and hold `switch` (§5, task F1). F1 was built 2026-10-28, and the dashboards use the cover and the switch in place of the four command buttons |
| Gate scheduling | **The Scheduler component** (`nielsfaber`, HACS) keeps the list, the times and the repeats, an LRAN script holds the gate rules (operator, 2026-11-21; §9.6), and an LRAN card edits the events (operator's review, 2026-11-21; §8.5). The Scheduler card was set aside at that review, because it cannot be made simple enough. HA's Local Calendar was set aside because its services cannot create a repeating event or act on one chosen event. Helper slots built here were set aside as reinventing a maintained component |
| Automation tiers | **All five:** alerts, health, reminders, reports, convenience (§9). Tier 5 is parked, and production does not need it (§9.5) |
| Notification channels | **Companion-app push now; SMTP email later, behind a switch.** Email is built and tested, then held off by `input_boolean.lran_email_enabled` until the operator turns it on. **No SMS:** push replaces it |
| Units | **The bridge keeps publishing mV and mA**, GateLink's native units on the wire. LRAN Status shows pack voltage in V through HA-side conversion (§7.4), and mV and mA otherwise |

These choices are about the HA layer, not about the protocol or the architecture, so the
Decision Register does not carry them.

## 3. Rules this plan inherits

Each rule below is already a requirement. The plumbing in §7 exists to satisfy them once,
so no automation has to remember them.

| Rule | Source | How this plan meets it |
|---|---|---|
| Automations trigger on `lran/<node>/event/<name>`, never on a retained `binary_sensor` | System PRD §6.2; spec §16.3; R-3.2.4d | Every alert in §9 has an MQTT trigger. The binary sensors appear on dashboards only |
| Ignore `synthetic: true` | `ha/README.md`; BF-27; R-5.2d | The shared event filter in §7.2 drops it. `is not sameas true`, so a payload missing the key still alerts |
| Deduplicate a retransmitted event | Spec §16.3, keyed on §7.3's `(ctx_id, event_id)`; a bridge event keys on `(boot, event_id)` (D67) | The shared filter in §7.2 |
| Held-open and FIRE fire exactly once, with no replay on HA restart or discovery refresh | GateLink PRD **V-5** | Event triggers do not replay. The filter covers retransmission. A follow-up (`follow_up: true`) replaces the first push and sends no second email (§7.3) |
| FIRE is routed separately | Spec §8.9; R-3.2.5a | FIRE has its own automation and the critical notification channel (§9.1) |
| LRAN is never a safety authority. The held-open alert notifies; it does not close the gate | System PRD §10.1; GateLink PRD **S-8** | No automation opens or closes the gate by itself. Reminders send a plain push that opens the Gate dashboard, and a person presses Close there (§9.3). No push carries an action |
| No `reboot` button | `ha/README.md`; spec §8.1 | The Maintenance view does not add one through a script either |
| A stale value is unavailable, not the last good value | System PRD §6.2; spec §16.4 | Cards show `unavailable` as it is. No template substitutes a cached value |

## 4. What the sandbox shows today

The sandbox HA ran **2026.10.3** at the survey and **2026.10.4** at H1, so the YAML here
targets that release's automation syntax (`triggers`, `conditions`, `actions`). The bridge (`lora_bridge_*`) and GateLink
(`gatelink_*`) are live. The entity IDs below come from the sandbox registry on 2026-10-25.

| Area | Entities |
|---|---|
| Gate | `sensor.gatelink_gate`, `sensor.gatelink_hold_source`, `sensor.gatelink_movement_cause`, `sensor.gatelink_last_direction`, `sensor.gatelink_last_vehicle`, `binary_sensor.gatelink_held_open`, `binary_sensor.gatelink_vehicle_while_held_open`, `binary_sensor.gatelink_safety_loop`, `binary_sensor.gatelink_exit_wand`, `binary_sensor.gatelink_fire_input`, `binary_sensor.gatelink_alarm_input`, `binary_sensor.gatelink_hard_shutdown_latch`; buttons `open`, `close`, `hold_open`, `release_hold` |
| Battery | `sensor.gatelink_battery` (SOC), `pack_voltage`, `pack_current`, `cell_1_voltage` … `cell_4_voltage`, `battery_cycles`, `charge_drawn_since_charging`, `bms_reading_age`, `bms_link_rssi`; `binary_sensor.gatelink_battery_protection`, `charging_inhibited`, `charging_inhibited_bms` |
| Solar | `pv_power`, `pv_voltage`, `solar_yield_today`, `solar_yield_total`, `mppt_charge_state`, `mppt_error`, `battery_voltage_mppt`, `battery_current_mppt`, `load_current`, `binary_sensor.gatelink_load_output` (§5, F5), and the MPPT configuration readback sensors |
| Environment | `enclosure_temperature`, `mppt_temperature`, `node_supply_voltage` |
| Link | `rssi`, `snr`, `missed_polls`, `last_seen`, `protocol_version`, the PHY settings; bridge `frames_received`, `frames_transmitted`, `frames_discarded`, firmware version, commit and OTA slot |
| Configuration | 55 `number` entities across the bridge, GateLink and WellLink; `switch.gatelink_deployed`, `buzzer_enable`, `mppt_write_enable`, `relay_dry_run`, `switch.lora_bridge_simnode_diag_enable`; `binary_sensor.gatelink_configuration_persisted` |

Three things in the sandbox need attention before a dashboard is built on it:

- **The registry holds `simnode_0` to `simnode_3` from bench sessions,** with 44
  unavailable entities. They are a sandbox artifact. Task H0 removes them, so that
  dashboards are not built on a registry that production will not have. **Done
  2026-10-25:** the registry held 48 entities on four devices. Deleting them from the
  registry alone was not enough, because the broker still held their 48 retained
  `homeassistant/+/lran_simnode*/config` configs and would have recreated them at the next
  restart. Clearing those configs removed the devices. The bridge's own
  `switch.lora_bridge_simnode_diag_enable` stays. Turning it on with a simnode running
  brings the devices back, because spec §16.6 keeps bench entities by design.
- **Voltages and currents are published in mV and mA,** and they stay that way (§2). Only
  the Gate dashboard converts them (§7.4).
- **The production entity IDs are a premise, not a fact.** They follow from the device
  names and entity names in discovery, and production will match only if nothing in its
  registry already claims one. Task H9's check is what would show they differ.

## 5. Bridge-side work the dashboards need

These gaps lay between GateLink PRD §7 and what discovery published. They were bridge
tasks under existing requirements, recorded here because the dashboards are where they
showed. **All four were built 2026-10-28** (bridge engineering log, same date), with the
operator's decisions of that day. The table keeps each gap as it stood, and its last
column says what closed it.

| ID | Gap | Requirement | Effect on this plan until it lands, and what landed |
|---|---|---|---|
| **F1** | No `cover` (`device_class: gate`) and no "Hold gate open" `switch`. Discovery publishes four buttons instead | **D8**; GateLink PRD §7.1 | The Gate dashboard uses buttons and the text gate state. Voice control (§9.5) waits for F1. **Done:** `cover.gatelink_gate` on `cmd/gate/set` and `switch.gatelink_hold_gate_open` on `cmd/hold/set`. The cover's state carries the direction the bridge infers (spec §8.3). The four buttons are gone from discovery; their topics are still parsed |
| **F2** | Missing §7.2 entities: auto-close pending, held open by keypad, SOC source, pack temperatures, uptime, close-immediately switch, restore-defaults button, BMS polling switch | GateLink PRD §7.2; R-4.5b asks for all three temperature sources, and the pack's is absent | Power and Maintenance views leave a placeholder row for each. **Done**, except the close-immediately switch, which GateLink PRD v0.26 drops: the cover always closes at once. The BMS polling switch sends `SET_BMS_POLLING` and reads `node_flags` bit 3, by operator decision; no configuration row was added |
| **F3** | No HA `event` entities for FIRE and vehicle-while-held-open | GateLink PRD §7.2 lists both as `event`, non-retained | None for automations, which subscribe to the MQTT topics directly. Without F3, the logbook shows these events only through the Events view's automation-written entries (§8.2). **Done:** `event.gatelink_fire_asserted` and `event.gatelink_vehicle_while_held_open` |
| **F4** | No entity for yesterday's solar yield. The bridge publishes `yield_yesterday_kwh` in `solar/state`, and discovery skips it | GateLink PRD §7.2 | `reports.yaml` defines `sensor.lran_gatelink_solar_yield_yesterday` as an MQTT sensor, with discovery's availability, for the morning report (§9.4). It goes when F4 lands. **Done:** `sensor.gatelink_solar_yield_yesterday`, which the morning report now reads; the stand-in is removed |

**F5 came later, from the same kind of gap.** The bridge publishes `load_on` in
`solar/state` (spec §7.2.6, bit 0), and discovery skipped it. The charger's load output
powers the gate pier lights, and `load_current` cannot show the output on while nothing
draws from it. `binary_sensor.gatelink_load_output` closes it. Built 2026-11-01. It reaches
an install at that bridge's next flash.

**F1 removed the gate's four buttons.** Once the cover existed, the buttons duplicated it,
and the PRD has no requirement for them. Request status and Request configuration stay.

## 6. Repository layout and installation

```
ha/
  discovery/            generated, unchanged (ha/README.md)
  automations/          the existing example, kept as the minimal reference
  packages/lran/        hand-written; one package per concern
    core.yaml           helpers, event filter, notification script (§7)
    templates.yaml      derived sensors (§7.4)
    alerts.yaml         tiers 1 and 2 (§9.1, §9.2), and one level selector per alert
    messages.yml        the text of every push, email and logbook entry (§7.5)
    reminders.yaml      tier 3 (§9.3)
    reports.yaml        tier 4 (§9.4)
    schedule.yaml       scheduled gate events (§9.6)
    site.yaml.example   the per-install values: push and email scripts, recorder
  dashboards/
    gate.yaml           MC Gate: tabs Gate (§8.1), Gate Schedule (§8.5), Vehicles (§8.4)
    lran.yaml           LRAN Status: Power, Temperature, Network, Events, admin only (§8.2)
    lran-maintenance.yaml  LRAN Configuration, admin only (§8.2)
  www/
    press-flash.js      the Gate tiles' press feedback (§8.3)
    gate-schedule-card.js  Gate Schedule's list and dialog (§8.5)
tools/ha/
  check_entities.py     every entity ID the YAML names exists in a live HA (H9)
```

**Packages, so production gets the whole set in one include.** An install's
`configuration.yaml` gains two blocks. **Production already had `packages: !include_dir_named
packages`**, which also reads `packages/lran/`, so production took only the `lovelace:` block. A
second `homeassistant:` key there would be a duplicate:

```yaml
homeassistant:
  packages: !include_dir_named packages/lran

lovelace:
  dashboards:
    lran-gate:
      mode: yaml
      filename: dashboards/lran/gate.yaml
      title: MC Gate   # tabs: Gate, Gate Schedule, Vehicles (2026-12-04)
      icon: mdi:gate
      show_in_sidebar: true
    lran-detail:
      mode: yaml
      filename: dashboards/lran/lran.yaml
      title: MC LRAN Status
      icon: mdi:radio-tower
      show_in_sidebar: true
      require_admin: true
    lran-maintenance:
      mode: yaml
      filename: dashboards/lran/lran-maintenance.yaml
      title: MC LRAN Configuration
      icon: mdi:tune-variant
      show_in_sidebar: true
      require_admin: true
```

**YAML-mode dashboards, so the repository is the source.** A dashboard edited in the UI on
production would drift from the repository and be lost at the next copy. The cost is that
the dashboard cannot be edited in the UI. To try a change, edit the file in the repository,
copy it to the install §12.1 names, and reload.

**`site.yaml` is the only file that differs between installs.** It defines three scripts,
`script.lran_site_push`, `script.lran_site_email` and `script.lran_site_email_to`, which call
that install's notify services, and it holds the SMTP account and the recorder settings (§10).
It is not committed, because it names the operator's phone. `site.yaml.example` documents
every key. Thresholds are helpers (§7.1), so they need no entry here.

## 7. Shared plumbing

### 7.1 Helpers

| Helper | Purpose | Default |
|---|---|---|
| `input_boolean.lran_email_enabled` | Gates every email | **off** |
| `input_boolean.lran_alerts_muted` | Mutes tiers 2 to 4 for bench work. **Never mutes FIRE or vehicle-while-held-open** | off |
| `input_text.lran_recent_events` | The last eight event keys, for deduplication (§7.2) | empty |
| `input_text.lran_additional_devices`, `input_text.lran_additional_emails` | Who else gets an alert or reminder whose switch is on, each a comma-separated list (§7.3) | empty |
| `input_boolean.lran_additional_<alert>` | One per alert and reminder: on sends it to those lists too (§7.3). In `alerts.yaml` and `reminders.yaml`, beside the selectors | off |
| `input_number.lran_soc_warn_pct` | Low-SOC warning | 40 |
| `input_number.lran_soc_alarm_pct` | Low-SOC alarm | 25 |
| `input_number.lran_enclosure_temp_warn_c` | Enclosure over-temperature | 40, the host's rated maximum (R-4.5a) |
| `input_number.lran_cell_spread_warn_mv` | Cell imbalance | 50 |
| `input_number.lran_offline_warn_min` | Node offline before alerting | 10 |
| `input_number.lran_held_open_reminder_h` | Held-open reminder | 4 |
| `input_number.lran_pack_capacity_ah` | The pack's capacity, for the autonomy estimate (§7.4) | 100, R-6.1a |
| `input_boolean.lran_defaults_seeded` | Set once the defaults above are applied | off |
| `input_select.lran_alert_<alert>` | One per alert: `Off`, `Low`, `Normal`, `High` or `Critical` (§7.5). In `alerts.yaml`, beside the automations | the alert's `level` in `messages.yml` |
| `input_boolean.lran_alert_levels_seeded` | Set once the alert levels are applied, by `lran_0_seed_alert_levels` | off |
| `input_text.lran_gatelink_boot_times` | GateLink's boot times in the last hour, for `lran_2_node_boot`'s count (§9.2). In `alerts.yaml` | empty |
| `input_text.lran_gatelink_offline_since` | When the GateLink outage that alerted began, epoch seconds, for the return push (§9.1). Cleared by that push. In `alerts.yaml` | empty |
| `input_number.lran_safety_trips_warn` | SAFETY false trips within an hour before alerting (§9.2). In `alerts.yaml` | 3 |
| `input_text.lran_safety_trip_pending`, `input_text.lran_safety_trip_times`, `input_boolean.lran_safety_trips_alerted` | The detection waiting for its follow-up, the false trips of the last three hours, and whether this run has alerted, for `lran_2_safety_false_trips` (§9.2). In `alerts.yaml` | empty, empty, off |
| `input_boolean.lran_safety_trips_seeded` | Set once `lran_0_seed_safety_trips` has applied that alert's level and count | off |
| `counter.lran_gatelink_traversals_today` | Confirmed gate crossings, reset at midnight (§9.4) | 0 |
| `input_text.lran_report_alerts`, `counter.lran_report_alert_count` | Each alert title since the last morning report, listed once, and the number of alerts, repeats included (§9.4). Cleared by that report | empty, 0 |

**Every threshold is a starting value, not a measured one.** The SOC thresholds, the cell
spread and the offline delay should be revisited after a month of production history.
They are helpers so that tuning them needs no file change.

**The defaults are applied once, by automation `lran_0_seed_defaults`, not by `initial:`.**
HA applies `initial` at every start, which would undo a value tuned in the UI. The
automation runs at start while `lran_defaults_seeded` is off, and then turns it on. To
reapply the defaults, turn it off and restart.

**`lran_enclosure_temp_warn_c` is in °C, and HA shows temperatures in the install's unit
system.** The sandbox shows °F. The H5 automation that compares the two converts by the
sensor's unit.

### 7.2 The event filter

Every automation on an event topic first calls `script.lran_event_admit`, written once in
`core.yaml`, and goes on only if its response says `admit`:

1. Drop the event if `synthetic is sameas true`.
2. Form its key: `<node>:<ctx_id>:<event_id>` for a node's event, or
   `bridge:<boot>:<event_id>` for the bridge's (D67), then `:f` for a follow-up or `:e`
   otherwise.
3. Drop it if the key is in `input_text.lran_recent_events`. Otherwise, prepend the key and
   keep the last eight.

The response also carries `tag`, the key without its follow-up suffix, which §7.3 uses as
the push tag.

**The key carries the follow-up bit.** A follow-up reuses its first edge's `event_id`
(spec §7.3), so a key of `ctx_id:event_id` alone, as v0.1 of this plan had it, drops every
follow-up as a repeat. That is the defect spec v0.15 corrected in the bridge (BF-25).

**A script, not a template condition**, because the filter has to record the key it
admits, and a condition cannot write. The script runs `queued`, so two triggers carrying
the same event are checked one after the other.

**An event with no usable key is admitted and not recorded**, for example a bridge event
whose `boot` is null. A repeat of it can alert twice, which is better than withholding an
alert the filter cannot place.

**Eight keys, because a retransmission arrives within seconds.** The filter only has to
remember the recent past. A key from a new `ctx_id` after a reboot cannot collide with an
old one. The list holds fewer than eight only when the keys are long enough to overrun
`input_text`'s 255 characters. Seven keys with full-width `uint32` fields fit.

### 7.3 The notification script

`script.lran_notify` takes `alert`, `fields`, `tag`, and optional `msg`, `follow_up`,
`push_only` and `url`. `alert` names the alert's selector and its `messages.yml` entry;
`msg` names a different entry, for a follow-up such as GateLink's return; `fields` carries
the event's raw values for the entry's placeholders (§7.5). `url` is a dashboard path that
tapping the push opens, sent as iOS's `url` and Android's `clickAction`. A caller with no alert passes
`severity` (`critical`, `high`, `normal`, `low`), `title` and `message` instead.
Automations call it and never call a notify service directly. It calls `site.yaml`'s `lran_site_push` and
`lran_site_email` (§6), so the channels change in one place. Every alert writes a logbook entry, logged against `script.lran_notify` so the Events
view's logbook card, which lists entities, can show it (§8.2). **An alert held back by
`lran_alerts_muted` is still logged**, marked `(alerts muted, not pushed)`, as an `Off`
one is. S-14 asks for every enclosure excursion to be recorded, and muting is for the
phone, not the record. Before v0.7 a muted alert left no entry. **Every alert but the two
reports is also noted for the morning report** (§9.4), an `Off` or muted one included, through
`script.lran_report_note`. That script is `queued`, because `lran_notify` runs in parallel and
two alerts at once would each overwrite the other's note.

| Severity | Push | Email | Muted by `lran_alerts_muted` |
|---|---|---|---|
| `critical` | Critical alert: sounds through Do Not Disturb (iOS `critical: 1`; Android `channel: alarm_stream`) | Yes, if enabled | **No** |
| `high` | Time-sensitive push | Yes, if enabled | **No** |
| `normal` | Ordinary push | No | Yes, and logged as muted |
| `low` | None; logbook entry only | No | Yes, and logged as muted |
| `off` | None. The logbook entry is marked `(alert off, not pushed)` | No | — |

**An alert's severity is its selector's level**, `Off`, `Low`, `Normal`, `High` or `Critical`,
which the operator sets on the Maintenance dashboard (§7.5). `severity` applies only to a
caller with no selector. **FIRE and the held-open vehicle are never muted**, whatever
their level, so plan §7.1's promise does not depend on the selector.

**`tag` makes a follow-up replace the first alert.** R-3.2.4b sends a follow-up that
refines the same event with the traversal direction. The script uses the filter's `tag`
(§7.2) as the push tag, so the phone shows one notification, updated, rather than two.
Email goes out on the first event only, because an email cannot be replaced.
`push_only` sends no email either, for an alert about a failure the email path may share.

**Alerts and reminders can reach more people than the admin; health and reports cannot**
(operator, 2026-11-01). `lran_site_push` and `lran_site_email` are the admin's. Each of the
nine alerts and reminders in tier 1 and tier 3, the two vehicle messages and the scheduled gate
event's *ran* and *failed* (§9.6) has a switch,
`input_boolean.lran_additional_<alert>`. With it on, the script also sends that message to
`input_text.lran_additional_devices` and `input_text.lran_additional_emails`. The admin edits
the switches and the lists on LRAN Configuration's Recipients view. There is one pair of
lists, so a switch sends to everyone on them. The table above governs them as it does the
admin: level, mute, the email switch, `follow_up` and `push_only` all apply.
`sensor.lran_additional_recipients` resolves each entry (`LRAN-Open-Issues`, OI-5). A device is
its notify action, `mobile_app_sams_phone`, or the Companion app's device name, which gains the
`mobile_app_` prefix. An email is an SMTP recipient entity, by its ID, its name or the last words of
its name, so `Sam` finds *MC HA Email Sam*. An address matches nothing, because the entity does not
expose it. Each recipient gets its own email. The Recipients view names any email entry that
matches no notify entity. A message with
no switch reaches the admin only. `tools/checks/ha_messages.py` fails on a switch whose alert has
no selector.

**Each additional send runs apart from the script**, through `script.turn_on`, on
`script.lran_additional_push` or `lran_site_email_to`. A notify action HA cannot find ends the
script that called it, and `continue_on_error` does not catch that, so a mistyped device would
otherwise cost the admin the email. It fails its own run instead, and HA's log names the
action. Nothing on the dashboard reports a mistyped device.

**Email goes through the SMTP integration's recipient entities, not typed addresses**
(operator, 2026-11-02). Since HA 2026.7 SMTP is set up in the UI, and each address is a recipient
with its own notify entity, which `notify.send_message` targets. The older `notify.<name>` action
accepts a typed address, but HA 2026.10.4's source raises a repair on each send and marks it as
breaking in 2027.3. With no target it mails every recipient, so `lran_site_email` must name the
admin's entity, or health alerts and reports reach everyone on the integration. Adding a person
takes two steps: **Add recipient** on the integration, then the new entity in the list.

**At H1 the sandbox's `site.yaml` pushes to the Mac only** (`notify.mobile_app_jbook16_m5`),
and its email script writes a persistent notification, because the sandbox has no SMTP
account. The phone has joined the sandbox's companion app since the survey, as
`notify.mobile_app_jliphone16`. Critical alerts have to be
checked on that phone before the FIRE route counts as verified (task H4), and real SMTP
before email is turned on (§12).

### 7.4 Derived sensors

Template sensors in `templates.yaml`. Each derived sensor reads `unavailable` when an input
is unavailable, as System PRD §6.2 requires.

| Sensor | Formula |
|---|---|
| `sensor.lran_gatelink_cell_spread` | max − min of the four cell voltages, mV |
| `sensor.lran_gatelink_net_power` | Pack voltage × pack current, W. Positive while the pack charges |
| `sensor.lran_gatelink_draw_current` | MPPT battery current − pack current, mA, clamped at 0: what everything on the battery bus draws |
| `sensor.lran_gatelink_draw` | The `integration` integration over the draw current, mAh, cumulative |
| `sensor.lran_gatelink_draw_7d` | The `statistics` integration's `change` in the draw over 7 days |
| `sensor.lran_gatelink_autonomy_days` | SOC × `lran_pack_capacity_ah`, over the mean daily draw across the days the 7-day window covers. Unavailable until it covers a day. **An estimate**, labelled as one on the card |
| `sensor.lran_gatelink_link_quality` | `poor` at 3 or more missed polls or SNR below −10 dB; `marginal` at 1 or more or below −5 dB; otherwise `good`. For the Gate dashboard's link line |
| `sensor.lran_gatelink_enclosure_temp_max_24h`, `_min_24h` | The `statistics` integration over 24 h |
| `sensor.lran_gatelink_traversals` | The traversal counter's value, with `state_class: total_increasing`, so the Events view's 30 d chart has statistics to read (§8.2). The midnight reset reads as a new cycle |
| `sensor.lran_gatelink_gate_status` | The Gate dashboard's words for the gate: *Closed*, *Opening*, *Closing*, *Open and holding*, *Open and auto close pending*, *Fault* or *Status unknown*. The cover gives the direction, and `sensor.gatelink_gate` tells the two open states apart |
| `sensor.lran_gatelink_crossing_log` | Today's gate crossings, newest first, in its `entries` attribute (§8.4). The state is the number of entries. Trigger-based, so it keeps them across a restart |
| `sensor.lran_gatelink_lowest_pack_temperature` | The `min_max` integration over the four BMS temperatures: GateLink's reference for inhibiting charge (R-6.4a) |
| `binary_sensor.lran_gatelink_{safety_loop,exit_wand,fire_input,alarm_input}` | The raw IN3 to IN6 entity, but `unavailable` while `number.gatelink_input_mask` names the input. A masked input reads 0 in `input_bits`, and `node_flags` bit 7 stays unset, so the raw entity says clear about an input nothing measured (GateLink PRD R-3.5l, D90). With the mask unknown, it follows the raw entity. The *Gate inputs* card reads these (§8.2) |
| `sensor.lran_gatelink_inputs_not_sensed` | The inputs `input_mask` names, as `IN3, IN4, IN5, IN6`, or `No input`. Unavailable while the mask is unknown |
| `sensor.lran_gatelink_mppt_{bulk,absorption,float,off}_7d` | The `history_stats` integration: hours in that MPPT charge state over 7 days, for the weekly report (§9.4). In `reports.yaml` |

**Net power and the draw read the pack, not the MPPT's load output.** v0.1 had net power
as PV power − pack voltage × load current. The gate controller and GateLink hang on the
battery bus, and the MPPT's load output reads 0, so that formula would have reported the
whole PV power as surplus. The MPPT's battery current and the pack's are both positive
into the battery (spec §7.2.2, §7.2.3). The two readings are not simultaneous, so a draw
sample can dip below zero, and it is clamped.

**Link quality's thresholds are starting values**, as §7.1's are. SF9 demodulates down to
about −12.5 dB SNR, so −5 dB leaves 7.5 dB of margin and −10 dB leaves 2.5. RSSI is not
part of the rule: SNR is the margin that matters on this link, and RSSI is on the Network
view.

**LRAN Status shows V through rescaling template sensors**,
`sensor.lran_gatelink_pack_voltage_v` and `sensor.lran_gatelink_pv_voltage_v`. Each is the
raw mV value ÷ 1000, rounded to two decimals. They carry no device class. With `voltage`, HA suggests a display precision of
0 and shows 13.31 V as 13 V, and the template schema rejects
`suggested_display_precision`. They are excluded from the recorder (§10), so they add no history rows. Graphs read
the raw sensors. A per-entity display-unit override in HA's registry would do the same, but
a YAML copy does not carry it to production.

### 7.5 Alert levels and the message catalog

**The operator chose on 2026-10-26 to set each alert's delivery from the dashboard and to
keep every alert's wording in one file**, so that changing either needs no reading of
automation YAML.

**Each alert has a level selector**, `input_select.lran_alert_<alert>`, with the options
`Off`, `Low`, `Normal`, `High` and `Critical` (§7.3's table). `Low`, added in v0.7 for
H5's boot alert, logs and sends nothing. `Off` sends no push and no email, and the logbook
still records the event, marked as not pushed: an alert switched off is hidden from the
phone, not from the record. The selectors sit on the Maintenance
dashboard's *Alerts* card, under a warning that names any alert set to `Off`.

**`ha/packages/lran/messages.yml` holds the text.** Each entry is the alert's name, with
a `title`, a `message` and a default `level`. `{name}` in the text is replaced with the
field of that name the automation passes. A map under a field's name translates its raw
value into words, with `missing` for an empty value and `other` for an unlisted one.
`lran_notify` reads the file with `!include`, so an edit takes effect at a script reload.
The extension is `.yml` because HA loads every `*.yaml` in the directory as a package.

**An alert with two levels is two alerts**, because a selector holds one level: SOC low
and SOC alarm, and a boot and a boot loop (§9.2). The SOC pair shares a push tag, so the
alarm replaces the warning on the phone. Each boot keeps its own push, and the boot loop's
replaces itself at each further boot.

**The default levels are seeded once**, by `lran_0_seed_alert_levels`, with a flag of its
own, so an install seeded before the selectors existed still gets them. The card's
*Restore default levels* runs `script.lran_alert_levels_default`, which reads the levels
from `messages.yml`.

**A selector added after that seed starts at `Off`**, its first option, because the flag
is already on. The *Alerts* card's warning names it, so the gap shows. Set it on the card,
or run *Restore default levels*, which also resets every other alert. H5's nine selectors
were set that way on the sandbox, whose levels were all at their defaults.

**A missing entry does not withhold an alert.** `lran_notify` sends under the bare name,
and an alert with no selector falls back to the caller's severity. Because that fallback
is silent, `tools/checks/ha_messages.py`, in the checks job, fails on an alert with no
entry, an entry with a level and no selector, and a placeholder its automation does not
pass.

## 8. Dashboards

The dashboards use Fluvy's cards wherever Fluvy has one (§2, task H11), and HA's own
cards elsewhere: `sections` views and `grid` sections, `conditional`, `logbook`,
`markdown` for fixed text, `statistics-graph` for a year of min, mean and max, and
`entities` for the firmware rows. §8.3
gives the mapping and what it cost. A sections view reflows to one column on a phone.

### 8.1 Gate (for everyone, operation only)

The operator narrowed this dashboard on 2026-11-01: gate actions, gate status and link
status, and nothing else. From top to bottom:

1. **Gate status.** *Gate Status:*, then an icon and words from
   `sensor.lran_gatelink_gate_status`, centred above the actions. It is text on the page, in
   a `text_only` markdown card, so it does not read as a button or take a tap.
2. **Three actions**, as a Fluvy scenes card (§8.3), each sending at once (§2):

   | Action | Service | What the gate does (GateLink PRD §7.1) |
   |---|---|---|
   | **Open - Hold** | `switch.turn_on` on the hold switch | Opens and locks |
   | **Close** | `cover.close_cover` | Releases any hold, then closes at once |
   | **Open - AutoClose** | `cover.open_cover` | Opens, then auto-close closes it. On a held gate it pulses and the hold stays (operator, 2026-11-01) |

   **Open - AutoClose is last** (operator, 2026-11-21). The dashboard is mostly for holding
   the gate open and closing it later. Residents' cars open it with RF remotes on the way
   in, and the exit wand opens it on the way out.

3. **Link status.** An icon and words, centred beneath the actions, in a second `text_only`
   markdown card. The icon is green for good, orange for marginal or poor, and gray for no
   link. Marginal keeps its own word (operator, 2026-11-01).

**The alert banners moved to LRAN Status**, and the pushes are unchanged. A viewer of this
dashboard who is not an admin sees no banner anywhere. The power, last-vehicle and
movement-cause tiles are on LRAN Status as well.

**The link line opens nothing.** The tiles it replaced opened `/lran-detail/network`, which
is now admin only, so for most viewers the tap would lead nowhere.

**The SOC gauge is Fluvy's `battery` gauge, a fill icon** (LRAN Status, Power view; operator,
2026-11-02). It colours fixed bands of its own, and the SOC thresholds are helpers (§7.1), so
its colours can disagree with the alerts. The number and the alerts are what to act on.

### 8.2 LRAN Status and LRAN Configuration (admin only)

| View | Contents |
|---|---|
| **Power** | The alert banners (§8.1). SOC, pack voltage and current, the four cells and their spread, cycles, protection and charge-inhibit flags. PV power and voltage, yield today and total, charge state, charger error. *Gate Pier Lights*, a bulb on `binary_sensor.gatelink_load_output`. SOC source. Graphs: 24 h and 7 d of history; 30 d and 1 y of SOC (min, mean, max); daily yield for 30 d and monthly for 1 y |
| **Temperature** | Enclosure, with its 24 h max and min, and MPPT. The four pack temperatures, their lowest and `charge_inhibit_temp_c`. Graphs: 24 h and 7 d of enclosure, MPPT and lowest pack; 30 d and 1 y of enclosure (min, mean, max) |
| **Network** | Bridge frames received, transmitted and discarded. GateLink RSSI, SNR, missed polls and last seen, with 7 d history. PHY settings, protocol version, unsupported-version flag. Firmware version, commit and OTA slot. BMS BLE RSSI as a 30 d statistics graph, which is the trend M23 reads. WellLink rows, unavailable until it is deployed |
| **Events** | A `logbook` card of LRAN events and gate state changes. Traversals per day for 30 d. Node boots with their reset cause, which is how a boot loop shows (spec §8.14) |

**LRAN Configuration is its own dashboard, with a view per node and one for notifications**
(operator, 2026-11-01):

| View | Contents |
|---|---|
| **GateLink** | Configuration persisted, shown first, because `off` means the node is running unsaved settings. The dry-run, deployed, buzzer, BMS polling and MPPT write-enable switches. Request status, request configuration and *Restore defaults*, which asks first. The MPPT configuration readback. Pack capacity. *Inputs and display*: a switch per `input_mask` bit, which masks IN3 to IN6 (D90), and `display_mode` as *Off*, *On* or *Button* (GateLink PRD R-4.7e, D92). Template entities in `templates.yaml` write both through their `number` entities, and each is unavailable while its number is unknown. The other GateLink `number` entities |
| **WellLink** | Its requests and settings, unavailable until it is deployed |
| **Bridge** | The bridge's `number` entities and its simnode switch |
| **Notification** | A level selector per alert, reminder, health alert and report, with *Restore default levels* (§7.5). Mute and email. *GateLink thresholds*, which set when those alerts fire, and the time of the gate-open-at-night check |
| **Recipients** | The two additional-recipient lists, what each entry resolved to, and a switch per message that sends to them (§7.3; `LRAN-Open-Issues`, OI-3) |

**A name carries LRAN only when it covers the whole system.** The two dashboards keep it. So do
the system's own helpers, such as `LRAN email enabled`. A card or helper about one node carries
that node's name: *GateLink thresholds* was *LRAN thresholds*, and the bridge's alert reads
*Bridge offline*. No entity ID changed.

**The derived sensors keep their `LRAN GateLink` names.** A sensor's name sets its entity ID on
a fresh install, so renaming them would change the IDs at the port (§12). The dashboards name
every row, so the old name shows only in HA's own entity lists and in a sensor's detail dialog.

**LRAN Configuration stays a dashboard of its own, `lran-maintenance`, though LRAN Status
is now admin only too.** The operator split them on 2026-10-26, when only Maintenance was
gated: HA gates a dashboard with `require_admin` and has no equivalent for a view. A view's
only gate is a `visible` list of user IDs, which differ on every install and so would not
survive the copy to production. On 2026-11-01 the operator renamed both and gated both,
and kept them apart. The URL paths did not change.

**Traversals per day come from `sensor.lran_gatelink_traversals`** (§7.4). The counter has
no state class, so HA keeps no long-term statistics for it, and its recorder history ends at
`purge_keep_days`. **A node's reset cause reaches the Events view through the logbook**:
`lran_2_node_boot` (§9.2) logs it, and the Events view charts boots per day from
`sensor.gatelink_boot_count`. The logbook card lists entities, so `script.lran_notify`
logs each entry against itself (§7.3).

**The gate controls are not on LRAN Status.** Each one is a relay pulse at the
gate, and the Gate dashboard already carries them.

**LRAN Configuration carries an MPPT write-enable warning.** Charge-controller writes
are a battery-affecting path (GateLink PRD **S-11**). The switch shows with a markdown card
above it stating that, and the view is admin only.

### 8.3 Fluvy's cards, and what the port cost

H11 moved the three dashboards to Fluvy v1.11.3 on 2026-10-30, with every entity ID
unchanged. The cards are written from Fluvy's documentation, because its card editors
cannot save to a YAML dashboard.

| LRAN card | Fluvy card |
|---|---|
| `tile` | `custom:fluvy-tile-card`, `size: compact` |
| `heading` | `custom:fluvy-heading-card`, with `grid_options: {columns: full}` |
| `entities`, read-only rows | `custom:fluvy-entities-card` |
| `entities`, settable rows | `custom:fluvy-helpers-card`: a stepper per number, chips per select, a switch per boolean |
| `entities`, button and script rows | `custom:fluvy-actions-card` |
| The *Restore defaults* button row | `custom:fluvy-scenes-card` with one tile, whose `tap_action` keeps the confirmation. `fluvy-scene-card` presses its button and ignores `tap_action` |
| `gauge` | `custom:fluvy-gauge-card`, `gauge: battery` |
| `history-graph`, and a line `statistics-graph` up to 90 days | `custom:fluvy-chart-card` |
| A bar `statistics-graph` of `change` | `custom:fluvy-history-bars-card` |
| The gate's actions | `custom:fluvy-scenes-card`, one tile per action, each with its own `tap_action` |
| *Gate Pier Lights*, the crossing count | `custom:fluvy-template-card`, with no entity |
| The gate and link status, the crossing log | HA's `markdown`: Fluvy has no card without a tile's frame, and none that colours a row of text |
| A conditional `ha-alert` banner, and the *Alerts off* template | `custom:fluvy-alerts-card` |

**What Fluvy makes redundant** is in the dashboards alone: the seven conditional
`ha-alert` banners and the Jinja markdown card that named every alert set to `Off`. No
package file loses anything. Fluvy's alerts card draws a
condition but sends nothing, so every automation stays. No derived sensor of §7.4 goes
either. The automations or the reports read most of them. Fluvy's `unit` key converts
energy, power, volume and distance, not voltage, so the V sensors stay. Net power, draw,
autonomy and link quality are computed, and Fluvy computes nothing beyond its card
statistics.

**Porting issues found:**

- **Fluvy's *Scope* defaults to `dashboards`**, which styles only dashboards whose path
  starts `fluvy-`. Ours do not, so the house setting must be `everywhere` (§2, §12). It is
  stored in HA's frontend system data under the key `fluvy`, and *everywhere* applies
  only to a user whose HA theme is Fluvy.
- **Fluvy's chart card reads at most 90 days** (`LONGEST` in its `span.ts`). The two
  1-year min, mean and max graphs stay HA's `statistics-graph`. The 1-year yield is a
  history-bars card of 12 months.
- **Fluvy's entities card shows a number as a value, not a control**, and has no section
  or divider rows. Settings moved to helpers cards, one per former section.
- **A Fluvy heading takes one grid cell**, where HA's takes the row, so each heading has
  `columns: full`.
- **Fluvy capitalises a text state.** On a Fluvy card the bridge's firmware commit reads
  `Addfd6b` and its OTA slot `App0`, and a commit hash is case-significant. By operator
  choice, 2026-10-30, the Network view's firmware rows stay on HA's own `entities` card,
  which shows `addfd6b`.
- **An alert shows its name, not a sentence.** The explanation each banner carried, such
  as *A power cycle loses them*, is gone, and the alert's sheet lists the entity instead.
- **Fluvy gives a scenes tile no visible press** (operator, 2026-11-02). Its one feedback is
  a 2.5 % shrink while pressed, and a tile lights only from a timestamp, which a cover or switch
  does not have. `ha/www/press-flash.js`, a dashboard resource at `/local/lran/press-flash.js`,
  fills a pressed tile with the accent colour for 1.5 s. It acts on the Gate dashboard only, because
  *Restore defaults* is also a scenes tile and opens a confirmation first. It relies on Fluvy's
  class names, so a Fluvy update's render check has to press a tile.
- **Fluvy's cover card labels open and close with arrows only.** Its buttons are fixed
  up and down glyphs, the words only a tooltip (`actions()` in `packages/ui/src/parts.ts`),
  which a phone never shows. By operator choice, 2026-10-30, the Gate dashboard uses a
  scenes card with named tiles instead. A scenes tile does not grey out at the end of
  travel, as the cover card's buttons do, so Open on an open gate is still a relay pulse.
- **The chart card appears to scale each series alone.** With live BMS and MPPT readings on
  2026-11-01, 13,330 mV did not flatten 99 % on one plot. It draws no axis, so the plot
  shows each series' shape, and the legend gives its value. Only a few hours of data were
  in the window. The power charts no longer carry a temperature series.
- **ha-mcp cannot render `lran-maintenance` or `lran-detail`**, which are admin only. H11
  and H12 rendered copies on a temporary non-admin storage dashboard, then deleted it.

### 8.4 Vehicles (for everyone)

The history of vehicles through the gate, which the operator ranks above the last vehicle
alone (2026-11-01). It has today's count of gate crossings and a log of each one, titled *Gate Crossings Log*.

**A gate crossing is what the entity IDs call a traversal.** The words on the dashboards
changed, and the IDs did not.

**An entry is written from the first event, and confirmed by the follow-up.** The first
event's `direction` is `undetermined` (spec §7.3), but its `input_bits` show which sensor
fired, and that sensor gives the direction: SAFETY first is a vehicle entering, and EXIT
first a vehicle leaving (spec §8.6). The operator made this call on 2026-11-01. It is an
inference in HA, and GateLink's own classification, in the follow-up, overrides it.

| What arrived | State | Entry |
|---|---|---|
| First event only | `pending` | *Vehicle entering at 2:32 PM* |
| Follow-up with a direction | `crossed` | *Vehicle entered at 2:32 PM*, or *Vehicle left at 2:32 PM* |
| Follow-up with no direction and one sensor at most | `partial` | *Vehicle started entering at 2:32 PM but did not cross*. The vehicle tripped one sensor and backed away |
| Both sensors at once | `crossed` | *Vehicle crossed at 2:32 PM, direction unknown* |

**An entry with the gate held open reads red and ends `, gate held open`.** It is held if
the event is `vehicle_while_held_open` or its `gate_state` is `open_held`. The second test
catches a crossing that `held_open_alert_repeat_s` rate-limited to `vehicle_detected`.

**A held-open alert inside a detection adds no entry.** GateLink raises one from a later
edge if the gate became held mid-detection (`detect.cpp`), with an `event_id` of its own.
It marks the latest entry held and takes over its key, so the follow-up still finds it.

**The log holds today only, up to 200 entries.** Repeated events change nothing, and
`synthetic: true` events are ignored. An entry whose follow-up is lost stays `pending`.

### 8.5 Gate Schedule (for everyone)

Open or Close at a set time, once or daily (operator, 2026-11-21). *Open* runs Open - Hold. The
Gate dashboard's *Schedule* tile opens the page. People who are not technical use it, so it shows
the events and nothing else (operator's review, 2026-11-21). The page has one card,
`custom:lran-gate-schedule-card`, from `ha/www/gate-schedule-card.js`:

- **The title, *Scheduled Gate Events*, with *+ Add* beside it**, so Add does not scroll away.
- **One line, *Scheduled events are turned off*, while the master switch is off**, because the list
  does not show it. Nothing appears while the switch is on.
- **The list, under the headings *Event* and *Enabled*.** A row gives the action, *Open* or
  *Close*, then the day, date and time, *Sat, Nov 22, 9:00 AM*. A daily event reads *Daily · next*
  and its next run. The rows are in order of the next run, and about ten fit before the list
  scrolls. The switch suspends an event. A one-time event leaves the list once it has run.
- **The *Gate Event* dialog**, from *+ Add* or a tap on a row. It has the day, defaulting to
  tomorrow, the time, defaulting to 9:00 AM, and two pairs of buttons: *Once* or *Daily*, and
  *Open* or *Close*. *Save* stays off until an action is chosen. A one-time event cannot be saved
  for a time already past. Editing adds *Delete*, which asks first.

**The time is three dropdowns, hour, minute and AM/PM, not the browser's time field.** In the Mac
Companion app, a tap on that field's hour quit the app: the field opens iOS's wheel picker, which
the Mac version of the app refuses. A dropdown opens the wheel on the iPhone, which the operator
keeps, and the Mac app no longer quits. Both apps were checked on 2026-11-21.

The day, the time and the past-time check use HA's time zone, so a phone elsewhere agrees with
the server that fires the event.

**The master switch, the retry settings and the last event's outcome are on LRAN Configuration's
*Gate Schedule* view**, which is admin only. The three outcome selectors are on its Notification
view, with the reminders.

**The Scheduler component stores and fires the events; the card only edits them.** The card
calls the component's `scheduler.add`, `scheduler.edit` and `scheduler.remove` services and its
`scheduler` websocket list, and redraws on `scheduler_updated` (component v3.3.9's source). It
shows only schedules whose action is one of §9.6's two scripts. Each event is one timeslot whose
action is the script's own service, `script.<name>`, with no target:

| Event | `weekdays` | `start_date` | `end_date` | `repeat_type` |
|---|---|---|---|---|
| Once | `daily` | the day | the day | `single`, so the component deletes it after it fires |
| Daily | `daily` | the first day | none | `repeat` |

**The Scheduler card from HACS is no longer used.** It could not meet the operator's review: it
has no setting for its dialog's title, defaults or action buttons, and its gear, scheme and
day-and-night views cannot be hidden. The component stays. `gate-schedule-card.js` is copied to
`www/lran/` and registered as a dashboard resource, as `press-flash.js` is (§8.3).

## 9. Automations

Every automation has an ID of the form `lran_<tier>_<name>`, so production's automation
list groups them. **Every alert in tiers 1 to 3 gets a level selector and a `messages.yml`
entry** (§7.5), and its automation passes raw fields, not text. Tier 4's reports take their
text from `messages.yml` too.

### 9.1 Tier 1 — alerts

| ID | Trigger | Action |
|---|---|---|
| `lran_1_vehicle_while_held` | `lran/gatelink/event/vehicle_while_held_open` | `high`: hold source, direction when present. Follow-up replaces it (§7.3). **The primary operational requirement, R-3.2.4** |
| `lran_1_fire` | `lran/gatelink/event/fire_asserted` | `critical`. **Its own automation, so it can be routed apart from every other alert** (spec §8.9) |
| `lran_1_hard_shutdown` | `lran/gatelink/event/hard_shutdown` | `high` |
| `lran_1_bms_alarm` | `lran/gatelink/event/bms_alarm` | `high`, with `detail` |
| `lran_1_gatelink_offline` | `lran/gatelink/availability` is `offline` for `lran_offline_warn_min` | `high`. A second push when it returns, with how long it was gone, sent only for an outage that alerted |
| `lran_1_bridge_offline` | The bridge's own `availability` (its LWT) is `offline` for 5 minutes | `high`. **Push only**, because the HA host that would send the email may be what failed |

**The two offline alerts read `alerts.yaml`'s own MQTT binary sensors**,
`binary_sensor.lran_gatelink_online` and `binary_sensor.lran_bridge_online`, because a state
trigger can wait out a delay and an MQTT trigger cannot. The GateLink sensor takes the
bridge's availability as its own, so a bridge outage leaves it unavailable rather than off,
and one outage does not alert twice.

**The GateLink return push counts from a recorded start, not from the sensor's last change.**
The offline alert writes when the outage began to `input_text.lran_gatelink_offline_since`,
and the return push fires on the next `on` from any state, then clears it. A bridge outage
breaks the sensor's own history: the bridge comes back with GateLink's retained `offline`,
so the sensor passes through a brief `off` before `on`, and an outage counted from that `off`
is too short to report. An HA restart breaks it the same way. The 2026-10-28 run found it
(engineering log, 2026-10-28, H4b).

### 9.2 Tier 2 — health

| ID | Trigger | Action |
|---|---|---|
| `lran_2_soc_low` | SOC below `lran_soc_warn_pct`, then below `lran_soc_alarm_pct` | Alerts `soc_low`, `normal`, then `soc_alarm`, `high`. The alarm replaces the warning's push, and the warning stands down while the alarm holds |
| `lran_2_charge_inhibited` | `lran/gatelink/event/charge_inhibited` | `normal`, naming the path from `inhibit_path` (D81) |
| `lran_2_mppt_error` | `lran/gatelink/event/mppt_error` | `normal`, with the error name from `sensor.gatelink_mppt_error`. Spec v0.19 puts the `ERR` code in `detail` (§8.9, **D86**), and this alert has not moved to it |
| `lran_2_enclosure_hot` | Enclosure temperature above `lran_enclosure_temp_warn_c` for 15 min | `normal`. **S-14 asks for excursions to be logged and acted on**; §7.3 logs every alert, a muted one included |
| `lran_2_cell_spread` | `cell_spread` above `lran_cell_spread_warn_mv` for 30 min | `normal` |
| `lran_2_node_boot` | `lran/gatelink/event/boot` | Alert `node_boot`, `low`, with `reset_cause`. The third boot within an hour sends `node_boot_loop`, `high`, instead |
| `lran_2_phy_reverted` | `lran/+/event/phy_reverted` | `high`. A PHY revert means a change failed (spec §12.4.2). The bridge's report adds the reason and the node (spec §16.7.5) |
| `lran_2_safety_false_trips` | HA event `lran_gatelink_detection_admitted` | Alert `safety_false_trips`, `normal`, at the third SAFETY detection with no EXIT within an hour (`lran_safety_trips_warn`), once per run of trips |

**A SAFETY false trip is judged on two events.** The first event must show SAFETY without EXIT
and a gate that is not moving. Its follow-up must say `undetermined`, which GateLink's detector
sends for such a detection only when EXIT never rose. The follow-up's `input_bits` do not
identify the sensor, because SAFETY has usually cleared by then. A run ends after three hours
without a false trip. `lran_1_vehicle_while_held` and `lran_4_count_traversal` admit the
detections and pass each on as an HA event, because the event filter admits an event only once.

**The state alerts use template triggers, not `numeric_state`.** A `numeric_state` trigger
watches only its entity, so a threshold changed in the UI would take effect only when the
sensor next moved. A template trigger watches every entity it reads, so moving a threshold
past the reading fires the alert at once. H5 verified the state alerts that way. A sensor
that returns from unavailable still past its threshold alerts again, and the shared tag
replaces the earlier push.

### 9.3 Tier 3 — reminders

Each reminder is a plain push, and tapping it opens the Gate dashboard (`/lran-gate`).
**The gate closes only when a person presses Close there** (S-8). The press sends at
once, with no confirmation (§2). No automation in the reminders commands the gate.

**A push carries no action, by operator choice on 2026-10-28.** v0.10 gave each reminder a
**Close gate** action, marked iOS's `authenticationRequired`, and a handler that pressed
`button.gatelink_close`. On the bench the action showed only on a long-press, which the
operator found easy to miss, and it adds little over opening the dashboard. It also ran
from a locked iPhone with no visible prompt, probably because Face ID unlocked it silently.
That was not tested with the phone facing away (engineering log, 2026-10-28, V-8).

| ID | Trigger |
|---|---|
| `lran_3_held_open_long` | Held open for `lran_held_open_reminder_h`; repeats at the same interval |
| `lran_3_open_at_night` | Gate not closed at `input_datetime.lran_open_at_night_time`, seeded at 21:00 (`LRAN-Open-Issues`, OI-6) |
| `lran_3_open_nobody_home` | Gate not closed and every `person` away for 15 min. **Production only:** the sandbox has no person entities with trackers |

**"Not closed" means `moving`, `open_countdown` or `open_held`.** `fault`, `unknown` and
`unavailable` say nothing a reminder could act on, and the Gate dashboard's banners show
them (§8.1). **"Away" counts tracked persons only**: a person with no tracker reads
`unknown`, and the reminder needs at least one tracked person and none at `home`. Without
that rule an install with no trackers would read as nobody home.

Each reminder has its own selector and `messages.yml` entry (§7.5), and the three share the push tag
`gatelink:reminder`, so a newer one replaces an older one.

**The held-open reminder's timer starts over at an HA restart or an automation reload**,
so the first reminder after either can come up to one interval late.

### 9.4 Tier 4 — reports

| ID | When | Content |
|---|---|---|
| `lran_4_morning` | 07:00 daily, `normal` | SOC and its 24 h change, yesterday's yield, gate crossings yesterday, enclosure min and max, missed polls, any event in the last 24 h |
| `lran_4_weekly_battery` | Sunday 08:00, `normal` | SOC range over the week, cycles added, worst cell spread, BMS link RSSI trend, MPPT time in each charge state |
| `lran_4_count_traversal` | `lran/gatelink/event/vehicle_detected` | Increments the traversal counter on a confirmed crossing. A crossing whose follow-up names a direction also sends `vehicle_entered` or `vehicle_exited`, Normal by default (`LRAN-Open-Issues`, OI-2). They stay out of the morning report's alert list, which already counts crossings |
| `lran_4_reset_counter` | Midnight | Resets it |

**The reports read long-term statistics through `recorder.get_statistics`**, so a figure over
a day or a week needs no statistics sensor of its own. The morning report reads hourly
rows for the last 24 h and yesterday's daily row of `sensor.lran_gatelink_traversals`. The
weekly report reads fourteen daily rows and splits them at seven days. HA keeps
statistics only for a sensor with a `state_class`, so the MPPT charge state, which is text,
comes from §7.4's `history_stats` sensors instead. Yesterday's yield comes from discovery's
`sensor.gatelink_solar_yield_yesterday` (§5, F4), and the enclosure range from §7.4's 24 h sensors.

**Three figures are approximations.** SOC's 24 h change is the reading now less the mean of
the hour that began 24 h ago. A measurement sensor's statistics keep a mean, a minimum and
a maximum per hour, not a reading. Missed polls is the most in a row over 24 h:
`missed_polls` counts consecutive misses (spec §16.5), so a sum would mean nothing. The BMS
link's trend is this week's mean RSSI less the mean of the seven days before.

**"Any event in the last 24 h" is every alert since the last morning report**, noted by
`lran_notify` (§7.3): a count, with each title once. The morning report clears the note
whether it was sent or not, so the window stays one day. Each report has a level selector
and a `messages.yml` entry, as an alert does (§7.5). The automations pass each value already
formatted with its unit, or empty, which reads as `not reported`.

**The counter counts a confirmed crossing, so it counts the follow-up.** Until 2026-11-01
it counted first edges, which included a vehicle that backed away. A follow-up counts if it
carries a direction or both sensors are set (§8.4). HA cannot take a partial back, because
`sensor.lran_gatelink_traversals` is `total_increasing` and a fall reads as a meter reset.
A crossing whose follow-up is lost is not counted.

**A crossing while the gate is held counts too.** GateLink sends `vehicle_while_held_open`
in place of `vehicle_detected` (`detect.cpp`), so until 2026-11-01 those crossings were
never counted. `lran_1_vehicle_while_held` increments the counter itself, because the event
filter (§7.2) admits an event once, and a second automation on that topic would be refused.

### 9.5 Tier 5 — convenience

**Both features are parked, as nice-to-haves for some day.** Nothing here is built, and
production deployment needs neither.

**Voice control** (operator, 2026-11-02). Assist would have driven `cover.gatelink_gate`, from
F1, because Assist exposes a `cover`, not a set of buttons. The operator did not ask for this
feature. Assist's exposure is set per install, not in these files. On the sandbox the cover reads
exposed to Assist, and no spoken command has been tried.

**The approach prompt** (operator, 2026-11-02). `lran_5_approach_prompt` would have sent a plain
push that opens the Gate dashboard when a `person` entered an approach zone set in `site.yaml`.
The gate would still have moved only when a person pressed Open. The property is very rural and
LTE/5G connectivity is poor until close to the house, so the operator is not sure it is feasible
at this time. No one has measured the coverage: before reopening this, check where on the drive a
phone's zone entry first reaches HA, and whether a push gets back to the phone from there.

### 9.6 Scheduled gate events

**The Scheduler component keeps when; `schedule.yaml` keeps what happens.** A schedule runs
`script.lran_gate_schedule_open_hold` or `script.lran_gate_schedule_close`, and both call
`script.lran_gate_schedule_run`. The master switch, the check that the event is needed, the retry
and the alert are in that script, in this repository, so a Scheduler update cannot change them.
The schedules themselves are runtime data in HA's storage, as entities named `switch.schedule_*`.

**An event runs only when it is needed.** Open - Hold is done once
`switch.gatelink_hold_gate_open` reads `on`, whether the gate was closed or open on its
auto-close timer: in both cases the event's purpose is a gate that stays open. Close is done once
the hold is off and the cover reads `closed` or `closing`. An event already done is skipped.

**It waits for GateLink, then retries within a window.** The script waits until
`binary_sensor.lran_gatelink_online` is on and `sensor.gatelink_gate` reads a state a command can
act on, not `fault`. It then sends the command and waits for the result. It sends again, up to the
number of attempts, only while the result is not reached. Everything ends at the window.

| Helper | Default | What it bounds |
|---|---|---|
| `input_number.lran_gate_schedule_window_min` | 10 min | The whole event, from the moment it fires |
| `input_number.lran_gate_schedule_confirm_s` | 90 s | One attempt's wait for GateLink's result |
| `input_number.lran_gate_schedule_attempts` | 2 | Commands sent |

`lran_0_seed_gate_schedule` sets these and the three selectors once, with its own flag,
`input_boolean.lran_gate_schedule_seeded`. `lran_defaults_seeded` is already on at every install
this package reaches.

**A retry is a new command, so none is sent while the gate moves.** HA has no access to a
command's `seq`, so the retry cannot be the bridge's deduplicated resend. A second Close or
Open - Hold while the cover reads `opening` or `closing` could be a second relay pulse (GateLink
PRD S-8). The script waits through movement instead.

**A newer event replaces one still retrying.** The run script's mode is `restart`. An Open - Hold
still waiting for GateLink gives way to a Close scheduled after it, which is what the person who
set both meant.

| Outcome | Message | Default level |
|---|---|---|
| Done | `gate_schedule_ran` | Low |
| Master off, or nothing needed | `gate_schedule_skipped` | Low |
| Offline or fault for the whole window, or not confirmed after every attempt | `gate_schedule_failed` | High |

The titles carry no placeholder, because §9.4's report lists titles unfilled.

**Tested on the sandbox on 2026-11-21**, which has no bridge. Master off and nothing needed
skipped with no command. GateLink unavailable waited out a 1-minute window and sent nothing. With
the online sensor forced on, two unconfirmed attempts each sent `switch.turn_on`, 10 s apart, then
failed. Forced hold states confirmed an Open - Hold and a Close. A one-time schedule made through
`scheduler.add` fired at its minute and ran the script. After the operator's review, a one-time
event shaped as §8.5's card makes it read `triggered` at 18:51 and was deleted by 18:52. The
operator created and edited events through the card in the Companion app. **Ported to production
on 2026-11-21** with the master switch off, so no event has run there. Not yet verified: a real
gate's confirmation times, and the card rendered on production.

## 10. History and the recorder

**The detail graphs beyond 10 days come from long-term statistics, not the recorder's
history.** The recorder keeps state history for `purge_keep_days`, 10 by default. HA
keeps 5-minute and hourly statistics indefinitely for every sensor with a `state_class`,
and most GateLink power, temperature and link sensors have one. The 30 d and 1 y graphs in
§8.2 read those statistics.

Four recorder changes are proposed for production, all in `site.yaml` because the recorder
is install-wide:

- **Exclude `sensor.gatelink_last_seen` and `sensor.gatelink_bms_reading_age`.** Both
  count seconds since an update, so they change at every publish, and their history says
  nothing that `missed_polls` and availability do not.
- **Exclude the rescaling `sensor.lran_gatelink_*_voltage_v` template sensors** (§7.4).
  The raw sensors already hold that history. `site.yaml.example` carries this exclusion
  already filled in, because every install needs it.
- **Exclude `sensor.lran_gatelink_crossing_log`** (§8.4). Each crossing rewrites its whole
  list, and it holds only today.
- **Raise `purge_keep_days` to 30**, if the production database has room, so the Events
  logbook reaches back a month. **Not taken on production** (operator, 2026-11-02), because the
  setting applies to every device on that install. Production keeps HA's default.

## 11. Tasks

Tasks run in order unless the table says otherwise. Each is built and checked in the
sandbox. "Verified" means exercised with a real or bench-injected event, never assumed
from the YAML.

| Task | Content | Depends on | Acceptance |
|---|---|---|---|
| **H0** | Remove the `simnode_*` devices from the sandbox registry | — | No `simnode` entity in the sandbox registry. **Met 2026-10-25** (§4) |
| **H1** | `core.yaml` and `templates.yaml`: helpers, event filter, notification script, derived sensors | H0 | A replayed event with the same key is dropped. A `synthetic: true` event is dropped. Email sends only with the switch on. **Met 2026-10-25** against the email stand-in; real SMTP is not verified (§7.3) |
| **H2** | Gate dashboard | H1 | Renders on a phone in one column. Each alert banner appears when its condition is forced, and only then. **Met 2026-10-25** with states forced through HA's REST API, not the broker |
| **H3** | LRAN dashboard, four views | H1 | Every entity in §4 appears on some view. Statistics graphs show data. **Met 2026-10-26**, with the Maintenance view a dashboard of its own (§8.2) |
| **H4** | Tier 1 alerts | H1 | Each alert verified once with a bench-injected event; held-open and FIRE verified not to repeat after an HA restart (**V-5**). FIRE's critical alert verified on a phone. **Partly met 2026-10-26**: the four event alerts, V-5 and FIRE on the phone pass; the two offline alerts are not yet exercised |
| **H5** | Tier 2 health | H4 | Each automation verified by forcing its trigger or lowering its threshold. **Met 2026-10-27**: the state alerts by moving thresholds, the event alerts by events injected on the sandbox broker |
| **H6** | Tier 3 reminders | H4 | Tapping a reminder opens the Gate dashboard. With relay dry-run on, the dashboard's Close issues the close command and GateLink answers `DRY_RUN` (**V-8**). **Met 2026-10-28**: a reminder's tap opened the Gate dashboard on the iPhone, and the dashboard's Close drew `DRY_RUN` from GateLink |
| **H7** | Tier 4 reports | H1 | Morning summary renders with real values. Counter increments on a bench traversal. **Met 2026-10-28**: both reports rendered, with statistics from the sandbox, and reached the phone. SOC and yesterday's yield read `not reported`, because the bench's BMS and MPPT readings were unavailable. A bench traversal counted once, and its follow-up did not |
| **H8** | Tier 5. **Parked** (§9.5), and not needed for production | — | None while parked |
| **H9** | `tools/ha/check_entities.py`: every entity ID named in `ha/packages/` and `ha/dashboards/` exists in the HA it is pointed at | H3 | Passes against the sandbox. Run against production at the port (§12). **Met 2026-10-28** against the sandbox, once its bridge ran 760e9a3 |
| **H10** | Port to production | H1–H9, H11, H12; the deployment brief's **B3** | §12's procedure, then GL8. **Partly met 2026-11-02**: steps 2 to 5 pass, and the operator saw the dashboards load. Step 6 waits for GL8, and step 7 for the operator |
| **H11** | Fluvy: install it on the sandbox, and move the three dashboards to its cards (§2) | H2, H3; F1 | Fluvy v1.11.3 is installed through HACS, and its theme applies everywhere. Each card in the three dashboards is a Fluvy card where Fluvy has one, with the entity IDs unchanged, and `check_entities.py` passes. Each view renders in a screenshot. The plan names each LRAN template, banner or automation that Fluvy makes redundant, and each porting issue found |
| **H12** | The dashboard rework of 2026-11-01: Gate for operation only, Vehicles, Temperature view, Gate Pier Lights, both LRAN dashboards renamed and admin only; bridge task F5 | H11 | Each gate action draws `DRY_RUN` with relay dry-run on. Each crossing case in §8.4 reads as the table says, with injected events, and survives a restart. Each gate status renders its words. **Met 2026-11-02**: all of those pass, including real tile taps, F5 on a flashed bridge, and each §8.4 crossing case on real inputs |

**F1 to F4 are bridge tasks** (§5), built 2026-10-28. H2's Gate dashboard moved to the
cover and hold switch in the same change. H6's reminders read `sensor.gatelink_gate` and
press nothing since v0.11, so they needed no change.

## 12. Porting to production

1. Run the deployment brief's B3 first. Production entities exist only once the bridge has
   published discovery to the production broker, and B3 did that on 2026-11-02. B6 is not
   needed, so steps 2 to 5 and 7 can run with GateLink on the bench.
2. Copy `ha/packages/lran/` to `packages/lran/` and `ha/dashboards/` to `dashboards/lran/`
   in the production config directory, matching the paths in §6. Write
   `site.yaml` from `site.yaml.example` with the production notify targets. Production's
   email scripts target recipient entities on its existing SMTP integration (§7.3). Copy
   `ha/www/press-flash.js` to `www/lran/`, and register it as a dashboard resource. HA serves
   `/local/` only if `www/` existed when it started, so a new `www/` needs a restart.
3. Install HACS, then Fluvy v1.11.3 through HACS (§2), and add the Fluvy integration.
   Fluvy registers its own dashboard resource while resources are in storage mode, as on
   the sandbox. `configuration.yaml` needs `frontend: themes: !include_dir_merge_named
   themes`. Set the default theme to Fluvy, for light and dark, and Fluvy's house *Scope*
   to `everywhere` in its settings panel, or the LRAN dashboards stay unstyled (§8.3). A
   client open across the install shows configuration errors until its frontend reloads. The
   Mac Companion app needed a switch to another server and back.
4. Add the §6 blocks to `configuration.yaml`, check the configuration, and restart.
5. Run `tools/ha/check_entities.py --server ha-prod`. **A missing entity ID means the
   production registry named something differently, or the bridge runs firmware older
   than the repository's discovery.** Rename a production entity to match the repository,
   rather than editing the YAML for one install. Reflash a bridge that is behind.
6. Verify tier 1 on production with relay dry-run on, as part of GL8. This step waits for
   the gate.
7. Turn on `input_boolean.lran_email_enabled` when the operator is ready for email.

### 12.1 Changes after the port

**While the operator is production's only user, a change goes straight to production** (operator,
2026-11-11). Development is still active, so displays and notifications are expected to change.
The sandbox has had no bridge since B3. A test there runs against forced states, and a control
cannot write through a `number` entity that is not there (engineering log, 2026-11-11).

**What a change must not break is the interfaces production's devices already use:**

- the LRAN entity IDs that discovery and production's registry set, which phones, dashboards and
  automations name, and the MQTT topics (protocol spec §16)
- production's other integrations and devices, and any configuration outside `packages/lran/`,
  `dashboards/lran/`, `www/lran/` and the §6 blocks
- the notify targets and Companion apps that the alerts reach

**The repository and HA backups are the way back.** A package or dashboard copy is undone by
copying `main`'s file back. Take a backup before a restart or a change to `configuration.yaml`.

**The sandbox still comes first for an HA, Fluvy or ha-mcp upgrade.** Gate commands on production
still need relay dry-run on (§12 step 6).

**This ends when other users join production.** Changes then return to the sandbox first and
reach production by a copy, as before 2026-11-11.

## 13. Open questions

None. The approach zone's question was answered on 2026-11-02: the prompt is parked (§9.5).

## 14. Changelog

| Version | Date | Change |
|---|---|---|
| 0.32 | 2026-12-26 | §9.2 and §7.1: `lran_2_safety_false_trips` alerts on repeated SAFETY detections with no EXIT (`LRAN-Wind-Down-Plan`, WD-25). On production the same day |
| 0.31 | 2026-12-05 | From `LRAN-Open-Issues`. §7.3: the additional lists take names, resolved by `sensor.lran_additional_recipients`, and four more messages have switches. §8.2: a Recipients view holds them; a number row opens a keypad when tapped. §9.3: the gate-open-at-night check runs at a set time. §9.4: `vehicle_entered` and `vehicle_exited` push each crossing with a direction |
| 0.30 | 2026-11-21 | §9.6 and the status: scheduled gate events ported to production, master switch off. No event has run there. §8.5: the dialog's time is three dropdowns, after the Mac Companion app quit on the time field |
| 0.29 | 2026-11-21 | §9.6 and §8.5, new: scheduled Open - Hold and Close events, by operator choice, through the Scheduler component and card from HACS, with the gate rules in `schedule.yaml`. §2 records the choice and what was set aside. §6 adds the files and the dashboard block. After the operator's sandbox review, §8.5 replaces the Scheduler card with `gate-schedule-card.js` and moves the settings to LRAN Configuration |
| 0.28 | 2026-11-21 | §8.1: the Gate dashboard's actions run Open - Hold, Close, Open - AutoClose, by operator choice. RF remotes and the exit wand cover the auto-close opening |
| 0.27 | 2026-11-11 | §12.1, new: while the operator is production's only user, a change goes straight to production, by operator choice. It must not break the interfaces production's devices use, and the repository and HA backups are the way back. Upgrades still go to the sandbox first. The rule ends when other users join. The banner and §6 change to match |
| 0.26 | 2026-11-11 | §8.2: the GateLink view's *Inputs and display* card sets `input_mask` a bit at a time and `display_mode` by name, by operator choice. §7.4: IN3 to IN6 read `unavailable` while `input_mask` names them, through template mirrors, and a sensor names the masked inputs. GateLink deploys with `input_mask` 15 under D92, and R-3.5l's exception (D90) leaves the masked inputs reading clear. `input_mask`, `display_mode` and `ved_log_s` need nothing more here: discovery already generates them, and the Maintenance dashboard shows them. Every config-table row has a dashboard row |
| 0.25 | 2026-11-02 | §4: relay dry-run is a discovery switch, not a read-only sensor, by operator choice. It was settable only by an MQTT publish |
| 0.24 | 2026-11-02 | §7.3: email targets the SMTP integration's recipient entities, and the additional list holds entities rather than addresses, because the action that takes a typed address is deprecated and, with no target, mails every recipient. §6, §8.3, §12: `press-flash.js` lights a pressed Gate tile, by operator choice |
| 0.23 | 2026-11-02 | H10's steps 2 to 5 ran on production. §6: production's existing packages include covers `packages/lran/`, so it takes only the `lovelace:` block. §10: production keeps HA's default `purge_keep_days`, by operator choice. §12: production's email uses its existing notifier, and an open client needs its frontend reloaded after Fluvy's install |
| 0.22 | 2026-11-02 | By operator choice, H10 follows B3, not B6, because B3 put the entities on the production broker. §12's step 6 still waits for GL8 at the gate |
| 0.21 | 2026-11-02 | By operator choice, §9.5 parks tier 5 as nice-to-haves that production does not need: the approach prompt, because connectivity is poor until close to the house, and voice control, which nobody asked for. That answers §13's question. §3, §6, §11 and the file list change to match. |
| 0.20 | 2026-11-02 | §8.1 and §8.3: the SOC gauge is Fluvy's `battery` gauge, by operator choice. §8.3: *Restore defaults* moved to a scenes card, because the scene card sent it with no dialog. |
| 0.19 | 2026-11-01 | By operator choice: §8.2's LRAN Configuration has GateLink, WellLink, Bridge and Notification views, and only a system-wide name carries LRAN. §7.3 sends an alert or reminder to two additional-recipient lists when its own switch is on (§7.1), through a new site script (§6). §8.1 centres the status, prefixes it *Gate Status:*, and moves the link below the actions. §8.4 titles the log |
| 0.18 | 2026-11-01 | By operator choice, the dashboard rework, H12. §2 has four dashboards, and §6's block registers them. §8.1's Gate is operation only, §8.2 gains a Temperature view and *Gate Pier Lights*, and §8.4 is new. §5 adds F5. §9.4's counter counts a confirmed crossing, held-open crossings included. §7.4 and §10 add the new sensors. §8.3 records what the chart card did with mixed units |
| 0.1 | 2026-10-25 | First draft. Operator choices recorded in §2, including units and no SMS; the sandbox survey in §4; bridge gaps F1–F3; tasks H0–H10 |
| 0.2 | 2026-10-25 | H0 and H1 done. §7.2's key carries the follow-up bit, which v0.1's would have dropped, and the filter is a script. §7.4's net power and draw read the pack, by operator choice, because the loads are on the battery bus. Defaults seeded once (§7.1); site scripts (§6); link-quality thresholds stated |
| 0.4 | 2026-10-26 | H3 done. §8.2's Maintenance view is its own admin-only dashboard, `lran-maintenance`, because HA gates dashboards, not views (§6). §7.4 adds `sensor.lran_gatelink_traversals` for the 30 d traversal chart. §7.3's logbook entries name `script.lran_notify`, so the Events view's logbook card can list them |
| 0.3 | 2026-10-25 | H2 done. §8.1's link chip is two tiles, so `last_seen` adds no recorder rows; the Network view's path is fixed as `network`. §8 adds the `heading` card. §7.4's V sensors drop their device class, which rounded them to whole volts |
| 0.5 | 2026-10-26 | H4 partly done. §7.3 adds `push_only`, for the bridge-offline alert. §9.1 states the two connectivity sensors the offline alerts read |
| 0.6 | 2026-10-26 | By operator choice, §7.5 adds a level selector per alert and `messages.yml`, the one file of alert text. §7.3's script takes `alert` and `fields`, and adds the `off` level. §8.2's Maintenance dashboard gains the *Alerts* card |
| 0.7 | 2026-10-27 | H5 done. By operator choice, every selector gains `Low` (§7.5), and an alert with two levels is two alerts (§9.2). §7.3 logs a muted alert, for S-14. §9.2's state alerts use template triggers, and §7.1 adds the boot-time helper. §7.5 states that a selector added after the seed starts at `Off` |
| 0.12 | 2026-10-28 | H6 and H7 done. §9.4 reads long-term statistics through `recorder.get_statistics`, and states its three approximations. By operator choice, `lran_notify` notes every alert for the morning report (§7.3, §7.1), and yesterday's yield comes from a package MQTT sensor until bridge task F4 adds it to discovery (§5). §7.4 adds the MPPT charge-state `history_stats` sensors |
| 0.14 | 2026-10-28 | Bridge tasks F1–F4 built (§5). The Gate dashboard uses the cover and the hold switch (§8.1). The Power, Events and Maintenance views gain the pack temperatures, SOC source, last boot, the two event entities, BMS polling and *Restore defaults* (§8.2). The morning report reads discovery's yield-yesterday sensor (§9.4) |
| 0.15 | 2026-10-30 | By operator choice, §2 adopts Fluvy for production: its cards throughout, pinned at v1.11.3, applied everywhere, with the dashboards still YAML-mode files and no confirmation on gate commands. §11 adds task H11; H10 depends on it. §12 adds the Fluvy install as step 3 |
| 0.16 | 2026-10-30 | H11 done. §8 moves the three dashboards to Fluvy's cards, and §8.3 maps each card, names what Fluvy makes redundant and lists the porting issues. By operator choice, the firmware rows stay on HA's `entities` card, because Fluvy capitalises the commit hash. §12 step 3 sets the theme and Fluvy's *Scope* |
| 0.17 | 2026-10-30 | Stale lines after the Fluvy port: §2's gate control row says F1 is built and the dashboards use the cover and the switch, and §9.3 says Close sends with no confirmation, as §2 chose in v0.15. By operator choice, §8.1's Open and Close are a Fluvy scenes card of two named tiles, because the cover card labels them with arrows only; §8.3 maps it |
| 0.13 | 2026-10-28 | Protocol specification v0.18 → v0.19. §9's `lran_2_mppt_error` row says spec §8.9 now defines `MPPT_ERROR`'s and `BMS_ALARM`'s `detail` (**D86**). The MPPT alert does not read it yet, and the BMS alert shows it raw |
| 0.11 | 2026-10-28 | By operator choice, H6 drops the **Close gate** action and its handler, and §9.5 the **Open gate** action: an action is easy to miss and adds little. A reminder opens the Gate dashboard instead (§3, §9.3, §9.5). §7.3's script takes `url` in place of `actions`. H9 done |
| 0.10 | 2026-10-28 | H6 built, not verified. §9.3 states what counts as open and as away, and that the handler skips a closed gate and needs an unlocked iOS phone |
| 0.9 | 2026-10-28 | H9 partly done. `check_entities.py` asks HA through ha-mcp, not the REST API, as the dev flow does; `--server` picks the install. Its `--offline` half runs in CI's checks job and parses every package and dashboard |
| 0.8 | 2026-10-28 | H4b done, from the soak's shutdown. §9.1's GateLink return push counts from a start the offline alert records, and fires on `on` from any state, because a bridge outage or a restart left the outage unreported. §7.1 adds `input_text.lran_gatelink_offline_since` |

# LRAN open issues

**A running list of issues and questions raised in use, opened 2026-12-05.** Most concern the
Home Assistant layer; some reach into node firmware once investigated. Each issue keeps its
number for life. A closed issue stays in the list, with the commit or document that closed it.

This list is not where a decision is recorded: an issue that needs one names its D-number in
the [Decision Register](LRAN-Decision-Register.md). It is not a session handoff either. A
handoff's *Open* section may point at an issue here rather than repeat it.

## How to use it

- **Add an issue** at the end of the table, with the next number, the date raised and who
  raised it. Put what was seen, in the reporter's words where they help, under *Details*.
- **Status** is one of `open`, `investigating`, `fix built`, `waiting on operator`, `closed`
  or `won't fix`. `fix built` means the change is in the repository but nobody has confirmed it
  in use. Its details say whether it has reached the install.
- **Close an issue** by setting its status, adding the date, and naming the PR or commit.
  Keep its details: they are the record of why the change was made.

## Issues

| # | Raised | Area | Issue | Status |
|---|---|---|---|---|
| [OI-1](#oi-1) | 2026-12-05 | HA, Gate Schedule | A daily event's second line is confusing | closed |
| [OI-2](#oi-2) | 2026-12-05 | HA, notifications | No notification for a vehicle entering or leaving | closed |
| [OI-3](#oi-3) | 2026-12-05 | HA, LRAN Configuration | Additional recipients need their own view | closed |
| [OI-4](#oi-4) | 2026-12-05 | HA, notifications | More messages should be able to go to additional recipients | closed |
| [OI-5](#oi-5) | 2026-12-05 | HA, notifications | An additional email recipient reports "no such email recipient" | closed |
| [OI-6](#oi-6) | 2026-12-05 | HA, reminders | The gate-open-at-night reminder needs a selectable time | closed |
| [OI-7](#oi-7) | 2026-12-05 | HA, LRAN Configuration | Large values are hard to change with − and + | closed |
| [OI-8](#oi-8) | 2026-12-05 | GateLink firmware, HA | Where are the crossing-detection timings, and are they configurable? | closed |
| [OI-9](#oi-9) | 2026-12-05 | GateLink firmware, HA | Leaving through a closed gate logs a false "did not cross" | closed |
| [OI-10](#oi-10) | 2026-12-05 | HA | Logbook bursts with one timestamp and no gate activity | closed |

## Details

**OI-1 to OI-6, OI-9 and OI-10 closed 2026-12-26.** The operator confirmed each fix in use
(WD-5 of the [wind-down plan](LRAN-Wind-Down-Plan.md)). `60d8fe4` built
OI-1 to OI-6, `f9fdb64` records OI-9's quiet time, and `87dbf58` built OI-10's.

**OI-1 to OI-7 reached production on 2026-12-05**, by file copy and a reload. The new selectors
were seeded then: both vehicle messages at Normal, and the night check at 21:00.

### OI-1

**Raised by the operator.** In Gate Schedule's list, a daily event's second line read
`Daily · next Fri, Dec 5, 9:00 AM`. Asked for: `Daily : Next Event : <day, date, time>`.

**Fix built.** `ha/www/gate-schedule-card.js` writes the line as asked. A one-time event's line
is unchanged.

### OI-2

**Raised by the operator.** Add a notification for *Vehicle entered* and *Vehicle exited*.

**Fix built.** Two new messages, `vehicle_entered` and `vehicle_exited`, each with a level
selector on LRAN Configuration's *Notification* view. `lran_4_count_traversal` sends one when a
detection's follow-up names a direction (spec §7.3). A crossing with no direction, or one made
while the gate is held open, sends neither: the held-open alert already covers the second.
They start at Normal, which pushes.

### OI-3

**Raised by the operator.** Move *Additional recipients*, its explanation and *Send to
additional recipients* to a view of their own, with a short tab label.

**Fix built.** LRAN Configuration has a *Recipients* view holding the three cards.

### OI-4

**Raised by the operator.** Let these go to additional recipients: *Scheduled gate event failed*,
*Scheduled gate event ran*, *Vehicle entered*, *Vehicle exited*.

**Fix built.** Each has an `input_boolean.lran_additional_<message>` switch on the *Recipients*
view. The level still applies to everyone: *Scheduled gate event ran* defaults to Low, which
logs only, so it reaches nobody's phone until its level is Normal or above.

### OI-5

**Raised by the operator.** `Pamela` was entered under *Additional emails*, and the card
reported no such email recipient. Entering her address did not work either.

**Cause.** The list took the recipient's *entity ID*, without `notify.`. The SMTP integration
names her recipient entity `notify.mc_ha_email_pamela`, so the field needed
`mc_ha_email_pamela`. Neither her name nor her address matched a notify entity. *Additional
devices* had the same trap: `PmmiPhone14` would have called `notify.PmmiPhone14`, which does not
exist, in place of `notify.mobile_app_pmmiphone14`.

**Fix built.** `sensor.lran_additional_recipients` resolves each entry. An email entry matches a
notify entity by entity ID, by its name, or by the last words of its name, so `Pamela` finds
*MC HA Email Pamela*. A device entry may be the Companion app's device name, so `PmmiPhone14`
becomes `mobile_app_pmmiphone14`. Entries that match nothing are listed on the view. An email
address still cannot be entered, because a recipient entity does not expose its address.

### OI-6

**Raised by the operator.** Under *GateLink thresholds*, add a time for the gate-open-at-night
reminder.

**Fix built.** `input_datetime.lran_open_at_night_time` replaces the trigger an hour after
sunset. It is seeded at 21:00 on the first start after the change.

### OI-7

**Raised by the operator.** LRAN Configuration's numbers show − and + only, which is no use for a
change of thousands, such as a value in milliseconds.

**First fix, 2026-12-05: did not work.** Every helpers card holding a number set Fluvy's
`number_control: entry`. The operator saw no way to type a value in the Mac or iOS app, and
*Crossing: quiet time*, at 25000 ms, still moved 1 ms per press. Fluvy 1.27.2's source shows why:
the card works out every number row's field together, and if one does not fit beside its name,
every row falls back. The 1 ms comes from the entity: discovery gives GateLink's timings no
`step`.

**Second fix, built the same day.** Each card holding a number is HA's own `entities` card.
GateLink's numbers are in box mode, and that card draws a box-mode number as a text field, so a
value is typed in place. There is no − or +. These cards are drawn in HA's style rather than
Fluvy's.

**Closed 2026-12-05.** The operator typed a value in place, in the Companion app.

### OI-8

**Raised by the operator.** Where are the timing thresholds for crossing detection, and can they
be changed?

**Answer.** Detection runs in GateLink's firmware (`detect.cpp`; GateLink PRD R-3.2.3e and
R-3.2.3f). Both timings are runtime configuration, on LRAN Configuration's *GateLink* view under
*Gate and relay*:

| Entity | Default | What it does |
|---|---|---|
| `number.gatelink_detect_sequence_window_ms` | 60000 | The longest a detection waits for the second sensor |
| `number.gatelink_detect_sequence_idle_ms` | 10000 | How long both sensors must be clear before a one-sensor detection ends as a partial, and before a new detection can start after a crossing |

Their rows now read *Crossing: time limit* and *Crossing: quiet time*.

### OI-9

**Raised by the operator.** Leaving with the gate closed, the car passes the exit wand and waits
for the gate. Detection reports a vehicle that did not leave, then the real exit once the car
goes through. It should not report the first until the gate has had time to open.

**Cause, from the 2026-12-04 18:15 exit.** The exit wand opened the gate at 18:15:44 and
GateLink sent the detection's first event. EXIT cleared a few seconds later while the car waited.
At 18:15:57, after `detect_sequence_idle_ms` of quiet, GateLink sent the follow-up with no
direction and `gate_state` `moving`: a partial. The gate read open at 18:16:04, and the car's
pass over EXIT and SAFETY began a second detection, which resolved as an exit. The gate took
about 19 s to open, longer than the 10 s quiet time.

**Options, for the operator.**

1. **Raise `detect_sequence_idle_ms` to about 25000.** No reflash. The cost is R-3.2.3f's: a
   second vehicle within 25 s of a crossing is not counted, and a real partial is reported 25 s
   after the sensors clear.
2. **Firmware: do not end a detection as partial while the gate is moving.** The quiet time
   would count from the gate stopping, still capped by `detect_sequence_window_ms`. This option is
   the behaviour asked for, and needs a PRD change and a USB reflash at the gate.
3. **HA only: hold a partial reported while the gate was moving,** and fold it into the next
   crossing. The crossing log is a long template, and this adds a third state to it.

No vehicle notification fires for the partial: OI-2's messages need a direction.

**Fix built: option 1, by operator choice, 2026-12-05.** `number.gatelink_detect_sequence_idle_ms`
was set to 25000 on production, and GateLink's config state read it back. The next exit
through a closed gate is the check. Option 2 stays open if a 25 s quiet time costs too much.

### OI-10

**Raised by the operator.** The logbook shows bursts of entries sharing one timestamp, at
9:49:57 AM, 9:54:16 AM and 10:54:52 AM on 2026-12-04, with no traffic and the gate shut.

**Cause.** Each is a Home Assistant restart. HA stopped at 09:49:25, 09:53:56 and 10:54:11 (the
first two for the ha-mcp component's update). At each start the MQTT entities read `unknown`
until the broker's retained messages arrived, then took their states back in the same second.
The logbook records each of those changes. Nothing came from GateLink or the gate.

**All three restarts were maintenance.** The Supervisor log has 09:49 as Core's update from
2026.11.3 to 2026.12.0. The operator installed the ha-mcp component's update at 09:52, and HA
restarted at 09:53. At 10:54 an account that is not a person on this install, most likely ha-mcp,
restarted HA after a backup, a minute after the MC Gate dashboard's merge.

**Fix built, by operator request: keep the bursts off the Events logbook.** The card listed the
gate's entities, so it showed every change the logbook recorded. `lran_4_event_log` now copies
each change between two real states to the logbook under `script.lran_notify`, and the card lists
only that. A change to or from `unknown` or `unavailable` is left out: that is a restart or an
outage, which the online sensors and the offline alerts record. Entries from before the change are
under the entities themselves and no longer show on the card. HA's own Logbook page still shows
the bursts, because HA's logbook settings can exclude an entity but not a state.

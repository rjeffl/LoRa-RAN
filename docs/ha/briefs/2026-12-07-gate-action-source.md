# Gate action source in the Events logbook — 2026-12-07

**Document:** `LRAN-HA-Gate-Action-Source-Brief-2026-12-07`
**Status:** **Built.** Recommendations 1 to 4 reached production on 2026-12-07, as
`lran_4_event_log`, `lran_4_gate_command` and `sensor.lran_event_log` in `ha/packages/lran/`.
The brief as written proposed changes to
`lran_4_event_log` in `ha/packages/lran/reports.yaml` and to the Events logbook card, a
new automation and `input_text` that record who sent each gate command, and two
`input_number` helpers for the auto-close comparison. The operator settled the questions
the brief raised on 2026-12-07, except what the controller does when the safety loop
clears.
**Prepared from:** the production logbook for 2026-12-07 07:11 and 09:00, the live
`/config/packages/lran/` files, Protocol Specification §8.4 and §8.5,
`firmware/gatelink/src/gate_state.cpp`, the operator's description of the remote, keypad
and controller, and the production history of `sensor.gatelink_gate` and
`binary_sensor.gatelink_safety_loop` from 2026-11-07 to 2026-12-07
**Corrected 2026-12-07:** a review against `gate_state.cpp` found that GateLink reports a
remote hold directly, as `hold_source` = `MANUAL`, and names a cause only for an opening.
The operator then described what the remote and keypad can do. The sources, the
auto-close inference and the recommendations are revised to match, and *Recommendation 4*
is new. A later revision the same day replaced the mirrored auto-close timer with a
comparison HA makes when a close begins, and set the auto-close time from the history.
Earlier versions are in this file's git history.

## Goal

The Events logbook should tell the operator what happened at the gate, what caused it
and, where HA knows, who started it, with as much certainty as the evidence allows. Each
entry should make sense on its own. An entry that reads `On`, `Off` or `started` does not.

## What the logbook shows today

On 2026-12-07 at 07:11, Pamela held the gate open from the HA app. The Events view showed
three entries:

```
GateLink Gate: moving
GateLink Held open: On
GateLink Gate: open_held
```

Nothing in them says that the hold came from HA, or from Pamela. `moving` and `open_held`
are raw state values, because `state_translated` has no translation for them.

At 09:00 the gate schedule's Open - Hold event ran, found the gate already held and
skipped. HA's activity log held 20 entries for it, by the operator's count. The Events view showed four:

```
LRAN notify: started
LRAN notify: on
LRAN: Scheduled gate event skipped: The scheduled Open - Hold did not run: the gate was
      already in that state. The gate is Open and holding.
LRAN notify: off
```

Only the third entry carries information. The other three record `script.lran_notify`
running. The Events card shows every entry for `script.lran_notify`, so each alert or
schedule message that runs the script brings three entries about the script with it. At
07:11, `lran_4_event_log` called `logbook.log` without running the script, so no such
entries appeared.

## The sources

The gate is commanded from four places. The operator described the remote and keypad on
2026-12-07:

- **The remote** has three actions programmed into the controller: (1) open with
  auto-close, (2) Open & Lock, and (3) Unlock & Close.
- **The keypad** can only open with auto-close, or assert FIRE.
- **While the gate is held open,** remote actions 1 and 2 and the keypad's open have no
  effect. FIRE can be asserted, but the gate state does not change.

GateLink sees every remote and keypad action as one it did not produce. As GateLink is
wired to the gate controller, remote action 1 and the keypad's open reach it the same way,
so GateLink cannot tell them apart. The log names them together as `remote/keypad`
(operator, 2026-12-07). Separating them would need a wiring change and a new §8.5 value.
Of the remote and the keypad, only the remote can hold or close the gate, so a hold or a
close from outside HA, other than FIRE and auto-close, is named `by remote`. That naming assumes the remote and keypad are the only manual inputs. §8.4
also lists a keyswitch and a panel under `MANUAL`, and fitting either would make
`by remote` wrong for a hold.

| Action | Source | How HA knows it | Log text |
|---|---|---|---|
| Opening | HA | `movement_cause` = `LRAN_COMMAND` | `by HA (<first name>)`, `by HA (schedule)` or `by HA (automation)` |
| Opening | Exit wand | `movement_cause` = `EXIT_WAND` | `by exit wand` |
| Opening | Keypad FIRE code | `movement_cause` = `KEYPAD_FIRE` | `by keypad (FIRE)` |
| Opening with auto-close | Remote action 1 or keypad | `movement_cause` = `EXTERNAL_MOMENTARY` | `by remote/keypad` |
| Hold | HA | `hold_source` = `LRAN` | `by HA (...)`, as above |
| Hold | Keypad FIRE code | `hold_source` = `KEYPAD_FIRE` | `by keypad (FIRE)` |
| Hold | Remote action 2 | `hold_source` = `MANUAL` (an opening hold also has `movement_cause` = `MANUAL_HOLD`) | `by remote` |
| Close or hold release | HA | The command record in *Recommendation 3* | `by HA (...)`, as above |
| Close | Auto-close | The inference under *Auto-close* | `by auto-close` |
| Close or hold release | Remote action 3 | No HA command, and not auto-close | `by remote` |
| Re-open while closing | Safety loop | The detection under *The safety loop* | `by safety loop` |

GateLink reports the first seven rows itself, in `movement_cause` (§8.5) and
`hold_source` (§8.4). HA has both, as `sensor.gatelink_movement_cause` and
`sensor.gatelink_hold_source`. HA has to work out the last four. `gate_state.cpp` sets
`movement_cause` only when the gate leaves `closed`, or when an opening whose cause was not
yet known settles open. A close, a hold release and a re-open while closing leave it at
the value from the last opening.

Of the two loops, only the exit wand can open a closed gate. The safety loop cannot.

### The safety loop

The safety loop (`binary_sensor.gatelink_safety_loop`) acts only on a gate that is open or
closing (operator, 2026-12-07):

- **While it is active,** it keeps an open gate from closing. The operator once parked a
  vehicle on the loop during the countdown and saw the timer on the 1050's display stop.
- **If it becomes active while the gate is closing,** the gate re-opens. Log the re-open
  `by safety loop`.
- **When it clears,** the controller's behavior is not confirmed. *Auto-close* gives the
  evidence.

A re-open does not pass through `closed`, so it gets no new `movement_cause`. HA can detect
it instead: the gate goes from open to `moving` and back to open without reaching
`closed`, while the safety loop is active. The operator expects the controller to restart
the auto-close countdown after a re-open, so that the gate does not close on a vehicle
that is still moving. That is not confirmed either.

### Auto-close

GateLink does not report an auto-close. It reads the controller's OPEN and MOVING outputs,
and both stay on through the countdown (`open_countdown`). When the countdown ends, OPEN
drops and the gate reads `moving`. Remote action 3 from `open_countdown` produces the same
sequence, so HA has to tell the two apart by timing.

HA needs no timer of its own for that. When a close from `open_countdown` begins with no
HA command, HA compares how long the gate was in `open_countdown` with the controller's
auto-close time. Both state changes reach HA by the same LoRa and MQTT path, so a fixed
delivery delay drops out of the comparison. A re-open starts a new `open_countdown`, so
the comparison measures from the latest one.

The controller's auto-close time is 15 s. The operator replaced the 1050 board around
2026-11-22 to 2026-11-24 and set it then. Before that it was 10 s: seven closes on
2026-11-19 to 2026-11-21 came 9.2 to 9.9 s after `open_countdown` began. The closes since
the board change are:

| Date and time | `open_countdown` to `moving` | Safety loop |
|---|---|---|
| 2026-11-24 15:06 | 15.3 s | Not reported |
| 2026-11-24 17:01 | 14.7 s | Not reported |
| 2026-11-27 12:51 | 13.2 s | Not reported |
| 2026-12-03 17:11 | 15.9 s | Off |
| 2026-12-04 18:16 | 12.9 s | On from 0.6 s before the countdown; cleared in the same report as the close began |
| 2026-12-04 19:06 | 15.0 s | On from the start of the countdown; cleared in the same report as the close began |

The safety loop reported no activity before 2026-12-03, so whether a vehicle was on it
during the November closes is not known. The closes of 2026-12-01 are left out: the v2
GateLink was on the bench then, connected to the production HA.

The two closes on 2026-12-04 suggest that the controller closes when the loop clears. On
both, the gate started closing in the same GateLink report as the loop cleared. At 18:16
that was 12.9 s into a 15 s countdown, so the timer had neither run out nor stopped and
resumed. If it had stopped and resumed, the close would have come about 15 s after the loop
cleared. The display the operator saw stop fits this too: the timer can stop while the
loop is active and the controller can still close when the loop clears. Two closes are
not enough to settle it. The 1050's settings, or a test with a vehicle on the loop, would.

Until that is settled, HA classifies a close from `open_countdown` with no HA command
like this:

- **The safety loop cleared within 1 s before the close began:** the controller closed
  after a vehicle cleared the loop. Log `by auto-close, after the safety loop cleared`.
- **Otherwise, 14 to 16 s after `open_countdown` began:** log `by auto-close`.
- **Otherwise, earlier than 14 s:** remote action 3 closed it. Log `by remote`.
- **Otherwise, later than 16 s:** nothing explains it. Log the close with no source rather
  than guess.

The auto-close time and the 1 s tolerance belong in `input_number` helpers, so a change at
the controller needs no edit to the package. The tolerance comes from the three closes with
no loop activity known to be involved, which fell 14.7 to 15.9 s after the countdown began.
The 2026-11-27 close, at 13.2 s, would be logged `by remote`. It may have been a remote
close, or a vehicle on a loop GateLink could not yet see.

An earlier version also inferred a remote hold when the countdown ran out and the gate did
not move. That inference is not needed. A remote hold on an `open_countdown` gate changes
the gate to `open_held`, and GateLink reports it with `hold_source` = `MANUAL` once the
hold confirms.

## Recommendation

### 1. Put the source on the entry that settles the action

Write the source on the entry for the state the action settled in (`open_held`,
`open_countdown` or `closed`), not on `moving`. §8.5 derives the cause from inputs and
timing, and `MANUAL_HOLD` is known only once the gate "settles to open+held". The cause is
not final while the gate is still moving.

The separate `GateLink Held open: On` entry repeats the settled state, so it can be dropped.

### 2. Log the source on every action, not only when it changes

`lran_4_event_log` triggers on `sensor.gatelink_movement_cause` changing. Two actions in a
row from the same source leave the sensor unchanged, so the second writes no entry. On
2026-12-07 the sensor had read `lran_command` since 2026-12-05 09:00, and the 07:11 hold
added nothing for it. Read the cause when the gate entry is written, rather than logging it
as an entry of its own. The gate state and the cause arrive in the same
`lran/gatelink/gate/state` message, so the cause should already be current when the gate
entry is written. Confirm that once on the sandbox.

### 3. Record who sent each HA command

GateLink cannot know the person, and the state changes HA receives back over MQTT do not
carry the user who asked. Only the command does: Pamela's `switch.turn_on` at 07:11:24
carried her HA user ID.

Store the sender of each gate command, with the time, in an `input_text`:

- **A person:** an automation that triggers on `call_service` for
  `switch.gatelink_hold_gate_open` and `cover.gatelink_gate` stores the first word of the
  `person` entity's name whose `user_id` matches `context.user_id`.
- **The gate schedule:** `script.lran_gate_schedule_run` stores `schedule` itself, just
  before it commands the gate. The schedule runs from the Scheduler integration
  (`switch.schedule_gate_open_2` at 09:00), not from an HA automation, and its commands
  carry no user. Writing the name in the script is simpler than tracing the command's
  context back to the Scheduler.
- **Anything else with no user:** `automation`. The operator knows of no automation other
  than the schedule that commands the gate, so this is a fallback.

The event log uses the stored name for any HA action that settles within the window after
the command: an opening with `movement_cause` = `LRAN_COMMAND`, a hold with
`hold_source` = `LRAN`, or a close or hold release. The window should be
`input_number.lran_gate_schedule_confirm_s` (default 90 s), the longest time HA already
waits for GateLink to confirm a command.

### 4. Make each entry say what happened

Each gate entry should be one readable statement: what the gate did and why. Write the
state in words, not as the raw value, and put the source on the end:

```
GateLink Gate: opened and held, by HA (Pamela)
GateLink Gate: closed, by auto-close
GateLink Gate: hold released, by remote
```

Keep the run records of `script.lran_notify` out of the Events view. Attribute the
`logbook.log` entries, from `lran_4_event_log` and from `script.lran_notify`, to a
dedicated entity whose state never changes, and point the Events card at that entity. The
09:00 event would then show one entry, the skip message.

With Recommendations 1 to 4 in place, the 07:11 and 09:00 events would read:

```
07:11:26  GateLink Gate: moving
07:11:48  GateLink Gate: opened and held, by HA (Pamela)
09:00:00  LRAN: Scheduled gate event skipped: The scheduled Open - Hold did not run: the
          gate was already in that state. The gate is Open and holding.
```

The schedule already writes its own entry each time it runs or skips, through the
`gate_schedule_ran` and `gate_schedule_skipped` messages. What it does not do today is
name itself on the gate entries its command causes. Recommendation 3 adds that, so a
scheduled open would show both the schedule's entry and a gate entry ending
`by HA (schedule)`.

## Related findings

- **Share edits not in the repository.** The production `messages.yml` held wording edits
  made directly on the share, for `vehicle_while_held`, `vehicle_entered`, `vehicle_exited`
  and `gate_schedule_ran`. They are now in the repository. *Corrected 2026-12-07:* this
  finding first also named `reports.yaml` and the `vehicle_entered` and `vehicle_exited`
  alerts. Those were compared against an out-of-date checkout, and `main` already had them.
  A later check on 2026-12-07 found `ha/packages/lran/` and `ha/dashboards/` identical to
  the share, apart from the share's own `site.yaml`.
- **A brief `Status unknown`.** At 07:11:48, `sensor.lran_gatelink_gate_status` read
  `Status unknown` for about 2 ms. `cover.gatelink_gate` had already changed to
  `open`, and `sensor.gatelink_gate` had not yet changed to `open_held`. The glitch is cosmetic,
  but it shows up in HA's full logbook.

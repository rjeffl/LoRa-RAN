# Gate action source in the Events logbook — 2026-12-07

**Document:** `LRAN-HA-Gate-Action-Source-Brief-2026-12-07`
**Status:** **Recommendation.** Nothing here is built. It proposes changes to
`lran_4_event_log` in `ha/packages/lran/reports.yaml` and to the Events logbook card, a
new automation and `input_text` that record who sent each gate command, and a new
mirrored auto-close timer. The operator settled the questions the brief raised on
2026-12-07. The recommendations wait on the operator's decision.
**Prepared from:** the production logbook for 2026-12-07 07:11 and 09:00, the live
`/config/packages/lran/` files, Protocol Specification §8.4 and §8.5,
`firmware/gatelink/src/gate_state.cpp`, and the operator's description of the remote and
keypad
**Corrected 2026-12-07:** a review against `gate_state.cpp` found that GateLink reports a
remote hold directly, as `hold_source` = `MANUAL`, and names a cause only for an opening.
The operator then described what the remote and keypad can do. The sources, the
auto-close inference and the recommendations are revised to match, and *Recommendation 4*
is new. Earlier versions are in this file's git history.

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

- **While it is active,** it keeps an open gate from closing.
- **If it becomes active while the gate is closing,** the gate re-opens. Log the re-open
  `by safety loop`.
- **When it clears,** the auto-close timer starts again from the beginning.

A re-open does not pass through `closed`, so it gets no new `movement_cause`. HA can detect
it instead: the gate goes from open to `moving` and back to open without reaching
`closed`, while the safety loop is active.

### Auto-close

The gate's own auto-close can only be inferred. The inference needs a mirrored auto-close
timer in HA, which does not exist yet. It would start when the gate enters
`open_countdown`. Its length has to match the controller's auto-close setting, which HA
does not have, so the operator would read it from the controller and set it in a helper.

A close from `open_countdown` with no HA command is either auto-close or remote action 3.
The mirrored timer tells them apart:

- **The gate starts moving when the timer expires:** the controller's auto-close closed
  it. Log `by auto-close`.
- **The gate starts moving before the timer expires:** remote action 3 closed it. Log
  `by remote`.
- **The safety loop was active during the countdown:** the controller restarted its timer
  when the loop cleared, so the mirrored timer restarts then too (operator, 2026-12-07). Without that restart, a
  later auto-close would look like a remote close.

"When the timer expires" needs a tolerance, because the mirrored timer starts when HA sees
`open_countdown`, after the controller started its own. Measure that lag before choosing
the tolerance.

An earlier version also inferred a remote hold when the timer expired and the gate did not
move. That inference is not needed. A remote hold on an `open_countdown` gate changes the
gate to `open_held`, and GateLink reports it with `hold_source` = `MANUAL` once the hold
confirms.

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

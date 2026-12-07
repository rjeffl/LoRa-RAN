# Gate action source in the Events logbook — 2026-12-07

**Document:** `LRAN-HA-Gate-Action-Source-Brief-2026-12-07`
**Status:** **Recommendation.** Nothing here is built. It proposes a change to
`lran_4_event_log` in `ha/packages/lran/reports.yaml`, a new automation and `input_text`
that capture who sent each gate command, and a new mirrored auto-close timer. The operator
settled the keypad and auto-close questions on 2026-12-07. The rest waits on the operator's
decision, and the questions under *Open questions* need answers before anything is built.
**Prepared from:** the production logbook for 2026-12-07 07:11 and 09:00, the live
`/config/packages/lran/` files, Protocol Specification §8.4 and §8.5, and
`firmware/gatelink/src/gate_state.cpp`
**Corrected 2026-12-07:** a review against `gate_state.cpp` found that GateLink reports a
remote hold directly, as `hold_source` = `MANUAL`, and names a cause only for an opening.
The sources table, the auto-close inference, Recommendations 1 and 3 and the status line
are revised to match. Earlier versions are in this file's git history.

## Summary

Every gate action in the LRAN Events logbook should name its source. When the source is
HA, the entry should also name the person, by first name. Today the logbook shows that the
gate moved and how it settled, but not why or who started it.

On 2026-12-07 at 07:11, Pamela held the gate open from the HA app. The Events view showed
three entries:

```
GateLink Gate: moving
GateLink Held open: On
GateLink Gate: open_held
```

Nothing in them says that the hold came from HA, or from Pamela.

## The sources

The gate has four sources of action. GateLink reports each of them for an opening, in
`movement_cause` (§8.5), and for a hold, in `hold_source` (§8.4). HA has both, as
`sensor.gatelink_movement_cause` and `sensor.gatelink_hold_source`.

| Source | Opening (`movement_cause`) | Hold (`hold_source`) | Log text |
|---|---|---|---|
| LRAN, through HA | `LRAN_COMMAND` | `LRAN` | `by HA (<first name>)`, `by HA (schedule)` or `by HA (automation)` |
| Exit wand | `EXIT_WAND` | — | `by exit wand` |
| Keypad FIRE code | `KEYPAD_FIRE` | `KEYPAD_FIRE` | `by keypad (FIRE)` |
| Remote or keypad | `MANUAL_HOLD` or `EXTERNAL_MOMENTARY` | `MANUAL` | `by remote/keypad` |

`MANUAL_HOLD` and `EXTERNAL_MOMENTARY` are the openings GateLink saw with no LRAN command,
exit wand or FIRE code. As GateLink is wired to the gate controller, the remote and the
keypad's ordinary code reach it the same way, so GateLink cannot tell them apart. The log
names them together as `remote/keypad` (operator, 2026-12-07). Separating them would need a
wiring change and a new §8.5 value. §8.4 defines `MANUAL` as "Handheld remote, keyswitch,
or panel", so `remote/keypad` also covers the keyswitch and the panel.

Of the two loops, only the exit wand can open a closed gate. The safety loop cannot.

### What GateLink does not report

GateLink names a cause only for an opening. `gate_state.cpp` sets `movement_cause` when the
gate leaves `closed`, or when an opening whose cause was not yet known settles open. A
close, a hold release and a re-open during closing leave `movement_cause` at the value from
the last opening. HA has to name the source of those actions itself:

- **From HA:** the command capture in Recommendation 3.
- **Auto-close:** the inference under *Auto-close*.
- **Safety loop re-open:** the detection under *The safety loop*.
- **Anything else:** no source HA can name. See *Open questions*.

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

The gate's own auto-close is another reason for movement, and it can only be inferred. The
inference needs a mirrored auto-close timer in HA, which does not exist yet. It would start
when the gate enters `open_countdown`. Its length has to match the controller's auto-close
setting, which HA does not have, so the operator would read it from the controller and set
it in a helper.

The inference runs when the mirrored auto-close timer expires (operator, 2026-12-07):

- **The gate starts moving:** the controller's auto-close closed it. Log `by auto-close`.
- **The safety loop was active during the countdown:** the controller restarted its timer
  when the loop cleared, so the mirrored timer restarts then too, and the inference waits
  for it to expire again. Without that restart, the inference would run early.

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

For an opening or a hold, the source comes from `movement_cause` or `hold_source`. For a
close or a hold release, it comes from the command capture, the auto-close inference or
the safety loop detection, because `movement_cause` still describes the last opening.

The 07:11 example would then read:

```
GateLink Gate: moving
GateLink Gate: open and held, by HA (Pamela)
```

The separate `GateLink Held open: On` entry repeats the settled state, so it can be dropped.

### 2. Log the source on every action, not only when it changes

`lran_4_event_log` triggers on `sensor.gatelink_movement_cause` changing. Two actions in a
row from the same source leave the sensor unchanged, so the second writes no entry. On
2026-12-07 the sensor had read `lran_command` since 2026-12-05 09:00, and the 07:11 hold
added nothing for it. Read the cause when the gate entry is written, rather than logging it
as an entry of its own. The gate state and the cause arrive in the same
`lran/gatelink/gate/state` message, so the cause should already be current when the gate
entry is written. Confirm that once on the sandbox.

### 3. Capture the person when HA sends the command

GateLink cannot know the person, and the state changes HA receives back over MQTT do not
carry the user who asked. Only the command does: Pamela's `switch.turn_on` at 07:11:24
carried her HA user ID.

Add an automation that triggers on `call_service` for `switch.gatelink_hold_gate_open` and
`cover.gatelink_gate`. It stores who sent the command, with the time, in an `input_text`:

- **A person:** the first word of the `person` entity's name whose `user_id` matches
  `context.user_id`.
- **No user, from the gate schedule:** `schedule`.
- **No user, from anything else:** `automation`.

The event log uses that name when the action is HA's and the command is recent enough:

- an opening with `movement_cause` = `LRAN_COMMAND`
- a hold with `hold_source` = `LRAN`
- a close or a hold release that settles within the window after a captured command

The window should be `input_number.lran_gate_schedule_confirm_s` (default 90 s), the
longest time HA already waits for GateLink to confirm a command.

## Open questions

- **A close or release from outside HA.** A remote can close the gate or release a hold,
  and GateLink reports no cause for either. What should the log say when no HA command was
  captured and the auto-close inference does not apply?
- **Schedule or automation.** A `call_service` event carries `context.parent_id`, not the
  ID of the automation that sent it. Telling the gate schedule from other automations needs
  a way to match that parent context to the schedule's run, which this brief does not yet
  give.
- **Scripts.** When a person runs a script that commands the gate, check whether the
  command's context still carries that person's `user_id`.

## Related findings

- **Share edits not in the repository.** The production `messages.yml` held wording edits
  made directly on the share, for `vehicle_while_held`, `vehicle_entered`, `vehicle_exited`
  and `gate_schedule_ran`. They are now in the repository. *Corrected 2026-12-07:* this
  finding first also named `reports.yaml` and the `vehicle_entered` and `vehicle_exited`
  alerts. Those were compared against an out-of-date checkout, and `main` already had them.
- **A brief `Status unknown`.** At 07:11:48, `sensor.lran_gatelink_gate_status` read
  `Status unknown` for about 2 ms. `cover.gatelink_gate` had already changed to
  `open`, and `sensor.gatelink_gate` had not yet changed to `open_held`. The glitch is cosmetic,
  but it shows up in HA's full logbook.

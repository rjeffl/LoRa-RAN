# Gate action source in the Events logbook — 2026-12-07

**Document:** `LRAN-HA-Gate-Action-Source-Brief-2026-12-07`
**Status:** **Recommendation.** Nothing here is built. It proposes a change to
`lran_4_event_log` in `ha/packages/lran/reports.yaml`. The operator settled the keypad and
auto-close questions on 2026-12-07; the rest waits on the operator's decision.
**Prepared from:** the production logbook for 2026-12-07 07:11 and 09:00, the live
`/config/packages/lran/` files, and Protocol Specification §8.4 and §8.5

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

The gate has four sources of action. GateLink reports the first three directly, in
`movement_cause` (§8.5) and `hold_source` (§8.4).

| Source | How HA knows it | Log text |
|---|---|---|
| LRAN, through HA | `movement_cause` = `LRAN_COMMAND`, `hold_source` = `LRAN` | `by HA (<first name>)`, `by HA (schedule)` or `by HA (automation)` |
| Exit wand | `movement_cause` = `EXIT_WAND` | `by exit wand` |
| Keypad FIRE code | `movement_cause` = `KEYPAD_FIRE`, `hold_source` = `KEYPAD_FIRE` | `by keypad (FIRE)` |
| Remote or keypad | By inference: `MANUAL_HOLD` or `EXTERNAL_MOMENTARY`, with no LRAN command | `by remote/keypad` |

As GateLink is wired to the gate controller, the remote and the keypad's ordinary code
reach it the same way, so GateLink cannot tell them apart. The log names them together as
`remote/keypad` (operator, 2026-12-07). Separating them would need a wiring change and a
new §8.5 value.

Of the two loops, only the exit wand can open a closed gate. The safety loop cannot.

### The safety loop

The safety loop (`binary_sensor.gatelink_safety_loop`) acts only on a gate that is open or
closing (operator, 2026-12-07):

- **While it is active,** it keeps an open gate from closing.
- **If it becomes active while the gate is closing,** the gate re-opens. Log the re-open
  `by safety loop`.
- **When it clears,** the auto-close timer starts again from the beginning.

### Auto-close and remote holds

The gate's own auto-close is another reason for movement, and it can only be inferred. The
inference runs when the mirrored auto-close timer expires (operator, 2026-12-07):

- **The gate starts moving:** the controller's auto-close closed it. Log `by auto-close`.
- **The gate does not start moving, and the safety loop
  (`binary_sensor.gatelink_safety_loop`) is not active:** a remote commanded the gate
  to the open-hold state. Log the hold `by remote/keypad`.
- **The safety loop was active during the countdown:** the controller restarted its timer
  when the loop cleared, so the mirrored timer restarts then too, and the inference waits
  for it to expire again. Without that restart, the inference would run early and log a
  remote hold that never happened.

## Recommendation

### 1. Put the source on the entry that settles the action

Write the source on the entry for the state the action settled in (`open_held`,
`open_countdown` or `closed`), not on `moving`. §8.5 derives the cause from inputs and
timing, and `MANUAL_HOLD` is known only once the gate "settles to open+held". The cause is
not final while the gate is still moving.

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
as an entry of its own.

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

The event log uses that name when the cause is `LRAN_COMMAND` and the command is recent
enough. The window should be `input_number.lran_gate_schedule_confirm_s` (default 90 s),
the longest time HA already waits for GateLink to confirm a command.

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

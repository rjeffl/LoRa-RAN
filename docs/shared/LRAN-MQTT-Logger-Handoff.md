# LRAN — MQTT logger handoff

> **Closed 2026-12-27.** The logger runs on MCServerMini, and WD-7 is done
> ([GateLink log, 2026-12-27](../gatelink/engineering-log.md)). The text below is kept as written on 2026-12-26. To
> operate or reinstall the logger, use [`tools/bench/README.md`](../../tools/bench/README.md).

**Written 2026-12-26 for a Claude session on MCServerMini.** The task is to install the always-on MQTT logger there, which
closes [WD-7](./LRAN-Wind-Down-Plan.md#wd-7). MCServerMini has the Claude app and a clone of this repository.

## Prompt

Open a session in the clone on MCServerMini and paste this:

```text
Continue from docs/shared/LRAN-MQTT-Logger-Handoff.md: install the MQTT logger on this Mac.

Pull main first. Work through the handoff's steps, and give me each sudo command to run myself.
Never print a value from secrets.h or mqtt.h. Don't publish to the broker: it is production's,
and the gate is live. When the log is growing, tell me what you checked, and leave WD-7 open
until the check on the next day.
```

## What the logger is

| Item | Value |
|---|---|
| Program | `tools/bench/bench.py run --mqtt --daily`, which only subscribes to `lran/#` unless something writes to its control file |
| Runs as | the launchd daemon `org.lran.mqtt-logger`, from `tools/bench/org.lran.mqtt-logger.plist`, under the operator's account |
| Installed in | `/usr/local/lran-logger/`, mode 700. It holds copies, so a `git pull` does not change the running logger |
| Credentials | `/usr/local/lran-logger/mqtt.h`, mode 600: the four `MQTT_*` lines of the production `secrets.h`, and nothing else |
| Logs | `/usr/local/lran-logger/log/bench-<date>.log`, one per local day, about 5 MB each. Nothing deletes them |
| Broker | production's, at 192.168.2.24 |

## Steps

[`tools/bench/README.md`](../../tools/bench/README.md), *The always-on MQTT logger*, has the commands. On MCServerMini:

1. **Check for an earlier logger.** Run `pgrep -fl bench.py`, and look for `~/lran-soak/2026-11-12-gate/`. If that folder
   exists, this is the Mac the records call "the HA host Mac". Say so in the log entry, and keep the folder.
2. **Get the credentials.** If this clone has a `secrets.h`, confirm that its `MQTT_HOST` is 192.168.2.24 without printing
   the other fields, and make the kit here with the README's step 1. If it has none, the operator makes the kit on the
   laptop and sends it by AirDrop (steps 1 and 2).
3. **Install it** with the README's steps 3 and 4, with `K` set to the kit's folder. The operator runs the `sudo` commands.
4. **Check it** with step 5. Today's file should show `<connected, subscribed lran/#>` and then new `lran/gatelink/node/state`
   lines without `<retained>`.
5. **Delete the kit**, which holds the broker password.

If the log repeats `No route to host`, read the GateLink engineering log's WD-7 entry of 2026-12-26 before changing anything.
The daemon was meant to avoid one possible cause, so that error would rule the cause out.

## To close WD-7

On the day after the install, confirm that a second `bench-<date>.log` exists and is growing. Then, on a branch with a PR:

- Set WD-7 to `done` in the wind-down plan, with the date.
- Add a dated entry to `docs/gatelink/engineering-log.md`.
- Remove the logger's line from *Open* in `docs/gatelink/HANDOFF.md`.
- Mark this handoff closed at the top, with the date.

The reminder in [WD-17](./LRAN-Wind-Down-Plan.md#wd-17) then covers checking that the logger still writes.

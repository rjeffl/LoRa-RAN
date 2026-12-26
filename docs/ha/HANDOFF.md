# `ha` — session handoff

**Written 2026-10-25, at the end of the session that did H0 and H1 and started this file.
Revised 2026-10-26 for the dev flow through ha-mcp, and again on 2026-10-26 at the end of
H3, when ha-mcp's dashboard screenshots came into use, on 2026-10-26 after the alert
levels and the message catalog, on 2026-10-27 at the end of H5, on 2026-10-28 at the
end of H4b, on 2026-10-28 after the bench checks, on 2026-10-30 after the operator
chose Fluvy (task H11), on 2026-10-30 at the end of H11, on 2026-10-30 after the
Fluvy port review, on 2026-11-01 at the end of the dashboard rework (task H12), and on 2026-11-01 after
LRAN Configuration's views and the additional recipients, and on 2026-11-02 after R-6.4c's morning
read, for H12's post-soak checks, on 2026-11-02 at the end of H12, on 2026-11-02 when tier 5 was parked, on 2026-11-02 for the boots chart, and on 2026-11-02 at the end of H10's steps 2 to 5, on 2026-11-02 after the email and press-flash cleanup, and on 2026-11-02 for the dry-run switch, and on 2026-11-02 after it reached production, and on 2026-11-21 for the scheduled gate events' sandbox review, and again after it, and on 2026-12-05 after the first open issues.**

> **This file goes stale, and it is rewritten rather than annotated.** It records *session
> state and next actions*, nothing else. That is what separates it from the engineering
> log, which is a dated record and is only ever appended to. Where this file disagrees with
> the documents below, they win — check the log's last entry against the date above before
> trusting anything here.

## Start here

> **The project is winding down to a dormant state (operator, 2026-12-21).** Start each
> wind-down session from [`LRAN-Wind-Down-Plan`](../shared/LRAN-Wind-Down-Plan.md), and open
> it with `Continue from docs/shared/LRAN-Wind-Down-Plan.md: WD-<n>.` The plan's tasks,
> WD-1 to WD-23, include rewriting this section for dormancy (WD-8). The queue below predates
> the plan. On 2026-12-26 the operator accepted H10 step 6 and closed the open issues, and
> production read email and the schedule's master switch on (WD-3 to WD-5). Those rows below are done.

**A session does one task group, and reads only what that task needs.** Open it with one
of these lines, then read this section and the sections the table names:

```text
Continue from docs/ha/HANDOFF.md: H10 step 6.
```

The plan is [`LRAN-HA-Integration-Implementation-Plan`](../shared/LRAN-HA-Integration-Implementation-Plan.md),
cited below as *plan*. H4, H4b, H5, H6, H7, H9, H11 and H12 are done. H8 is parked (plan §9.5). H10's
steps 2 to 5 ran on production on 2026-11-02. Step 6 waits for GL8 at the gate, and step 7 for the
operator. Production has the email, press-flash and dry-run switch changes, and scheduled gate
events since 2026-11-21. Both installs run the
`input_mask` change for D92 (GateLink PRD R-3.5l, D90), ported to production on 2026-11-11.

| Task | Read |
|---|---|
| **H10, step 6** Verify tier 1 on production, as part of GL8 | *The next job* here; plan §12 and §9.1; the deployment brief's GL8 row |
| **H10, step 7** Turn on email, when the operator is ready | *The next job* here; plan §7.3 |
| **First scheduled event on production**, when the operator turns the master switch on | *The next job* here; plan §9.6 and §8.5 |
| **An open issue**, by its number | Its entry in [`LRAN-Open-Issues`](../shared/LRAN-Open-Issues.md), and the plan sections it names |

**The cleanup the task produced is part of the task.** Close the session by committing,
pushing and opening the PR. Merge it once the operator accepts it, then rewrite this
section and *The next job*.

## The next job, in one place

**Issues raised in use now go in [`LRAN-Open-Issues`](../shared/LRAN-Open-Issues.md)** (from
2026-12-05). OI-1 to OI-10 are built on production, and OI-7 and OI-8 are closed. Three wait on use:
OI-9's 25 s quiet time on the next closed-gate exit, OI-10's logbook on the next HA restart, and
the operator's look at OI-1 to OI-6. The Events logbook lists only `sensor.lran_event_log` from
2026-12-07, and each gate entry names its source
([brief](briefs/2026-12-07-gate-action-source.md)). Entries written before then no longer show
there. HA commands were seen logged correctly on 2026-12-07. The remote, keypad, exit wand,
auto-close timing, a safety-loop re-open and the schedule have not been seen yet.

**Scheduled gate events are on production (2026-11-21), with the master switch off.** No event
has run there. The operator checked the card in the Mac and iPhone Companion apps. The
engineering log's last two 2026-11-21 entries record the port and the Mac app's crash on the time
field, which the card's three time dropdowns fixed. Both installs serve the card at `?v=2`. Plan §9.6 says what the run script does
and §8.5 what the page shows. To check it, the operator opens Gate Schedule in the Companion app,
turns the master switch on in LRAN Configuration's *Gate Schedule* view, and adds a one-time event
a few minutes ahead. A Close with the gate already closed skips without sending a command, so it
is the safe first event. Raise the resource's `?v=` with each change to the card, or the
Companion app keeps the old one.

**The HACS Scheduler Card is no longer used** and can be removed from both installs. It is still
installed and registered on production. That is the operator's choice.

**The sandbox has the same set** and four schedules left from the review: a daily Close at 00:00,
*Monday open* (`repeat_type: pause`), and two one-time Opens on 2026-11-25 at 09:00. The sandbox has
no bridge, so each Close or Open there waits out its window and pushes a High failure. Delete them,
or turn the sandbox's master switch off, if that push is unwanted. A success path there needs
forced states through `~/.local/bin/ha-sandbox post states/<entity>`:
`binary_sensor.lran_gatelink_online` on, then `switch.gatelink_hold_gate_open` on or off while the
script waits. Restore them afterwards.

**Choices made without the operator, not raised in the review.** Open - Hold acts on a gate open on
its auto-close timer, not only on a closed one. A newer event replaces one still retrying. The
defaults are a 10 min window, 90 s confirmation wait and 2 attempts. Ran and skipped log only, and
a failure pushes at High.

**Seen in passing, not part of this work.** In the sandbox's screenshot of the Gate dashboard,
*Open - AutoClose* showed no subtitle. Production was not checked.

**The *Inputs and display* controls are on production (2026-11-11), and none has written a value
yet.** LRAN Configuration's GateLink view has a switch per `input_mask` bit and a `display_mode`
select (plan §8.2). They read the mask's 15 and the mode's 2 correctly. The first press is the test
that a write reaches GateLink, and it sends `config/set`.

**The `input_mask` change is on production (2026-11-11).** Four template mirrors of IN3 to IN6 read unavailable while `number.gatelink_input_mask` names their input,
and `sensor.lran_gatelink_inputs_not_sensed` lists the masked inputs (plan §7.4). The Events view's
*Gate inputs* card reads them. With GateLink's `input_mask` at 15, production's mirrors read
`unavailable` and the text sensor `IN3, IN4, IN5, IN6`. The card has not been seen rendered:
production has no screenshot engine, and the sandbox's screenshot showed HA's home page, not the
view. When input board v2.0 arrives and the mask returns to 0, the mirrors follow the raw inputs.

**Before deployment the operator turns off `lran_1_fire` and `lran_1_hard_shutdown`** (Decision
Register §3.20, D92). That is the operator's step, not this layer's.

**One leftover from the dry-run switch.** `binary_sensor.gatelink_relay_dry_run` stays on production
until an empty retained publish to `homeassistant/binary_sensor/lran_gatelink_dry_run/config` clears
it. Auto mode refused that publish, so it is the operator's. Nothing reads the sensor.

**The press flash has no recorded press on production.** Production serves the module since the
operator's restart. Turn on `switch.gatelink_relay_dry_run` before pressing a Gate tile to check it. It takes up to a
minute to read `on`, and the toggle springs back until it does.

**H10's last two steps, on production** (plan §12). Step 6 verifies tier 1 with relay dry-run on,
at the gate. Step 7 turns on `input_boolean.lran_email_enabled`, whose scripts target recipient
entities. The scripts have sent real email, but `lran_notify` has not driven them there. The second
recipient's phone has no Companion app yet, so `lran_additional_devices` waits for it.

**Check the target before every write.** `ha-sandbox` is the sandbox and `ha-prod` is production.
A Samba mount is told apart by its host, not its `/Volumes` name (*The dev flow*).

**Gate commands are live on production.** GateLink's `dry_run` read false on 2026-11-02, and the Gate
dashboard's tiles have no confirmation. Turn on `switch.gatelink_relay_dry_run` before pressing one, and check what the
relays are wired to.

**Alerts reach real devices now**: `notify.mobile_app_jbook16_m5` and
`notify.mobile_app_jliphone16`. This has not been checked alert by alert.

**A change goes straight to production while the operator is its only user** (plan §12.1,
2026-11-11). It must not break the interfaces production's devices use. Upgrades still go to the
sandbox first (*The dev flow*).

## What the last session established

- **The approach prompt is parked, as a nice-to-have for some day** (plan v0.21, §9.5; engineering
  log, 2026-11-02, tier 5). Connectivity is poor until close to the house, and the operator
  is not sure it is feasible at this time. Nothing was built.
- **Voice control is parked too**, by operator decision. Nobody asked for it, and production does not
  need it. `cover.gatelink_gate` reads exposed to Assist on the sandbox, and no spoken command has been
  tried.

- **H12 is met** (plan §11; engineering log, 2026-11-02, real crossings). Each §8.4 crossing case
  passed on real inputs. With a 4+ A load, *Gate Pier Lights* read on with `load_ma` 4300, and off
  after the PV returned. The operator saw the load go off with the PV, with no exact time.
- **R-3.2.3f changed detection** (PRD v0.29; GateLink log, 2026-11-02). After a crossing, a new
  detection waits until both sensors have been clear for `detect_sequence_idle_ms`. A second
  vehicle inside that time is not counted, and raises no second held-open alert.
- **IN4's fault was a bad 2N7000**, 200 kΩ across drain and source by the operator's meter, now
  replaced. What damaged it is not known.
- **The SOC gauge's battery icon is accepted**, viewed by the operator.
- **The hard-shutdown latch cannot be snoozed now**, by operator decision. Nobody has looked at the
  card in the frontend to confirm it offers no snooze.

- **Three bridge defects left GateLink's config numbers `unknown`, and all three are fixed**
  (bridge Impl Plan §6.7.7; engineering log, 2026-11-02). `firmware/bridge` also has a
  `heltec-sandbox` env now, which is the one to flash on this bench.
- **Fluvy's scene card ignores `tap_action`**, so Restore defaults fired with no dialog. It ran once
  at 14:35:07 on 2026-11-02 and changed no value. It is on a scenes card now (plan §8.3).
- **LRAN Configuration has GateLink, WellLink, Bridge and Notification views**, and each alert
  and reminder has a switch that also sends it to two lists of devices and emails (plan v0.19, §7.3,
  §8.2; engineering log, 2026-11-01, Configuration views). **A `site.yaml` needs
  `lran_site_email_to`**, as in `site.yaml.example`. The sandbox's writes a persistent
  notification.
- **The derived sensors keep their `LRAN GateLink` names**, because a rename would change
  their entity IDs on a fresh install (plan §8.2).

- **H12 is built and on the sandbox** (plan v0.18; engineering log, 2026-11-01). Gate is
  operation only, Vehicles is new, Temperature is its own view, and both LRAN dashboards are
  admin only. **The sandbox's `configuration.yaml` and `site.yaml` were edited by hand** to
  match plan §6 and `site.yaml.example`, so they are not a copy from the repository.
- **A confirmed crossing is what counts now**, held-open crossings included (plan §9.4).
- **H7's SOC and yield read real values** on 2026-11-01. The charts' mixed units look
  separately scaled (plan §8.3).

- **H11 is met** (plan v0.16, §8.3; engineering log, 2026-10-30, H11). Fluvy v1.11.3
  runs on the sandbox, the theme is the default and its *Scope* is `everywhere`. The
  three dashboards use Fluvy's cards, with the entity IDs unchanged, and every view
  renders. Plan §8.3 maps each card and lists the porting issues.

- **H7 is met** (engineering log, 2026-10-28, H7). The reports read long-term statistics
  through `recorder.get_statistics`; plan §9.4 states the method and its three
  approximations. `lran_notify` notes every alert for the morning report.
- **GateLink's relay dry-run is off**, by operator request.
- **`automation.trigger` runs an automation by hand.** ha-mcp's `run_actions` asks for its
  best-practices key first.
- **H6 is met** (engineering log, 2026-10-28, H6 is met). The dashboard's Close went out
  with dry-run on, and GateLink's `cmd/ack` carried `result` 16, `DRY_RUN` (spec §8.2).
  The gate state did not change.
- **`bench.py run --mqtt` reads `cmd/ack` without the bridge console.** It takes the
  broker login from `secrets.h` and never prints it, with the operator's approval. For the
  sandbox broker, pass `--secrets secrets.sandbox.h`: the root `secrets.h` is production
  from 2026-10-31. No
  serial port opens, so the bridge does not reboot. `--dir` goes before `run`.
- **Reminders carry no action, by operator choice** (plan v0.11, §3, §9.3, §9.5;
  engineering log, 2026-10-28, bench checks). A reminder is a plain push whose tap opens
  `/lran-gate`, checked on the phone. `lran_3_close_action` is gone, and `lran_notify`
  takes `url` in place of `actions`.
- **iOS does require an unlock, and Face ID gives it silently.** A tap facing the operator
  unlocked the phone with no prompt; facing away, nothing happened. The old Close gate
  action was never tried facing away.
- **H9 passes against the sandbox**, with the bridge on 760e9a3, flashed from `main`.
- **GateLink was silent after the bridge flash until the operator restarted it**, the
  second time after 2026-10-26 (GateLink handoff, *Open*).
- **The nobody-home reminder cannot fire on the sandbox**, which has no tracked person.
- **H4b's fixed return path ran** at 14:14:03 UTC on 2026-10-28 (engineering log, the
  same date). It counted 19 h 24 min from the recorded start and cleared the helper. By
  the operator's report, the return push replaced the offline push on the phone.
- **H9's check runs against the sandbox through ha-mcp** (plan v0.9, §11; engineering
  log, 2026-10-28, H9). `tools/ha/check_entities.py` reads the server's address from
  `~/.claude.json`; `--server ha-prod` will point it at production.
- **Both offline alerts fired on the soak's real shutdown** (plan v0.8, §9.1; engineering
  log, 2026-10-28, H4b). GateLink alerted at its 10-minute delay, the bridge at 5 minutes
  with no email, and a bridge outage did not re-alert GateLink. The operator saw both on
  the phone and the Mac. The GateLink return push was seen once, for a 15-minute outage.
- **The return push now counts from a start the offline alert records**, in
  `input_text.lran_gatelink_offline_since`, and fires on `on` from any state. Before, a
  bridge outage or an HA restart left a GateLink outage with no return push.

- **The seven Tier 2 health alerts are installed and verified** (plan v0.7, §9.2;
  engineering log, 2026-10-27, H5). The state alerts were driven by moving thresholds, and
  the event alerts by events injected with `ctx_id` 4294967295. Every selector now has
  `Low`, an alert with two levels is two alerts, and `lran_notify` logs a muted alert,
  marked. A Tier 2 push on the phone was not checked: the sandbox pushes to the Mac.

- **Every alert has a level selector and its text in `messages.yml`** (plan §7.5;
  engineering log, 2026-10-26, alert levels). The Maintenance dashboard's *Alerts* card
  sets `Off`, `Normal`, `High` or `Critical` per alert. `lran_notify` was verified by direct
  calls, and H4b's offline run drove two automations through it end to end. `tools/checks/ha_messages.py` is the first CI check
  that reads `ha/packages/`.

- **The four Tier 1 event alerts are installed and verified** with events injected through
  ha-mcp's `mqtt.publish`, `ctx_id` 4294967295 (engineering log, 2026-10-26, H4). The
  held-open follow-up replaces its push and sends no email; a retransmission is dropped.
  **FIRE's critical alert was seen on the phone.** V-5 holds across an HA restart. The
  offline alerts were exercised in H4b.

- **The simnodes are gone from the sandbox**, and clearing their retained discovery configs
  is what keeps them gone (engineering log, 2026-10-25).
- **`core.yaml` and `templates.yaml` are installed and pass H1's acceptance**, 22 checks.
  The run called the scripts directly. **It does not show** real SMTP, a push on the phone,
  or an event arriving over MQTT.
- **Plan v0.2 fixed two v0.1 defects**: the filter key now carries the follow-up bit, and
  net power reads the pack.
- **The Gate dashboard is installed and passes H2's acceptance** at a phone viewport, with
  every banner condition forced through HA's REST API and restored (engineering log,
  2026-10-25, H2). Plan v0.3 records the link chip as two tiles and the V sensors without a
  device class.
- **The LRAN dashboards are installed and meet H3's acceptance as far as the data goes**
  (engineering log, 2026-10-26, H3). `lran-detail` holds Power, Network and Events;
  Maintenance is `lran-maintenance`, admin only, because HA cannot gate a view. Every live
  LRAN entity is on one of the three dashboards, and every graphed entity has statistics.
  The operator confirmed the render.
- **A session can now see a dashboard rendered**, through ha-mcp's screenshot beta and the
  Puppet app (engineering log, 2026-10-26, render check). H4 and later tasks check banners
  and cards this way rather than asking the operator.

## Fluvy

Read 2026-10-30 from `acosta290/fluvy` on GitHub, its README and `docs/`. Fetch a doc with
`gh api "repos/acosta290/fluvy/contents/docs/<name>.md?ref=v1.11.3" --jq .content | base64 -d`.
Its source answers what the docs leave out, such as the alert matcher in
`packages/cards/src/alerts/match.ts`.

- **It is a HACS integration, not a HACS theme**: one install brings the theme, 63 cards,
  a settings panel and a dashboard resource. HACS lists it as `1390720234`. GPL-3.0, one
  maintainer, no network calls of its own.
- **The card mapping is plan §8.3.** Fluvy's card editors cannot save to a YAML
  dashboard, so a card is written from Fluvy's card guide, `cards.md` in its docs folder.
- **Fluvy's house settings live in HA's frontend system data**, key `fluvy`, read and
  written with `frontend/get_system_data` and `frontend/set_system_data` through
  `ha_call_service(ws_command=…)`.

## Read these, in this order

| # | Document | Why |
|---|---|---|
| 1 | **this file** | where things stand, and what to do next |
| 2 | Plan §2, §3, §6, then the task's own sections | the operator's choices and the rules every file here meets |
| 3 | [`engineering-log.md`](./engineering-log.md), latest entry | what was verified, and what was not |
| 4 | [`ha/README.md`](../../ha/README.md) | discovery: how the entities this layer reads are made |

## Where things stand

| | |
|---|---|
| Branch and merge state | **Not written here — it cannot be kept true.** Run the commands in *Git state* |
| Done | H0, H1, H2, H3, H4, H4b, H5, H6, H7, H9, H11, H12; H10's steps 2 to 5 |
| Queue | H10's steps 6 and 7. H8 is parked. Bridge tasks F1 to F5 are built (plan §5) |

```bash
python3 tools/checks/run_ci_local.py      # the checks job; ha_messages.py reads ha/packages/lran
```

### The dev flow: files over Samba, everything else through ha-mcp

**From 2026-11-11, while the operator is production's only user, a change goes straight to
production** (plan §12.1). Development is still active, so displays and notifications may change.
Three things must not break: the LRAN entity IDs and MQTT topics, production's other integrations
and devices, and the notify targets the alerts reach. Touch nothing outside `packages/lran/`,
`dashboards/lran/`, `www/lran/` and plan §6's blocks. The repository and HA backups are the way
back: copy `main`'s file to undo a copy, and take a backup with `ha_manage_backup` before a restart
or a `configuration.yaml` change. The sandbox still comes first for an HA, Fluvy or ha-mcp upgrade.

**When other users join production, this rule ends**, and changes return to the sandbox first.

**Both installs are worked through two channels.** Files go over the Samba mount, because the
repository is their source and an install takes a file copy (plan §12). Everything that asks HA something or tells
it to act goes through the ha-mcp server (app 8.7.0 on the sandbox), not the REST API with a
token. The REST flow before then needed `~/.lran_ha_token`, which only one machine had.

**Find the mount by its host before every copy.** macOS names the mounts in the order they were
made, so `/Volumes/config` is production whenever production was mounted first. On 2026-11-11 only
production was mounted, and a copy meant for the sandbox reached it (engineering log, 2026-11-11).
The operator keeps only production mounted on the Mac, so ask for the sandbox's mount when a task
needs it. Production's host is 192.168.2.24 and the sandbox's is 192.168.2.52. Before a copy,
compare the target's file with `main`'s: a difference is either a change not yet copied or an edit
made on the install, and only the first is safe to overwrite. `cp -X` skips the extended attributes the share refuses.

```bash
mount | grep 192.168.2.                      # set M to the path on the line with the host you mean
M=/Volumes/config-N
cd ha/packages/lran && cp -X core.yaml templates.yaml alerts.yaml reminders.yaml reports.yaml messages.yml "$M/packages/lran/" && cd -
cp -X ha/dashboards/*.yaml "$M/dashboards/lran/"      # a YAML dashboard reloads with the page
cp -X ha/www/press-flash.js "$M/www/lran/"            # raise ?v= on its resource, or browsers keep the old one
```

Then, through ha-mcp:

| Step | Tool |
|---|---|
| Back up production before a restart or a `configuration.yaml` change | `ha_manage_backup` |
| Check the configuration before any reload or restart | `ha_get_system_health(include="config_check")`; read `config_check.is_valid` and `errors` |
| Reload a package's templates, automations or scripts | `ha_reload_core(target=…)`, then `ha_get_state` on its sensors: none may be `restored: true` (*Traps*) |
| Restart, when a reload does not cover the change | `ha_restart(confirm=True)`, which runs the config check itself first |
| Read states, history, the error log, automation traces | `ha_get_state`, `ha_get_history`, `ha_get_logs`, `ha_get_automation_traces` |
| Read a dashboard as HA resolved it | `ha_config_get_dashboard(url_path=…)` |
| See a dashboard rendered | `ha_config_get_dashboard(url_path=…, view_path=…, include_screenshot=True)`. One 1280×800 viewport, so a low card can fall outside it |

**Do not write the LRAN dashboards with `ha_config_set_dashboard`.** It writes storage-mode
dashboards. Ours are YAML files in the repository, so a dashboard edited through ha-mcp
would not be in the repository or reach production.

**Each machine registers ha-mcp itself, at user scope, never in the repository.** The
server's address carries its secret path. On the Mac it is `ha-sandbox` in
`~/.claude.json`'s `mcpServers`, `{"type": "http", "url": "http://192.168.2.52:9584/private_…"}`.
Production's entry is `ha-prod`, at 192.168.2.24. An entry added mid-session did not load its tools
into that session. Check which one a session has loaded before it acts on anything.

## Git state — ask git, do not read it here

```bash
git fetch origin -p                            # prune deleted remote branches first
git log --oneline -1 origin/main                # where main actually is
gh pr list --state open                         # what is open, if anything
git log --branches --not --remotes --oneline    # local-only work; empty is good
```

**Run `git fetch` before trusting any of it.** Two machines push to this repository.

## Hardware state

| Device | Called here | Told apart by | Firmware / env | Stored state | Current state |
|---|---|---|---|---|---|
| Home Assistant OS VM at 192.168.2.52, with Mosquitto | the sandbox | its address, and `/config/packages/lran/site.yaml`, which is on no other install | HA 2026.10.4 | `/config` holds the installed packages and the sandbox's own `site.yaml`, the only copy of it | running. GateLink's relay dry-run is off |
| The sandbox's `/config`, shared over Samba | the mount | its host, 192.168.2.52, in `mount`. Mounted as `ha-samba-user`, at whichever `/Volumes/config` name macOS gives it | — | — | mounted on request only |
| The ha-mcp app on the sandbox | ha-mcp | port 9584 and a secret path, registered as `ha-sandbox` | ha-mcp 8.7.0 | beta flags on: beta features and dashboard screenshots, set in its web UI's *Server Settings* | running; its config check read `valid` on 2026-10-26 |
| The Puppet app on the sandbox | Puppet | app slug `0f1cc410_puppet`, port 10000 | Puppet 2.6.0 | a long-lived token in its `access_token` option | running; renders for ha-mcp's screenshots. **Port 10000 takes no authentication** |
| Home Assistant at 192.168.2.24, with Mosquitto | production | its address | HA 2026.10.4, Fluvy v1.11.3 | `/config/packages/lran/site.yaml` is the only copy of production's. Backup `02cb9704` predates the port | running, with other devices on it |
| Production's `/config`, shared over Samba | the production mount | its host, 192.168.2.24, in `mount`. Mounted as `ha-samba-user`, at whichever `/Volumes/config` name macOS gives it | — | — | usually mounted on the macOS machine |
| The ha-mcp app on production | ha-mcp | port 9584 and a secret path, registered as `ha-prod` | — | screenshot flag off, no Puppet | running |
| GateLink on the operator's bench | the StamPLC | `firmware/gatelink -e gatelink-sandbox` | see the GateLink handoff | — | **Inputs wired to their inactive state for live testing** (operator, 2026-11-02), on the pack and the MPPT, with USB attached at `/dev/cu.usbmodem1101`. PV connected and a 4+ A load on the MPPT's load output when last reported. **Its gate relays pulse on a command unless dry-run is on** |
| The bridge | the bridge board | `firmware/bridge -e heltec-sandbox` | see the bridge handoff | — | **On USB** at `/dev/cu.usbserial-0001` (2026-11-02). `lran/bridge/version` gives its commit |
| Soak logger | `bench.log` | `~/lran-soak-b3`, `bench.py run --mqtt` against the production broker | — | — | Stopped on 2026-11-03 at the B3 soak's close. The bridge and GateLink then go offline, so production HA's offline alerts fire until they return |

**The sandbox `site.yaml` exists only on the sandbox.** It pushes to the Mac and the iPhone and sends
email to a persistent notification. Rebuilding it is a copy of `site.yaml.example` with
those two targets changed, which plan §7.3 names.

## Behaviour that changed, and will make older artifacts read differently

- **From 2026-10-30 the sandbox runs Fluvy**, theme and cards. A screenshot from before
  then shows HA's default theme and core cards, and the Gate dashboard's gate controls
  asked for confirmation. Until a later commit the same day, the Gate dashboard's open and
  close were the cover card's arrows; from then they are tiles named *Open gate* and
  *Close gate*.

- **From 2026-10-27 a muted alert leaves a logbook entry**, marked `(alerts muted, not
  pushed)`. Before then, muting left no trace of a `normal` or `low` alert.
- **From 2026-10-25 the sandbox registry has no `simnode_*` devices.** A screenshot or entity
  count from before then includes their 48 entities.

## Traps that cost real time here

- **`/Volumes/config` is not always the sandbox.** The name follows mount order, and on 2026-11-11
  it was production. Read the host in `mount` before every copy (*The dev flow*).
- **A copy to the share can fail and leave an empty file.** On 2026-11-21 a multi-file `cp -X`
  left a 0-byte `schedule.yaml` on production. Copy one file at a time and `cmp` each afterwards.
- **A template sensor that renders `None` reads `unknown`.** HA parses the rendered text, so a
  word meant for display must not be `None`. `sensor.lran_gatelink_inputs_not_sensed` says
  `No input` for that reason (2026-11-11).
- **The MPPT's load output reads dead on a meter alone.** Its MOSFET needs a real load to turn on
  (operator, 2026-11-02), so no voltage across Load+ and Load- with `load_on` true is not a fault.
- **After a Fluvy install, an open client shows configuration errors on almost every page** until
  its frontend reloads. In the Mac Companion app, switch to another server and back (2026-11-02).
- **`fluvy-scene-card` ignores `tap_action`.** A confirmation on one does nothing. Use
  `fluvy-scenes-card`, which honours it (plan §8.3).
- **After a Fluvy install or update, restart the Puppet app** (`0f1cc410_puppet`). Its
  browser keeps the old frontend, and every Fluvy card renders as an error placeholder.
- **A Fluvy heading needs `grid_options: {columns: full}`**, or it takes one grid cell and
  pushes the cards beside it (plan §8.3).

- **A node's `availability` is retained, so it outlives the bridge.** When the bridge
  comes back, `binary_sensor.lran_gatelink_online` reads the stale value first, then the
  bridge's own. Anything timed from that sensor's `last_changed` restarts at the bridge's
  return. Time from a recorded start instead, as the GateLink return push does (plan §9.1).
- **A test event on the sandbox broker reaches every subscriber**, not only HA. Agree each
  injection with the operator first. H4 published through ha-mcp's `mqtt.publish`, not
  retained, with `ctx_id` 4294967295 so a subscriber's log can tell the fakes apart. **Never
  publish a retained `availability`**: it would stand over the bridge's own state.
- **A `numeric_state` trigger does not watch its threshold helper**, only its entity. An
  alert on a sensor's state uses a template trigger, or a threshold moved in the UI does
  nothing until the sensor next changes (plan §9.2). A template trigger that is already
  true when the automations reload does not fire, so set a test threshold after the
  reload, not before.
- **A new alert selector starts at `Off`** on an install already seeded (plan §7.5). Set
  it after the reload. The Alerts card's warning names any left at `Off`.
- **A registry delete does not remove an MQTT-discovered device for good.** Its retained
  config recreates it at the next restart. Clear the config on the broker instead.
- **`initial:` on a helper resets it at every start.** The packages seed defaults once
  through `lran_0_seed_defaults` (plan §7.1).
- **HA shows temperatures in the install's units**, °F on the sandbox. The thresholds are
  in °C (plan §7.1).
- **`check_config` passes template keys the template reload rejects.** It passed
  `suggested_display_precision`, and the reload then dropped every template sensor in the
  package to `unavailable`. After a reload, check that the sensors are not `restored: true`.
- **A sensor with a device class gets HA's suggested display precision**, 0 for V and W,
  and the template schema has no key to override it (plan §7.4).
- **To force a dashboard condition without the broker**, `POST /api/states/<entity>` with
  the entity's current attributes. The next MQTT update overwrites it, so it never reaches
  the broker. Restore what you forced. **ha-mcp has no tool for this**: it is a REST
  endpoint, not a service or a WebSocket command. It needs a long-lived token in
  `~/.lran_ha_token`. The Mac has one, and `~/.local/bin/ha-sandbox` reads it.

## Open, and not closable from here

- **`lran_2_safety_false_trips` is on production from 2026-12-26** (WD-25), and it has not sent an
  alert there. Nobody has looked at its dashboard rows rendered.
- ***Battery protection* and *Charging inhibited (BMS)* read `unknown` from the R1 bridge image
  on**, because GateLink sends `bms_alarms` as `UINT16_MAX` until `0x8D` is decoded (spec §7.2.7,
  D85). *Charging inhibited (GateLink)* is unaffected. Whether the dashboard should say why is the
  operator's call.
- **The sandbox exposes `switch.gatelink_mppt_write_enable` to Assist**, with the cover, the hold
  switch and several sensors. With voice control parked, whether any should stay exposed is the
  operator's call.
- **Why `load_on` went false at 06:53 on 2026-11-02 with no panel connected is not known.**
- **`boot_count` reads null on `lran/gatelink/node/state`, and stays so** (operator, 2026-11-02).
  The Events view charts `sensor.lran_gatelink_boots` instead, whose admitted-boot path has not
  seen a real boot yet (engineering log, 2026-11-02, *Boots from the `BOOT` event*).
- **A requested readback whose first message is lost can still mirror a partial table.** Only an
  answer that arrives unrequested is checked for its first row (`ConfigPath::on_config_ack`).
- **A comment in `lran/config/table.h` counts GateLink's block as 20 rows**, and GateLink reports
  25 of its own beside node-common's 10. Fix it when that file is next edited.
- **A Fluvy update can change a card under a YAML dashboard nobody re-checks**, so each
  update needs a render of every view on the sandbox before production takes it, and a press of a
  Gate tile, because `press-flash.js` relies on Fluvy's class names.
- **HA's own pages are unverified under Fluvy.** They need a browser, because Puppet renders
  dashboards only, and the app's browser pane was refused the sandbox's address.
- **The 08:00:08 2026-10-28 `lran_notify` run has no logbook entry in ha-mcp's read**,
  though its trace reached `logbook.log`. Not chased.
- **The sandbox has no SMTP integration**, so real email is tested on production only.
- **The Gate dashboard does not show dry-run**, so a tile pressed with it on flashes and the gate does
  not move. Whether Gate Status should say why is the operator's call.
- **Forcing a state has no ha-mcp route.** An event alert needs none: `mqtt.publish`
  injects the event (H4). An alert on a sensor's state needs none either: H5 moved its
  threshold instead. A banner check still needs one. The operator chose a test-only
  package of `input_boolean` overrides on 2026-10-27, and none is written yet.
- **A state alert already past its threshold when HA starts or reloads its automations
  does not fire** until the condition clears and recurs. This covers `lran_2_soc_low`,
  `lran_2_enclosure_hot` and `lran_2_cell_spread`. A re-check on start and on reload
  would close it. The operator left it open on 2026-10-27.
- **The BMS's four temperatures may not all be cell sensors.** `aiobmsble` labels them
  ambient, MOSFET, cell, cell, and nothing has confirmed that on this pack (bms-protocol
  §10). The Temperature view shows all four and their lowest, which is GateLink's reference
  for inhibiting charge (R-6.4a).
- **The test log is on the sandbox's history.** The injected crossings added 7 to
  `sensor.lran_gatelink_traversals`' statistics for 2026-11-02 UTC, and they cannot be
  taken back without editing statistics.
- **`lran_2_mppt_error` can name the error from `detail`.** Spec v0.19 §8.9 puts the
  VE.Direct `ERR` code in `MPPT_ERROR`'s `detail`, and `bms_alarms` in `BMS_ALARM`'s
  (**D86**). The alert still reads `sensor.gatelink_mppt_error`, which can lag the event.
  GateLink sends neither event yet, and `bms_alarms`' bits wait on `0x8D`'s decode.
- **The sandbox's home location looks wrong for the site.** `sun.sun` put the next sunset
  at 16:18 UTC on 2026-10-28, 12:18 in New York, so `lran_3_open_at_night` would fire at
  the wrong hour there. Production's reads right.
- **R5, R7 and R8 stay open on production** (deployment brief), by default rather than by a fresh
  decision.
- **Why GateLink booted at 23:26Z on 2026-11-02 was not looked into.** The overnight evidence the
  last handoff wanted did not exist at that read.
- **CI cannot run H9's live half.** The checks job runs `check_entities.py --offline`,
  which parses every package and dashboard. Whether the IDs exist needs ha-mcp, so that
  half runs by hand, on each install.
- **ha-mcp cannot render `lran-maintenance` or `lran-detail`.** Its screenshot returns HA's
  home page, which is what a non-admin user gets for an admin-only dashboard. H11 and H12
  rendered copies on a temporary non-admin storage dashboard instead. Making Puppet's user an admin would
  fix it; whether to is the operator's call.
- **Puppet on production is not installed**, so a session cannot see production's dashboards.
  Its port takes no authentication. Whether to install it is the operator's call. The errors that
  raised it on 2026-11-02 cleared with a client reload.

- **An iOS notification action's unlock is untested** with the phone facing away. It
  matters only if actions come back (plan §9.3).

### Closed, and not to be reopened by habit

- **H0, CLOSED 2026-10-25.** The simnodes stay gone unless `simnode_diag_enable` is turned
  on with a simnode running; spec §16.6 makes that a choice, not a defect.

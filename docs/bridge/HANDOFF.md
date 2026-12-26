# Bridge Node — session handoff

**Written 2026-12-26 by the wind-down session** (WD-8 of the [wind-down plan](../shared/LRAN-Wind-Down-Plan.md)). It
replaces the previous file wholesale. The earlier text, with the nine task groups worked before GateLink deployed, is
at `git show 8b960be:docs/bridge/HANDOFF.md`.

> **This file goes stale, and it is rewritten rather than annotated.** It records *session
> state and next actions*, nothing else. That is what separates it from the engineering
> log, which is a dated record and is only ever appended to. Where this file disagrees
> with the documents below, they win — check the log's last entry against the date above
> before trusting anything here.

## Start here

**The bridge's development is dormant from 2026-12-26, and the bridge is in service.** It runs `e00c7b0` on the
production broker, with GateLink as its one deployed node. B0 to B5 are accepted. The operator accepted B6 and B7 on
2026-12-26, on GateLink's run since 2026-12-03 (wind-down plan, WD-3). No session is queued.

| Reason to come back | Open with | Read |
|---|---|---|
| **A defect or something seen in use** | `Continue from docs/bridge/HANDOFF.md: <what was seen>.` | *Open* here; [`traps.md`](./traps.md) |
| **A new firmware image** | `Continue from docs/bridge/HANDOFF.md: <the change>.` | *To resume firmware work* here; *Defects* here |
| **A new node**, such as WellLink | `Continue from docs/bridge/HANDOFF.md: <the node>.` | Register D19; [`LRAN-WellLink_Node-PRD`](../welllink/LRAN-WellLink_Node-PRD.md); *Defects* here, W17 above all |

### To resume firmware work

1. Run the commands in *Git state*, then read the most recent weekly CI run. A library withdrawn from the registry
   shows there first (WD-17 and WD-18).
2. Run `python3 tools/checks/run_ci_local.py --job native`, then build `pio run -d firmware/bridge -e heltec`.
3. Try the change on the bench with `heltec-sandbox` on the handheld Heltec. The bridge board is in service.
4. **OTA uploads to the bridge are the operator's**, from `heltec_ota` with the production `OTA_PASSWORD`. Flash from
   a committed tree.

**For any PHY run:** set `simnode_diag_enable` to 1, and set `deployed` to 1 on each bench row you want in the fleet.
Clear both afterwards. **Read W17 under *Defects* first**: GateLink is now in the fleet, and no remedy exists for a node
the change strands.

## Open, and not closable from here

### Defects

- **W17**: a node that misses every confirming frame of a PHY change has no remedy (spec §12.4.4). D59 set it to close
  after GateLink deploys, so it has come due.
- **A `config/set` sent while GateLink rebooted drew no `config/ack`** (engineering log, 2026-11-11). Find where it went:
  root rule 4 wants it counted and answered.
- **The publish queue fills in about 80 s of a WiFi outage**, mostly with `lran/bridge/diag/rxlog/log`. Impl Plan
  §5.2.1's claim that the queue "rides out a broker reconnect" holds for a 7 s broker restart, not for an outage past a
  minute. The operator chose on 2026-10-15 to keep `rxlog` on the shared queue.
- **`heltec_ota` puts `LRAN_OTA_PASSWORD` in `espota`'s argv for the upload**, against [`traps.md`](./traps.md)'s rule.
  `espota` has no other way in.
- **Retained `lran/bridge/version` reads `pending_verify` after a good OTA until the next connect**, because the bridge
  publishes it only on connect.
- **A requested readback whose first message is lost can still mirror a partial table.** Only an answer that arrives
  unrequested is checked for its first row (`ConfigPath::on_config_ack`).
- **No counter tells a preamble deferral from a header deferral.** `cad_deferred` counts both.
- **`rssi_report.py`'s periodicity verdict is not to be trusted on a long capture.** It called the Davis "not periodic" on
  the day that confirmed its clock to half a second. Fix it before any future capture.

### Watch in service

| What | What shows it |
|---|---|
| **Desense from the bridge's own WiFi.** M22 closed at one metre near −22 dBm, which cannot see it | Missed polls or discarded frames at the gate rising with the bridge's WiFi traffic |
| **`hex_timeout_ms` against `hex_rsp_timeout_ms`**, 1000 and 3000: one full CAD backoff puts the worst case near 3.1 s | HEX round trips that time out. Read them before raising either row |
| **A QoS 1 retransmission across a reconnect**, never seen | An event in flight when the broker connection drops |
| **`rx_no_interrupt` and `rx_wake_empty`**, 0 to 4 in the bench soaks, not looked into | `lran/bridge/diag` counters |

### Parked

- **Host-tested only:** the node's refusal of a write-class `HEX_REQ` with a bad MAC, the readback mirror's `CLAMPED` fix,
  and the `radio_ok` half of the OTA verdict.
- **An answer lost before a reset is not reproduced.** A run that makes the broker unreachable at the commit would hold
  the answer. Whether that is worth a PHY change is the operator's call.
- **The bridge loses frames at one metre and the cause is not known.** A rate measured at one metre is not evidence
  about 87 m ([`traps.md`](./traps.md)).
- **A power-cycle boot of the XIAO logged reset cause `EXTERNAL`** (2026-10-05). A power cycle with no harness on its port
  would show whether the port reopen reset it.
- **BF-30's scales for `0xEDF4` and `0xEDF2` are not exercised**, because both read 0 on the gate's MPPT.
- **BF-27 has no WellLink simulator.** It waits for schema `0x20`.
- **M26**, the property's Z-Wave and Insteon inventory, is deferred. The register says what reopens it.
- **The IoT network's nearest access point is still pinned to channel 6** from V-B12. Whether it stays pinned is the
  operator's call.
- **The whole-document style passes wait for the operator to ask for them** (WD-16).

**Nothing a node sends the bridge carries a MAC the bridge verifies.** §9.2 makes every authenticated type bridge → node,
so `rx_rejected_seq` and `rx_dup_command` stay at zero by construction.

## Reference documents

**Read only the rows your task names in *Start here*.**

| # | Document | Why |
|---|---|---|
| 1 | **this file** | where things stand, and what could bring a session back |
| 2 | [`engineering-log.md`](./engineering-log.md) | the entries of 2026-11-02 and 2026-11-11, the last on the bridge itself. Later evidence is in the [GateLink log](../gatelink/engineering-log.md). Entries to 2026-09-23 are in the two files its header names |
| 3 | [`traps.md`](./traps.md) | the section for the work you are about to do |
| 4 | [`LRAN-Bridge_Node-Implementation-Plan`](./LRAN-Bridge_Node-Implementation-Plan.md) | the build. §6.7 is the configuration path, §6.6 the simulators, §10 the simnode |
| 5 | [`LRAN-Bridge-Firmware-Tasks`](./LRAN-Bridge-Firmware-Tasks.md) | the `BF-*` tasks; §9 is B5–B7 |
| 6 | [`firmware/bridge/CLAUDE.md`](../../firmware/bridge/CLAUDE.md) | what exists in the project, and what breaks silently |
| 7 | [`firmware/simnode/CLAUDE.md`](../../firmware/simnode/CLAUDE.md) | what the simnode has and its traps |
| 8 | [`LRAN-Protocol-Specification`](../shared/LRAN-Protocol-Specification.md) | §9–§12, §14, §16; **§18.2, never §18.1 alone**. For configuration work: §7.4, §8.10–§8.12, §12.4, §16.7 |
| 9 | [`LRAN-Decision-Register`](../shared/LRAN-Decision-Register.md) | **§3.7** D58's outcome and **§2.3** its reasoning; **§3.4.1** D1 and D33; **§3.6** the configuration set |

## Where things stand

| | |
|---|---|
| Branch and merge state | **Not written here — it cannot be kept true.** Run the commands in *Git state* |
| Accepted | **B0 to B7.** B6 and B7 by the operator on 2026-12-26 |
| Not done | **M26**. The whole-document style passes |

```bash
pio test -d lib/lran-protocol -e native         # library host suite
pio test -d lib/lran-link -e native             # spec 12.3 media access
pio test -d lib/lran-sim -e native              # BF-7's FramePatch vs. the W4 negatives
pio test -d lib/lran-config -e native           # BF-32's table and store
pio test -d firmware/bridge -e native           # bridge host suites, test_context_roll among them
pio test -d firmware/simnode -e native          # simnode host suites
pio run  -d firmware/bridge -e heltec           # bridge target - NEEDS secrets.h (production)
pio run  -d firmware/simnode -e simnode-heltec  # NEEDS secrets.h (key only)
pio run  -d firmware/simnode -e simnode-xiao-wio
python3 tools/checks/lora_task_never_blocks.py  # lora_task blocks on nothing
python3 tools/checks/no_mbedtls_hkdf.py         # HKDF built from HMAC, spec 9.1
python3 tools/checks/bridge_partitions.py       # A/B table
python3 tools/checks/spec_citation_version.py   # versioned citations vs. each target's header
python3 tools/checks/ha_examples.py             # ha/discovery/ vs. the firmware
python3 tools/checks/simctl_catalogue.py        # simctl's rows vs. fault.cpp
python3 tools/simctl/test_sweep_analyze.py      # the interleaved sweep's arithmetic
python3 tools/simctl/test_rxlog_analyze.py      # BF-27's frame-log arithmetic
python3 tools/vectors/check.py                  # W4 vectors, self-check
```

**A firmware build reads only the root `secrets.h`**, through `-I ../..`, and from
2026-10-31 that file is production. Every image built from now on carries the production
master, and a simnode built from it can talk to a production bridge. The bench tools
reach the sandbox broker with `--secrets secrets.sandbox.h`.

**CI runs all of these on every pull request.** Run them locally when you are about to
spend bench time on the result. **Call `pio` and the bench tools' Python by path from a
script**; [`traps.md`](./traps.md#bench-boards-and-serial-ports) says why.

## Git state — ask git, do not read it here

> **Where `main` points, what merged last, which branches exist and whether a PR is open
> are deliberately not written in this file.** A written SHA is wrong the moment the
> branch carrying it merges, and it is wrong in the worst direction — confidently, in a
> file whose whole value is being trustable cold.

```bash
git fetch origin -p                             # prune deleted remote branches first
git log --oneline -1 origin/main                # where main actually is
gh pr list --state open                         # what is open, if anything
git log --branches --not --remotes --oneline    # local-only work; empty is good
git branch -vv | grep ': gone]'                 # local branches whose remote was deleted
```

**Run `git fetch` before trusting any of it.** Two machines push to this repository.
[`traps.md`](./traps.md#git-branches-and-merging) has the merge and push gotchas; read
them before closing a session.

## Hardware state

**The fleet is on 917.4 MHz**, and both simnode boards hold it as their committed group in NVS, with `phy_trial_s` 120.
`simnode_diag_enable` was 0 when last read, so the bridge polls no simnode from boot.

| Device | Called here | Told apart by | Firmware | Current state |
|---|---|---|---|---|
| Heltec V3, **Meshtastic flat case** | **the bridge board** | Its enclosure — flat case, not the handheld one. MAC `44:1b:f6:f9:70:14` | `firmware/bridge -e heltec` at `e00c7b0`, in slot `app1` (production HA, 2026-12-26) | In service in the office, NW wall, desk height, on its own power supply with no USB, since 2026-11-02. NVS holds the configuration store — clear a bench value with `{"op":"restore_defaults"}` on its `config/set`, not by reflashing |
| Heltec V3, **handheld dev-board case** | **simnode Heltec** | Its enclosure — handheld case. MAC `44:1b:f6:fa:bc:2c` | `firmware/bridge -e heltec-sandbox` at `b8c68a1`, for the 2026-11-24 bring-up. **Reflash `firmware/simnode -e simnode-heltec` before simnode work** | In a parts bin at the bench (operator, 2026-12-26) |
| XIAO ESP32S3 + **Wio-SX1262 Kit** | **target-radio simnode** | Different board entirely — XIAO with a B2B-connected module. MAC `68:ee:8f:4b:85:f4` | `firmware/simnode -e simnode-xiao-wio` at `32503d5`, flashed 2026-10-05 | In a parts bin at the bench (operator, 2026-12-26) |

**Rebuild a simnode before using it.** Its image carries the master key it was built with, and the production master
replaced the bench one on 2026-10-31.

**`simnode0` to `simnode2` still read `deployed` 0 and `poll_interval_s` 60 as overrides**, the defaults' own values. Their
restore drew `context_roll_pending`, and clearing it needs each simnode powered and heard.

**A wrong board selection is silent.** It writes the wrong pin map into a normal-looking
artifact. **Tell the two Heltecs apart by enclosure**: both CP2102 bridges report
`SER=0001` and the port name is not stable across replug. **Or read the MAC from the boot
banner** — every one of these firmwares prints it.

**Its antenna stays on the bridge board.** The range test's 3.0 dBi 19 cm stick (Bridge PRD
**R-4.3a.1**). The gain is a term in D1's EIRP arithmetic and `radio_config.h` asserts the
sum at compile time.

## Traps that cost real time here

[`traps.md`](./traps.md) has the full set. These are the ones the next job meets first:

- **Opening a serial port from pyserial reset all three boards** in the poll-clash run on
  2026-09-24, although an earlier session that day saw no reset. Wait for the bridge's
  `availability` before publishing anything. A reset clears a simnode's identities and its
  `ctx_id`, so **hold every port open for a whole run**; a disabled identity re-enables on
  the next boot.
- **The harness's `hold` does not hold the XIAO.** On its native USB port it resets the
  board, which boots straight back and re-rolls f1. Hold the Heltec to silence a node.
- **A bench identity is polled only after the bridge has heard it.** `push f1` announces a
  `ROLE_GATELINK` identity; `fault <id> hdr_rsv` announces any role and moves no counter.
- **A command takes 4–9 s from the MQTT publish to the node**, not ~1 s. Five `OPEN`s on
  2026-09-24 took 1.7–2.9 s to `cmd/ack` at 10 s polling. A configuration
  set is slower still: it waits on the poll scheduler and the media access behind it.
- **`sched_task` is the deepest task in this firmware since BF-32**, and it logs its
  high-water mark on every configuration resolution: 1264 bytes free of 5120 on
  2026-10-05, after one PHY change. Read that number before adding anything to its tick.
- **After a bridge boot, a bench identity refuses commands and `CONFIG` until the bridge
  hears it** (BF-34). `push f1` starts its roll, and `roll: f1 rolled to ctx …` on the
  bridge's serial log says it finished. A board still running pre-BF-34 firmware draws
  `DUPLICATE_CACHED` instead, which is the defect the roll closes.
- **Interleave the arms of any frame-counting sweep**, and give every one a control arm in
  the same session. `tools/simctl/sweep_interleave.py` does both.
- **HA's entity registry remembers every `unique_id`**, and a retained discovery config
  survives a reflash. Develop a discovery change against the sandbox HA and broker first.

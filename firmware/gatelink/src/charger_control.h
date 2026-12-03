// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Robert J. Lee
//
// D93 - GateLink stops the MPPT's charger while the pack is too cold to charge, and starts it
// again once the pack is warm. Decision Register 3.21; PRD R-3.3b's one exception, R-6.4.
//
// ARDUINO-FREE, so the native suite drives it. Two halves, on two tasks:
//
//   charger_wants_off()  app_task, which holds the BMS snapshot. The coldest pack sensor at
//                        or below charge_inhibit_temp_c (0x1043), from a fresh BMS read. With
//                        no fresh read the answer is "on": the BMS is then the only
//                        protection left, and a long outage of the readings must not stop
//                        all charging (D93).
//   ChargerDriver        vedirect_task, the UART's only caller. It drives register 0x0200,
//                        the MPPT's device mode, toward that answer with HEX Get and Set.
//
// WHY ONLY THE BMS PATH ACTS. R-6.4b's VE.Direct inference fires on a full warm pack
// (engineering log, 2026-10-27). A charger it stopped would leave bulk and absorption, clear
// the inference and be started again: the charger would cycle. 3.21 leaves that question
// open; until it closes, the inference stays an indication only.
//
// WHILE ENABLED, GATELINK OWNS 0x0200. It reads the register at boot and every
// kVerifyMs, and writes only when the reading differs from what it wants, so a boot writes
// nothing to an MPPT already in the right mode. An operator who wants the charger off by
// hand disables the action first (charge_control_enable, 0x1047).
//
// DISABLED, IT WRITES NOTHING, with one exception: if its own last write turned the charger
// off, it turns it back on once. Disabling the action never strands the charger off. After a
// GateLink reset that memory is gone, so a charger GateLink stopped before the reset stays
// stopped until the action is enabled again or the operator starts it.

#pragma once

#include <cstdint>

#include "bms_link.h"
#include "ved_link.h"

namespace gatelink {

// Victron's device-mode register and the two values D93 lets GateLink write. Read 0x01 on
// the gate's 75/15, firmware 175 (engineering log, 2026-12-03).
inline constexpr uint16_t kRegDeviceMode   = 0x0200;
inline constexpr uint8_t  kDeviceModeOn    = 0x01;
inline constexpr uint8_t  kDeviceModeOff   = 0x04;

// The token of a job GateLink starts itself. gatelink_app's tokens count up from 1, so 0 is
// never a HEX_REQ's.
inline constexpr uint32_t kChargerJobToken = 0;

// app_task's half. `currently_off` widens the threshold by charge_inhibit's 1.0 C release
// band, so a pack sitting at the threshold does not toggle the charger.
bool charger_wants_off(const BmsSnapshot& b, uint32_t now_ms, int16_t temp_c,
                       uint32_t bms_poll_s, bool currently_off);

enum class ChargerMode : uint8_t { Unknown, On, Off, Other };

const char* charger_mode_name(ChargerMode m);

struct ChargerCounters {
  uint32_t gets      = 0;
  uint32_t sets_on   = 0;
  uint32_t sets_off  = 0;
  uint32_t failures  = 0;  // a timeout, a frame error or a reply with flags set
};

// One line for the console and the card when the driver writes or fails. `kind` names it.
struct ChargerNote {
  enum class Kind : uint8_t { None, Set, Failed, Read } kind = Kind::None;
  ChargerMode mode  = ChargerMode::Unknown;  // the mode the MPPT reported, or asked for
  uint8_t     flags = 0;                     // the reply's flags on a failure
  lran::HexStatus status = lran::HexStatus::Ok;
};

class ChargerDriver {
 public:
  // The MPPT is read again this often while GateLink owns the register, so a charger an
  // MPPT reset or VictronConnect turned back on is caught.
  static constexpr uint32_t kVerifyMs  = 600000;
  // After a failed transaction.
  static constexpr uint32_t kRetryMs   = 30000;
  // The least gap between two writes. The release band should prevent toggling; this caps
  // the writes to the MPPT's settings if it does not.
  static constexpr uint32_t kMinSetGapMs = 60000;

  // What app_task and the config row ask for this pass.
  void set_target(bool enabled, bool want_off) {
    enabled_  = enabled;
    want_off_ = want_off;
  }

  // A job when one is due. The caller starts it only when the link is idle.
  bool next_job(uint32_t now_ms, HexJob* out);

  // The answer to the job next_job() gave. Returns a note worth logging, if any.
  ChargerNote on_result(const HexResult& r, uint32_t now_ms);

  ChargerMode mode() const { return mode_; }
  bool held_off() const { return held_off_; }
  bool enabled() const { return enabled_; }
  bool want_off() const { return want_off_; }
  const ChargerCounters& counters() const { return counters_; }

 private:
  // The mode to drive toward, or Unknown for none.
  ChargerMode desired() const;

  bool     enabled_  = true;
  bool     want_off_ = false;
  ChargerMode mode_  = ChargerMode::Unknown;
  bool     held_off_ = false;  // GateLink's own write turned the charger off

  bool     in_flight_   = false;
  bool     sent_set_    = false;
  uint8_t  sent_value_  = 0;
  bool     have_read_   = false;  // a Get has answered since the last failure
  uint32_t read_ms_     = 0;      // when it did
  bool     have_set_    = false;
  uint32_t set_ms_      = 0;      // the last write's time
  bool     backoff_     = false;
  uint32_t failed_ms_   = 0;

  ChargerCounters counters_;
};

}  // namespace gatelink

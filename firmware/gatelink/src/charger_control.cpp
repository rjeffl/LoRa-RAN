// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Robert J. Lee
//
// D93's charger control. charger_control.h says what each half does and why.

#include "charger_control.h"

#include "vedirect/hex.h"

namespace gatelink {

namespace {

// charge_inhibit.cpp's freshness and release band, so the action and the indication's BMS
// path agree on when a read decides and how far the pack must warm to release.
constexpr uint32_t kBmsFreshPolls    = 3;
constexpr int32_t  kBmsReleaseBandDc = 10;

bool reached(uint32_t now, uint32_t since, uint32_t span) { return now - since >= span; }

ChargerMode mode_of(uint32_t value) {
  if (value == kDeviceModeOn) return ChargerMode::On;
  if (value == kDeviceModeOff) return ChargerMode::Off;
  return ChargerMode::Other;
}

}  // namespace

bool charger_wants_off(const BmsSnapshot& b, uint32_t now_ms, int16_t temp_c,
                       uint32_t bms_poll_s, bool currently_off) {
  const bool fresh = b.have && b.data.temp_count > 0 &&
                     !reached(now_ms, b.read_ms, kBmsFreshPolls * bms_poll_s * 1000 + 1);
  if (!fresh) return false;  // D93: with no fresh temperature, the charger runs
  int16_t coldest = b.data.temp_dc[0];
  for (uint8_t i = 1; i < b.data.temp_count && i < bms::kMaxTemps; ++i) {
    if (b.data.temp_dc[i] < coldest) coldest = b.data.temp_dc[i];
  }
  const int32_t limit_dc = static_cast<int32_t>(temp_c) * 10 + (currently_off ? kBmsReleaseBandDc : 0);
  return coldest <= limit_dc;
}

const char* charger_mode_name(ChargerMode m) {
  switch (m) {
    case ChargerMode::Unknown: return "unknown";
    case ChargerMode::On:      return "on";
    case ChargerMode::Off:     return "off";
    case ChargerMode::Other:   return "other";
  }
  return "?";
}

ChargerMode ChargerDriver::desired() const {
  if (enabled_) return want_off_ ? ChargerMode::Off : ChargerMode::On;
  // Disabled: only undo GateLink's own off.
  return held_off_ ? ChargerMode::On : ChargerMode::Unknown;
}

bool ChargerDriver::next_job(uint32_t now_ms, HexJob* out) {
  if (in_flight_) return false;
  const ChargerMode want = desired();
  if (want == ChargerMode::Unknown) return false;
  if (backoff_ && !reached(now_ms, failed_ms_, kRetryMs)) return false;

  HexJob job;
  job.token = kChargerJobToken;
  if (!have_read_ || reached(now_ms, read_ms_, kVerifyMs)) {
    job.n     = vedirect::encode_get(kRegDeviceMode, job.hex, sizeof(job.hex));
    sent_set_ = false;
    counters_.gets++;
  } else if (mode_ != want) {
    if (have_set_ && !reached(now_ms, set_ms_, kMinSetGapMs)) return false;
    sent_value_ = want == ChargerMode::Off ? kDeviceModeOff : kDeviceModeOn;
    job.n       = vedirect::encode_set(kRegDeviceMode, sent_value_, 1, job.hex, sizeof(job.hex));
    sent_set_   = true;
    if (want == ChargerMode::Off) {
      counters_.sets_off++;
    } else {
      counters_.sets_on++;
    }
    have_set_ = true;
    set_ms_   = now_ms;
  } else {
    return false;
  }
  if (job.n == 0) return false;  // cannot happen: both frames fit kMaxChars
  in_flight_ = true;
  *out       = job;
  return true;
}

ChargerNote ChargerDriver::on_result(const HexResult& r, uint32_t now_ms) {
  in_flight_ = false;
  ChargerNote note;

  vedirect::Frame    f;
  vedirect::RegReply reply;
  const bool ok = r.status == lran::HexStatus::Ok &&
                  vedirect::decode(r.hex, r.n, &f) == vedirect::Parse::Ok &&
                  vedirect::reg_reply(f, &reply) && reply.reg == kRegDeviceMode &&
                  reply.flags == 0 && reply.width > 0;
  if (!ok) {
    counters_.failures++;
    backoff_    = true;
    failed_ms_  = now_ms;
    have_read_  = false;  // read again before trusting mode_
    note.kind   = ChargerNote::Kind::Failed;
    note.status = r.status;
    note.flags  = reply.flags;
    note.mode   = sent_set_ ? mode_of(sent_value_) : ChargerMode::Unknown;
    return note;
  }

  backoff_   = false;
  have_read_ = true;
  read_ms_   = now_ms;
  const ChargerMode was = mode_;
  mode_      = mode_of(reply.value);
  note.mode  = mode_;
  if (sent_set_) {
    held_off_ = mode_ == ChargerMode::Off;
    note.kind = ChargerNote::Kind::Set;
  } else {
    // Someone else started the charger: it is no longer GateLink's to undo.
    if (mode_ != ChargerMode::Off) held_off_ = false;
    if (mode_ != was) note.kind = ChargerNote::Kind::Read;
  }
  return note;
}

}  // namespace gatelink

// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Robert J. Lee
//
// D93's charger control: charger_wants_off() from the BMS snapshot, and ChargerDriver's Gets
// and Sets of the MPPT's device mode, 0x0200 (Decision Register 3.21).

#include <unity.h>

#include <cstring>

#include "charger_control.h"
#include "vedirect/hex.h"

using gatelink::BmsSnapshot;
using gatelink::ChargerDriver;
using gatelink::ChargerMode;
using gatelink::ChargerNote;
using gatelink::HexJob;
using gatelink::HexResult;
using gatelink::charger_wants_off;

void setUp() {}
void tearDown() {}

namespace {

constexpr uint32_t kPollS = 300;

BmsSnapshot bms_read(int16_t coldest_dc, uint32_t read_ms) {
  BmsSnapshot b;
  b.have            = true;
  b.read_ms         = read_ms;
  b.data.valid      = true;
  b.data.temp_count = 4;
  b.data.temp_dc[0] = 50;
  b.data.temp_dc[1] = coldest_dc;
  b.data.temp_dc[2] = 40;
  b.data.temp_dc[3] = 60;
  return b;
}

// The MPPT's answer to a Get (7) or Set (8) of 0x0200.
HexResult reply(uint8_t cmd, uint8_t value, uint8_t flags = 0) {
  HexResult r;
  r.token = gatelink::kChargerJobToken;
  const uint8_t data[4] = {0x00, 0x02, flags, value};
  r.n = vedirect::encode(cmd, data, sizeof(data), r.hex, sizeof(r.hex));
  return r;
}

HexResult timeout() {
  HexResult r;
  r.token  = gatelink::kChargerJobToken;
  r.status = lran::HexStatus::Timeout;
  return r;
}

bool is_get(const HexJob& j) { return j.n > 1 && j.hex[1] == '7'; }
bool is_set(const HexJob& j, uint8_t value) {
  char want[vedirect::kMaxChars + 1] = {0};
  const size_t n = vedirect::encode_set(gatelink::kRegDeviceMode, value, 1, want, sizeof(want));
  return j.n == n && std::memcmp(j.hex, want, n) == 0;
}

}  // namespace

// --- charger_wants_off ------------------------------------------------------------------

void test_cold_fresh_read_wants_off() {
  TEST_ASSERT_TRUE(charger_wants_off(bms_read(-5, 0), 1000, 0, kPollS, false));
  TEST_ASSERT_TRUE(charger_wants_off(bms_read(0, 0), 1000, 0, kPollS, false));  // inclusive
  TEST_ASSERT_FALSE(charger_wants_off(bms_read(1, 0), 1000, 0, kPollS, false));
}

void test_threshold_follows_the_row() {
  TEST_ASSERT_TRUE(charger_wants_off(bms_read(25, 0), 1000, 3, kPollS, false));
  TEST_ASSERT_FALSE(charger_wants_off(bms_read(-25, 0), 1000, -3, kPollS, false));
}

void test_release_needs_the_band() {
  // Off at 0 C keeps wanting off to 1.0 C, and releases above it.
  TEST_ASSERT_TRUE(charger_wants_off(bms_read(10, 0), 1000, 0, kPollS, true));
  TEST_ASSERT_FALSE(charger_wants_off(bms_read(11, 0), 1000, 0, kPollS, true));
}

void test_no_fresh_read_wants_on() {
  TEST_ASSERT_FALSE(charger_wants_off(BmsSnapshot{}, 1000, 0, kPollS, true));
  const uint32_t stale = 3 * kPollS * 1000 + 1;
  TEST_ASSERT_TRUE(charger_wants_off(bms_read(-50, 0), stale - 1, 0, kPollS, true));
  TEST_ASSERT_FALSE(charger_wants_off(bms_read(-50, 0), stale, 0, kPollS, true));
}

// --- ChargerDriver ------------------------------------------------------------------------

void test_boot_reads_first_and_writes_nothing_when_it_agrees() {
  ChargerDriver d;
  d.set_target(true, false);
  HexJob j;
  TEST_ASSERT_TRUE(d.next_job(0, &j));
  TEST_ASSERT_TRUE(is_get(j));
  TEST_ASSERT_EQUAL_UINT32(gatelink::kChargerJobToken, j.token);
  TEST_ASSERT_FALSE(d.next_job(0, &j));  // one in flight
  const ChargerNote n = d.on_result(reply(7, 0x01), 50);
  TEST_ASSERT_EQUAL(ChargerNote::Kind::Read, n.kind);
  TEST_ASSERT_EQUAL(ChargerMode::On, d.mode());
  TEST_ASSERT_FALSE(d.next_job(100, &j));
  TEST_ASSERT_EQUAL_UINT32(0, d.counters().sets_on + d.counters().sets_off);
}

void test_cold_turns_it_off_and_warm_turns_it_on() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, false);
  d.next_job(0, &j);
  d.on_result(reply(7, 0x01), 10);

  d.set_target(true, true);
  TEST_ASSERT_TRUE(d.next_job(100, &j));
  TEST_ASSERT_TRUE(is_set(j, gatelink::kDeviceModeOff));
  ChargerNote n = d.on_result(reply(8, 0x04), 150);
  TEST_ASSERT_EQUAL(ChargerNote::Kind::Set, n.kind);
  TEST_ASSERT_EQUAL(ChargerMode::Off, d.mode());
  TEST_ASSERT_TRUE(d.held_off());

  // The pack warms. The gap between writes holds the second until a minute has passed.
  d.set_target(true, false);
  TEST_ASSERT_FALSE(d.next_job(30000, &j));
  TEST_ASSERT_TRUE(d.next_job(100 + ChargerDriver::kMinSetGapMs, &j));
  TEST_ASSERT_TRUE(is_set(j, gatelink::kDeviceModeOn));
  d.on_result(reply(8, 0x01), 100 + ChargerDriver::kMinSetGapMs + 50);
  TEST_ASSERT_EQUAL(ChargerMode::On, d.mode());
  TEST_ASSERT_FALSE(d.held_off());
  TEST_ASSERT_EQUAL_UINT32(1, d.counters().sets_off);
  TEST_ASSERT_EQUAL_UINT32(1, d.counters().sets_on);
}

void test_verify_reads_again_and_corrects() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, true);
  d.next_job(0, &j);
  d.on_result(reply(7, 0x04), 10);  // already off: no write
  TEST_ASSERT_FALSE(d.next_job(20, &j));
  TEST_ASSERT_FALSE(d.next_job(ChargerDriver::kVerifyMs, &j));
  TEST_ASSERT_TRUE(d.next_job(ChargerDriver::kVerifyMs + 10, &j));
  TEST_ASSERT_TRUE(is_get(j));
  // An MPPT reset, or VictronConnect, turned it back on.
  d.on_result(reply(7, 0x01), ChargerDriver::kVerifyMs + 20);
  TEST_ASSERT_TRUE(d.next_job(ChargerDriver::kVerifyMs + 30, &j));
  TEST_ASSERT_TRUE(is_set(j, gatelink::kDeviceModeOff));
}

void test_disabled_writes_nothing() {
  ChargerDriver d;
  HexJob j;
  d.set_target(false, true);
  TEST_ASSERT_FALSE(d.next_job(0, &j));
  TEST_ASSERT_EQUAL_UINT32(0, d.counters().gets);
}

void test_disabling_undoes_its_own_off_once() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, true);
  d.next_job(0, &j);
  d.on_result(reply(7, 0x01), 10);
  d.next_job(20, &j);
  d.on_result(reply(8, 0x04), 30);
  TEST_ASSERT_TRUE(d.held_off());

  d.set_target(false, true);
  TEST_ASSERT_TRUE(d.next_job(30 + ChargerDriver::kMinSetGapMs, &j));
  TEST_ASSERT_TRUE(is_set(j, gatelink::kDeviceModeOn));
  d.on_result(reply(8, 0x01), 40 + ChargerDriver::kMinSetGapMs);
  TEST_ASSERT_FALSE(d.held_off());
  TEST_ASSERT_FALSE(d.next_job(50 + 2 * ChargerDriver::kVerifyMs, &j));
}

void test_an_off_it_did_not_write_is_not_undone_when_disabled() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, false);
  d.next_job(0, &j);
  d.on_result(reply(7, 0x04), 10);  // off by someone else
  TEST_ASSERT_FALSE(d.held_off());
  d.set_target(false, false);
  TEST_ASSERT_FALSE(d.next_job(ChargerDriver::kMinSetGapMs + 20, &j));
}

void test_a_failure_backs_off_and_reads_again() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, true);
  d.next_job(0, &j);
  ChargerNote n = d.on_result(timeout(), 1000);
  TEST_ASSERT_EQUAL(ChargerNote::Kind::Failed, n.kind);
  TEST_ASSERT_EQUAL_UINT32(1, d.counters().failures);
  TEST_ASSERT_FALSE(d.next_job(1000 + ChargerDriver::kRetryMs - 1, &j));
  TEST_ASSERT_TRUE(d.next_job(1000 + ChargerDriver::kRetryMs, &j));
  TEST_ASSERT_TRUE(is_get(j));
}

void test_flags_on_a_reply_are_a_failure() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, true);
  d.next_job(0, &j);
  d.on_result(reply(7, 0x01), 10);
  d.next_job(20, &j);
  const ChargerNote n = d.on_result(reply(8, 0x01, vedirect::kFlagNotSupported), 30);
  TEST_ASSERT_EQUAL(ChargerNote::Kind::Failed, n.kind);
  TEST_ASSERT_EQUAL_UINT8(vedirect::kFlagNotSupported, n.flags);
  TEST_ASSERT_FALSE(d.held_off());
}

void test_another_register_in_the_reply_is_a_failure() {
  ChargerDriver d;
  HexJob j;
  d.set_target(true, false);
  d.next_job(0, &j);
  HexResult r;
  const uint8_t data[4] = {0xF7, 0xED, 0x00, 0x8C};
  r.n = vedirect::encode(7, data, sizeof(data), r.hex, sizeof(r.hex));
  TEST_ASSERT_EQUAL(ChargerNote::Kind::Failed, d.on_result(r, 10).kind);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_cold_fresh_read_wants_off);
  RUN_TEST(test_threshold_follows_the_row);
  RUN_TEST(test_release_needs_the_band);
  RUN_TEST(test_no_fresh_read_wants_on);
  RUN_TEST(test_boot_reads_first_and_writes_nothing_when_it_agrees);
  RUN_TEST(test_cold_turns_it_off_and_warm_turns_it_on);
  RUN_TEST(test_verify_reads_again_and_corrects);
  RUN_TEST(test_disabled_writes_nothing);
  RUN_TEST(test_disabling_undoes_its_own_off_once);
  RUN_TEST(test_an_off_it_did_not_write_is_not_undone_when_disabled);
  RUN_TEST(test_a_failure_backs_off_and_reads_again);
  RUN_TEST(test_flags_on_a_reply_are_a_failure);
  RUN_TEST(test_another_register_in_the_reply_is_a_failure);
  return UNITY_END();
}

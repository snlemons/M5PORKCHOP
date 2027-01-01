// Test the CPU clock policy: 80 MHz only where nothing is captured or
// transferred, 240 MHz everywhere else.

#include <unity.h>

#include "../../src/core/cpu_clock.h"

using CpuClock::Governor;
using CpuClock::Inputs;
using CpuClock::kFullMhz;
using CpuClock::kIdleMhz;
using CpuClock::kQuietMs;

void setUp(void) {}
void tearDown(void) {}

static Inputs quietIn(PorkchopMode mode) {
    Inputs in = {};
    in.mode = mode;
    return in;
}

// Clock after the inputs have stayed the same for well over the quiet period.
static uint32_t settledMhz(const Inputs& in) {
    Governor g;
    g.raise(0);
    g.update(in, 1);
    return g.update(in, kQuietMs * 10);
}

void test_quiet_screens_settle_at_idle_clock(void) {
    const PorkchopMode modes[] = {
        PorkchopMode::IDLE,      PorkchopMode::MENU,     PorkchopMode::SETTINGS,
        PorkchopMode::BADGES,    PorkchopMode::ABOUT,    PorkchopMode::COREDUMP,
        PorkchopMode::DIAGDATA,  PorkchopMode::FLEXES,   PorkchopMode::BOAR_BROS,
        PorkchopMode::BOUNTY,    PorkchopMode::CHARGING, PorkchopMode::UNLOCKABLES,
    };
    for (PorkchopMode mode : modes) {
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(kIdleMhz, settledMhz(quietIn(mode)), "mode should settle at 80");
    }
}

void test_working_modes_stay_at_full_clock(void) {
    const PorkchopMode modes[] = {
        PorkchopMode::OINK_MODE,       PorkchopMode::DNH_MODE,
        PorkchopMode::WARHOG_MODE,     PorkchopMode::PIGGYBLUES_MODE,
        PorkchopMode::SPECTRUM_MODE,   PorkchopMode::HASHES,
        PorkchopMode::XFER,            PorkchopMode::TRACKS,
        PorkchopMode::BACON_MODE,      PorkchopMode::PIGSYNC_DEVICE_SELECT,
        PorkchopMode::PIGSYNC_CALL,    PorkchopMode::JANUS_HOG_MODE,
        PorkchopMode::SD_FORMAT,
    };
    for (PorkchopMode mode : modes) {
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(kFullMhz, settledMhz(quietIn(mode)), "mode should stay at 240");
    }
}

void test_unknown_mode_stays_at_full_clock(void) {
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, settledMhz(quietIn(static_cast<PorkchopMode>(200))));
}

void test_background_work_keeps_full_clock_on_idle_screen(void) {
    Inputs in = quietIn(PorkchopMode::IDLE);
    in.reconActive = true;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, settledMhz(in));

    in = quietIn(PorkchopMode::IDLE);
    in.freeRange = true;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, settledMhz(in));

    in = quietIn(PorkchopMode::IDLE);
    in.c5Active = true;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, settledMhz(in));

    in = quietIn(PorkchopMode::IDLE);
    in.wifiConnected = true;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, settledMhz(in));
}

void test_starts_at_full_clock_until_quiet_period_ends(void) {
    Governor g;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(quietIn(PorkchopMode::IDLE), kQuietMs * 3));
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(quietIn(PorkchopMode::IDLE), kQuietMs * 4 - 1));
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(quietIn(PorkchopMode::IDLE), kQuietMs * 4));
}

void test_input_raises_at_once_and_restarts_quiet_period(void) {
    Governor g;
    Inputs in = quietIn(PorkchopMode::CHARGING);
    g.raise(0);
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(in, 20000));

    in.inputActive = true;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(in, 20033));
    in.inputActive = false;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(in, 20033 + kQuietMs - 1));
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(in, 20033 + kQuietMs));
}

void test_mode_change_raises_at_once_and_restarts_quiet_period(void) {
    Governor g;
    Inputs in = quietIn(PorkchopMode::CHARGING);
    g.raise(0);
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(in, 20000));

    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.raise(20010));
    in.mode = PorkchopMode::MENU;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(in, 20010 + kQuietMs - 1));
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(in, 20010 + kQuietMs));
}

void test_end_of_background_work_starts_quiet_period(void) {
    Governor g;
    Inputs in = quietIn(PorkchopMode::IDLE);
    in.reconActive = true;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(in, 90000));
    in.reconActive = false;
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(in, 90033));
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(in, 90000 + kQuietMs));
}

void test_quiet_period_survives_millis_wrap(void) {
    Governor g;
    Inputs in = quietIn(PorkchopMode::IDLE);
    const uint32_t beforeWrap = 0xFFFFFFFFu - 999u;  // 1000 ms before millis() wraps
    g.raise(beforeWrap);
    TEST_ASSERT_EQUAL_UINT32(kFullMhz, g.update(in, beforeWrap + kQuietMs - 1));
    TEST_ASSERT_EQUAL_UINT32(kIdleMhz, g.update(in, beforeWrap + kQuietMs));
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_quiet_screens_settle_at_idle_clock);
    RUN_TEST(test_working_modes_stay_at_full_clock);
    RUN_TEST(test_unknown_mode_stays_at_full_clock);
    RUN_TEST(test_background_work_keeps_full_clock_on_idle_screen);
    RUN_TEST(test_starts_at_full_clock_until_quiet_period_ends);
    RUN_TEST(test_input_raises_at_once_and_restarts_quiet_period);
    RUN_TEST(test_mode_change_raises_at_once_and_restarts_quiet_period);
    RUN_TEST(test_end_of_background_work_starts_quiet_period);
    RUN_TEST(test_quiet_period_survives_millis_wrap);
    return UNITY_END();
}

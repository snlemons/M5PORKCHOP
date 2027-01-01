// Test the backlight levels: charging mode has its own, and dimming never brightens.

#include <unity.h>

#include "../../src/ui/screen_brightness.h"

using ScreenBrightness::dimmed;
using ScreenBrightness::kChargingLevel;
using ScreenBrightness::lit;

void setUp(void) {}
void tearDown(void) {}

void test_lit_follows_brightness_setting(void) {
    TEST_ASSERT_EQUAL_UINT8(25, lit(PorkchopMode::IDLE, 10));
    TEST_ASSERT_EQUAL_UINT8(127, lit(PorkchopMode::SETTINGS, 50));
    TEST_ASSERT_EQUAL_UINT8(204, lit(PorkchopMode::WARHOG_MODE, 80));
    TEST_ASSERT_EQUAL_UINT8(255, lit(PorkchopMode::MENU, 100));
}

void test_charging_ignores_brightness_setting(void) {
    TEST_ASSERT_EQUAL_UINT8(10, lit(PorkchopMode::CHARGING, 10));
    TEST_ASSERT_EQUAL_UINT8(10, lit(PorkchopMode::CHARGING, 100));
}

void test_dimming_uses_dim_level(void) {
    TEST_ASSERT_EQUAL_UINT8(12, dimmed(204, 5));
    TEST_ASSERT_EQUAL_UINT8(51, dimmed(204, 20));
    TEST_ASSERT_EQUAL_UINT8(127, dimmed(204, 50));
}

void test_dimming_keeps_charging_level(void) {
    for (int percent = 5; percent <= 100; percent += 5) {
        TEST_ASSERT_EQUAL_UINT8(10, dimmed(kChargingLevel, percent));
    }
}

void test_dimming_never_brightens(void) {
    for (int brightness = 0; brightness <= 100; brightness++) {
        const uint8_t level = lit(PorkchopMode::IDLE, brightness);
        for (int dim = 0; dim <= 100; dim++) {
            TEST_ASSERT_LESS_OR_EQUAL_UINT8(level, dimmed(level, dim));
        }
    }
    TEST_ASSERT_EQUAL_UINT8(25, dimmed(lit(PorkchopMode::IDLE, 10), 50));
}

void test_dim_level_zero_is_off(void) {
    TEST_ASSERT_EQUAL_UINT8(0, dimmed(204, 0));
    TEST_ASSERT_EQUAL_UINT8(0, dimmed(kChargingLevel, 0));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_lit_follows_brightness_setting);
    RUN_TEST(test_charging_ignores_brightness_setting);
    RUN_TEST(test_dimming_uses_dim_level);
    RUN_TEST(test_dimming_keeps_charging_level);
    RUN_TEST(test_dimming_never_brightens);
    RUN_TEST(test_dim_level_zero_is_off);
    return UNITY_END();
}

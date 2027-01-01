```
 ██▓███   ▒█████   ██▀███   ██ ▄█▀ ▄████▄   ██░ ██  ▒█████   ██▓███  
▓██░  ██▒▒██▒  ██▒▓██ ▒ ██▒ ██▄█▒ ▒██▀ ▀█  ▓██░ ██▒▒██▒  ██▒▓██░  ██▒
▓██░ ██▓▒▒██░  ██▒▓██ ░▄█ ▒▓███▄░ ▒▓█    ▄ ▒██▀▀██░▒██░  ██▒▓██░ ██▓▒
▒██▄█▓▒ ▒▒██   ██░▒██▀▀█▄  ▓██ █▄ ▒▓▓▄ ▄██▒░▓█ ░██ ▒██   ██░▒██▄█▓▒ ▒
▒██▒ ░  ░░ ████▓▒░░██▓ ▒██▒▒██▒ █▄▒ ▓███▀ ░░▓█▒░██▓░ ████▓▒░▒██▒ ░  ░
▒▓▒░ ░  ░░ ▒░▒░▒░ ░ ▒▓ ░▒▓░▒ ▒▒ ▓▒░ ░▒ ▒  ░ ▒ ░░▒░▒░ ▒░▒░▒░ ▒▓▒░ ░  ░
░▒ ░       ░ ▒ ▒░   ░▒ ░ ▒░░ ░▒ ▒░  ░  ▒    ▒ ░▒░ ░  ░ ▒ ▒░ ░▒ ░     
░░       ░ ░ ░ ▒    ░░   ░ ░ ░░ ░ ░         ░  ░░ ░░ ░ ░ ▒  ░░       
             ░ ░     ░     ░  ░   ░ ░       ░  ░  ░    ░ ░           
                                  ░                                  
                        [ UNIT TEST SUITE ]
```

--[ Contents

    1 - What is this
    2 - Test Structure
    3 - Running Tests
        3.1 - Local Execution
        3.2 - CI Pipeline
    4 - Test Coverage
    5 - Adding New Tests
    6 - Mocking Strategy
    7 - Coverage


--[ 1 - What is this

    You're looking at the unit test suite for PORKCHOP. Every serious
    project needs tests, even one with an ASCII pig mascot.

    Tests run on native platform (Linux) using Unity test framework via
    PlatformIO. We test pure logic - no hardware dependencies, no ESP32
    needed. Just raw C++ getting poked with asserts until it proves it
    works.

    String validation, channel helpers, RSSI conversion, time units, GPS
    distance, NMEA parsing, beacon parsing, string escaping, MAC utilities,
    PCAP structure, deauth frames, handshake capture rules, SD card writes,
    CPU clock policy, screen brightness, and the whole XP/leveling system. If
    you break something, you'll know before CI yells at you.


--[ 2 - Test Structure

    The test/ folder is laid out like this:

    +---------------------------------------------------------+--------------------------+
    | Path                                                    | What it does             |
    +---------------------------------------------------------+--------------------------+
    | mocks/mock_arduino.h                                    | Arduino type stubs       |
    | mocks/mock_esp_wifi.h                                   | ESP32 WiFi type stubs    |
    | mocks/mock_preferences.h                                | NVS storage mock         |
    | mocks/testable_functions.h                              | Pure functions to test   |
    +---------------------------------------------------------+--------------------------+
    | test_beacon/test_beacon_parsing.cpp                     | Beacon parsing           |
    | test_c5_uart_markers/test_c5_uart_markers.cpp           | C5 UART log markers      |
    | test_cpu_clock/test_cpu_clock.cpp                       | CPU clock policy         |
    | test_distance/test_distance.cpp                         | GPS distance             |
    | test_gps_nmea/test_gps_nmea.cpp                         | NMEA checksums, fix gate |
    | test_mac_utils/test_mac_utils.cpp                       | MAC/PCAP/deauth          |
    | test_oink_capture_filters/test_oink_capture_filters.cpp | OINK capture rules       |
    | test_screen_brightness/test_screen_brightness.cpp       | Lit and dimmed backlight |
    | test_sd_driver/test_sd_driver.cpp                       | lib/SD vs a fake card    |
    | test_string_escape/test_string_escape.cpp               | XML/CSV escaping         |
    | test_utils/test_utils.cpp                               | Utility functions        |
    | test_xp/test_xp_levels.cpp                              | XP system                |
    +---------------------------------------------------------+--------------------------+


    Each test lives in its own subdirectory so PlatformIO compiles them
    separately. This avoids linker conflicts with setUp/tearDown/main.

    The mocks/ folder fakes enough Arduino/ESP32 types that we can
    compile and run on a regular Linux box without the actual hardware.


--[ 3 - Running Tests


----[ 3.1 - Local Execution

    You need gcc/g++ for native builds. On Linux/macOS:

        # Run all tests
        $ pio test -e native

        # Run specific test file
        $ pio test -e native -f test_xp

        # Verbose output (see what's actually happening)
        $ pio test -e native -v

        # With coverage report
        $ pio test -e native_coverage

    Windows users: tests run in CI. We don't test on Windows locally
    because life is too short for MSYS2 configuration.


----[ 3.2 - CI Pipeline

    GitHub Actions runs tests automatically on:

        * Push to main
        * Pull requests

    The workflow (.github/workflows/test.yml) runs `pio test -e native`.
    One failing test fails the job. Firmware builds are a separate workflow
    (build.yml). CI doesn't measure coverage.


--[ 4 - Test Coverage

    We test pure logic that can be extracted from hardware dependencies:

    +--------------------+--------------------------------------------+
    | Module             | Functions Tested                           |
    +--------------------+--------------------------------------------+
    | XP System          | calculateLevel(), getXPForLevel(),         |
    |                    | getXPToNextLevel(), getLevelProgress(),    |
    |                    | achievement bitfield math                  |
    +--------------------+--------------------------------------------+
    | Distance           | haversineMeters() GPS distance calc        |
    |                    | (edge cases: poles, meridian, equator)     |
    +--------------------+--------------------------------------------+
    | Features           | isRandomizedMAC(), parseBeaconInterval(),  |
    |                    | parseCapability()                          |
    +--------------------+--------------------------------------------+
    | Beacon Parsing     | IE extraction, beacon frame building,      |
    |                    | malformed frame handling                   |
    +--------------------+--------------------------------------------+
    | Utilities          | SSID validation, channel/frequency math,   |
    |                    | RSSI quality, ms/TU time conversion        |
    +--------------------+--------------------------------------------+
    | String Escaping    | escapeXML(), escapeCSV(), needsCSVQuoting()|
    |                    | XML entity escaping, CSV quoting rules     |
    +--------------------+--------------------------------------------+


    Hardware-dependent code (WiFi promiscuous mode, BLE stack, display
    driver) is not unit tested. Those get tested on actual hardware
    like nature intended.


--[ 5 - Adding New Tests

    Want to add tests? Good. Here's the ritual:

        1. Create test/test_<module>/test_<module>.cpp (own subfolder)

        2. Include the essentials:

            #include <unity.h>
            #include "../mocks/testable_functions.h"

        3. Add setup/teardown (even if empty):

            void setUp(void) {}
            void tearDown(void) {}

        4. Write test functions (prefix with test_):

            void test_myFunction_shouldDoThing(void) {
                int result = myFunction(42);
                TEST_ASSERT_EQUAL(expected, result);
            }

        5. Register tests in main():

            int main(void) {
                UNITY_BEGIN();
                RUN_TEST(test_myFunction_shouldDoThing);
                return UNITY_END();
            }

    The function must be pure (no side effects, no hardware) to be
    testable this way. If it touches WiFi/BLE/Display, you can't unit
    test it. Extract the logic to a pure function and test that.


--[ 6 - Mocking Strategy

    We fake just enough to make tests compile:

    mock_arduino.h
        String class, millis(), delay(), Serial.printf()
        GPIO stubs, random(), map()

    mock_esp_wifi.h
        wifi_auth_mode_t enum
        wifi_ap_record_t struct
        wifi_promiscuous_pkt_t struct

    mock_preferences.h
        Full Preferences class with std::map backend
        Stores key/value pairs in memory
        Survives within test but resets between runs

    testable_functions.h
        Pure functions extracted from core modules
        calculateLevel(), haversineMeters(), isRandomizedMAC()
        Beacon parsing utilities

    The mocks don't simulate real behavior. They just provide enough
    type definitions and stubs that the code compiles. Real behavior
    testing happens on hardware.

    The exception is test_sd_driver: it has its own simulated card, and its
    stub headers live in its own folder so their names match the driver's
    includes.


--[ 7 - Coverage

    Aim for 70% line coverage. CI doesn't check it, so run
    `pio test -e native_coverage` and read the result with lcov (Linux only).


==[EOF]==

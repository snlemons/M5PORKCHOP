// SD driver write tests
// Runs the real write code from lib/SD against a simulated SPI card.

#include <unity.h>
#include <deque>
#include <map>
#include <vector>
#include "Arduino.h"

// Included as source to reach the driver's file-local card table.
#include "../../lib/SD/src/sd_diskio.cpp"
extern "C" {
#include "../../lib/SD/src/sd_diskio_crc.c"
}

// ============================================================================
// Simulated card
// ============================================================================

static const uint8_t ACCEPTED = 0xE5;  // the top three bits of a reply are undefined
static const uint32_t SECTOR = 100;
static const uint32_t FOREVER = UINT32_MAX;

struct SimCard {
    // Behaviour, set by each test
    uint32_t blockBusy = 20;        // bytes of busy after an accepted block
    uint32_t stopBusy = 20;         // bytes of busy after Stop Tran
    uint8_t releaseByte = 0xFF;     // first byte after busy; DO can rise partway through it
    int rejectFrom = -1;            // first data block to reject, counting every attempt
    int rejectCount = 0;
    uint8_t rejectToken = 0;
    uint8_t status = 0;             // second byte of the CMD13 reply

    // What happened
    std::map<uint32_t, std::vector<uint8_t>> disk;
    std::map<int, int> commands;    // command number -> times handled
    int commandsWhileBusy = 0;
    int blocksSeen = 0;
    int stopTokens = 0;
    bool selected = false;
    uint32_t clockUs = 0;           // one byte on the bus takes 1 us

    uint8_t transfer(uint8_t in) {
        if (++clockUs > 10000000) {
            TEST_FAIL_MESSAGE("driver never gave up");
        }
        bool wasBusy = busy > 0;
        uint8_t out = 0xFF;
        if (idleBeforeBusy > 0) {
            idleBeforeBusy--;
        } else if (busy > 0) {
            out = 0x00;
            if (busy != FOREVER && --busy == 0) releasing = true;
        } else if (releasing) {
            out = releaseByte;
            releasing = false;
        } else if (selected && !replies.empty()) {
            out = replies.front();
            replies.pop_front();
            if (busyAfterReply && replies.empty()) {
                busyAfterReply = false;
                busy = blockBusy;
            }
        }
        if (!selected) return 0xFF;
        receive(in, wasBusy);
        return out;
    }

    void select(bool on) {
        selected = on;
        packet.clear();
        if (!on) replies.clear();
    }

private:
    enum { IDLE, WAIT_TOKEN, DATA } state = IDLE;
    uint32_t busy = 0;
    uint32_t idleBeforeBusy = 0;
    bool releasing = false;
    bool busyAfterReply = false;
    bool multi = false;
    bool rejected = false;
    uint32_t address = 0;
    uint32_t written = 0;
    std::vector<uint8_t> packet;
    std::deque<uint8_t> replies;

    void receive(uint8_t in, bool wasBusy) {
        if (state == DATA) {
            packet.push_back(in);
            if (packet.size() == 514) finishBlock();
            return;
        }
        if (packet.empty()) {
            if (state == WAIT_TOKEN && in == (multi ? 0xFC : 0xFE)) {
                state = DATA;
                return;
            }
            if (state == WAIT_TOKEN && multi && in == 0xFD) {
                stopTokens++;
                state = IDLE;
                idleBeforeBusy = 1;
                busy = stopBusy;
                return;
            }
            if ((in & 0xC0) != 0x40) return;
        }
        packet.push_back(in);
        if (packet.size() < 6) return;
        int command = packet[0] & 0x3F;
        uint32_t argument = ((uint32_t)packet[1] << 24) | (packet[2] << 16) | (packet[3] << 8) | packet[4];
        packet.clear();
        if (wasBusy) {
            commandsWhileBusy++;    // a busy card ignores commands
            return;
        }
        handle(command, argument);
    }

    void handle(int command, uint32_t argument) {
        commands[command]++;
        replies.assign({0xFF, 0x00});
        switch (command) {
            case 12:
                state = IDLE;
                break;
            case 13:
                replies.push_back(status);
                break;
            case 22:
                sendBlockCount();
                break;
            case 24:
            case 25:
                multi = (command == 25);
                address = argument;
                written = 0;
                rejected = false;
                state = WAIT_TOKEN;
                break;
        }
    }

    void sendBlockCount() {
        uint8_t count[4];
        for (int i = 0; i < 4; i++) count[i] = written >> (24 - 8 * i);
        uint16_t crc = CRC16((const char*)count, 4);
        replies.push_back(0xFE);
        replies.insert(replies.end(), count, count + 4);
        replies.push_back(crc >> 8);
        replies.push_back(crc & 0xFF);
    }

    void finishBlock() {
        int block = blocksSeen++;
        uint16_t crc = (packet[512] << 8) | packet[513];
        TEST_ASSERT_EQUAL_HEX16(CRC16((const char*)packet.data(), 512), crc);
        replies.clear();
        if (block >= rejectFrom && block < rejectFrom + rejectCount) {
            rejected = true;
            replies.push_back(rejectToken);
        } else if (!rejected) {     // nothing more is taken after a rejected block
            packet.resize(512);
            disk[address + written++] = packet;
            replies.push_back(ACCEPTED);
            busyAfterReply = true;
        }
        packet.clear();
        state = multi ? WAIT_TOKEN : IDLE;
    }
};

static SimCard sim;
static SPIClass bus;
static ardu_sdcard_t card;
static std::vector<uint8_t> data;

uint8_t SPIClass::transfer(uint8_t out) { return sim.transfer(out); }
uint32_t millis() { return sim.clockUs / 1000; }
void delay(uint32_t ms) { sim.clockUs += ms * 1000; }
void digitalWrite(uint8_t, uint8_t level) { sim.select(level == LOW); }

static void resetCard() {
    sim = SimCard();
    card = ardu_sdcard_t();
    card.spi = &bus;
    card.type = CARD_SDHC;
    card.supports_crc = true;
    s_cards[0] = &card;
}

static bool writeBlocks(int count) {
    return ff_sd_write(0, data.data(), SECTOR, count) == RES_OK;
}

static void assertOnCard(int count) {
    TEST_ASSERT_EQUAL(count, sim.disk.size());
    for (int i = 0; i < count; i++) {
        TEST_ASSERT_EQUAL(512, sim.disk[SECTOR + i].size());
        TEST_ASSERT_EQUAL_MEMORY(&data[i * 512], sim.disk[SECTOR + i].data(), 512);
    }
}

void setUp(void) {
    data.resize(16 * 512);
    for (size_t i = 0; i < data.size(); i++) data[i] = i * 31 + i / 512;
    resetCard();
}

void tearDown(void) {
    // No teardown needed
}

// ============================================================================
// Good writes
// ============================================================================

void test_multi_write_waits_for_late_busy_after_stop(void) {
    int falseFailures = 0;
    int commandsWhileBusy = 0;
    for (uint8_t releaseByte : {0xFF, 0x7F, 0x01}) {
        for (uint32_t busy = 0; busy <= 64; busy++) {
            resetCard();
            sim.stopBusy = busy;
            sim.releaseByte = releaseByte;
            if (!writeBlocks(4)) falseFailures++;
            commandsWhileBusy += sim.commandsWhileBusy;
            assertOnCard(4);
            TEST_ASSERT_EQUAL(1, sim.stopTokens);
            TEST_ASSERT_FALSE(sim.selected);
        }
    }
    TEST_ASSERT_EQUAL_MESSAGE(0, falseFailures, "good writes reported as failed");
    TEST_ASSERT_EQUAL_MESSAGE(0, commandsWhileBusy, "commands sent while the card was busy");
}

void test_multi_write_slow_card(void) {
    sim.blockBusy = 100000;
    sim.stopBusy = 250000;
    TEST_ASSERT_TRUE(writeBlocks(8));
    TEST_ASSERT_EQUAL(0, sim.commandsWhileBusy);
    TEST_ASSERT_EQUAL(1, sim.commands[13]);
    assertOnCard(8);
}

void test_single_write(void) {
    for (uint32_t busy = 0; busy <= 64; busy++) {
        resetCard();
        sim.blockBusy = busy;
        TEST_ASSERT_TRUE(writeBlocks(1));
        TEST_ASSERT_EQUAL(0, sim.commandsWhileBusy);
        assertOnCard(1);
    }
}

// ============================================================================
// Rejected blocks
// ============================================================================

static void rejectBlocks(uint8_t token, int from, int count) {
    sim.rejectToken = token;
    sim.rejectFrom = from;
    sim.rejectCount = count;
}

static void checkSingleResent(uint8_t token) {
    rejectBlocks(token, 0, 1);
    TEST_ASSERT_TRUE(writeBlocks(1));
    TEST_ASSERT_EQUAL(2, sim.commands[24]);
    assertOnCard(1);
}

void test_single_write_resends_after_crc_error(void) {
    checkSingleResent(0x0B);
}

void test_single_write_ignores_undefined_reply_bits(void) {
    checkSingleResent(0xEB);
}

void test_single_write_gives_up_after_three_crc_errors(void) {
    rejectBlocks(0x0B, 0, 1000);
    TEST_ASSERT_FALSE(writeBlocks(1));
    TEST_ASSERT_EQUAL(3, sim.commands[24]);
    TEST_ASSERT_FALSE(sim.selected);
}

static void checkSingleFailsAtOnce(uint8_t token) {
    rejectBlocks(token, 0, 1);
    TEST_ASSERT_FALSE(writeBlocks(1));
    TEST_ASSERT_EQUAL(1, sim.commands[24]);
    TEST_ASSERT_FALSE(sim.selected);
}

void test_single_write_fails_on_write_error(void) {
    checkSingleFailsAtOnce(0x0D);
}

void test_single_write_fails_without_a_reply(void) {
    checkSingleFailsAtOnce(0xFF);
}

void test_single_write_fails_on_unknown_reply(void) {
    checkSingleFailsAtOnce(0x0F);  // well formed (xxx0sss1), but not a code the card should send
}

// A rejected block fails the whole write with no resend, and leaves the card usable.
static void checkMultiRejected(uint8_t token) {
    for (int block = 0; block < 8; block++) {
        resetCard();
        rejectBlocks(token, block, 1);
        TEST_ASSERT_FALSE(writeBlocks(8));
        TEST_ASSERT_EQUAL(1, sim.commands[25]);
        TEST_ASSERT_EQUAL(1, sim.commands[12]);
        TEST_ASSERT_EQUAL(block + 1, sim.blocksSeen);
        TEST_ASSERT_FALSE(sim.selected);
        assertOnCard(block);

        TEST_ASSERT_TRUE(writeBlocks(8));
        assertOnCard(8);
    }
}

void test_multi_write_fails_on_crc_error(void) {
    checkMultiRejected(0x0B);
}

void test_multi_write_fails_on_write_error(void) {
    checkMultiRejected(0x0D);
}

void test_multi_write_fails_without_a_reply(void) {
    checkMultiRejected(0xFF);
}

// ============================================================================
// Bad status and stuck cards
// ============================================================================

void test_bad_status_fails_the_write(void) {
    for (int count : {1, 4}) {
        resetCard();
        sim.status = 0x04;
        TEST_ASSERT_FALSE(writeBlocks(count));
        TEST_ASSERT_EQUAL(1, sim.commands[13]);
    }
}

static void checkStuck(int count) {
    TEST_ASSERT_FALSE(writeBlocks(count));
    TEST_ASSERT_FALSE(sim.selected);
    TEST_ASSERT_LESS_THAN(3000, millis());
}

void test_card_stuck_after_stop(void) {
    sim.stopBusy = FOREVER;
    checkStuck(4);
}

void test_card_stuck_after_block(void) {
    for (int count : {1, 4}) {
        resetCard();
        sim.blockBusy = FOREVER;
        checkStuck(count);
    }
}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_multi_write_waits_for_late_busy_after_stop);
    RUN_TEST(test_multi_write_slow_card);
    RUN_TEST(test_single_write);
    RUN_TEST(test_single_write_resends_after_crc_error);
    RUN_TEST(test_single_write_ignores_undefined_reply_bits);
    RUN_TEST(test_single_write_gives_up_after_three_crc_errors);
    RUN_TEST(test_single_write_fails_on_write_error);
    RUN_TEST(test_single_write_fails_without_a_reply);
    RUN_TEST(test_single_write_fails_on_unknown_reply);
    RUN_TEST(test_multi_write_fails_on_crc_error);
    RUN_TEST(test_multi_write_fails_on_write_error);
    RUN_TEST(test_multi_write_fails_without_a_reply);
    RUN_TEST(test_bad_status_fails_the_write);
    RUN_TEST(test_card_stuck_after_stop);
    RUN_TEST(test_card_stuck_after_block);

    return UNITY_END();
}

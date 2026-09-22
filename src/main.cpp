#include <Arduino.h>
#include <cstring>
#include <cctype>
#include "Hexapod.h"
#include "WalkButton.h"
namespace {
Hexapod robot;
WalkButton walkButton(RobotConfig::buttonDebounceMs);
bool initialized = false, startup = true;
char line[48]; size_t length = 0; bool overflow = false;
void command(char* text) {
    while (*text && isspace(static_cast<unsigned char>(*text))) ++text;
    char* end = text + strlen(text);
    while (end > text && isspace(static_cast<unsigned char>(end[-1]))) *--end = '\0';
    for (char* p = text; *p; ++p) *p = tolower(static_cast<unsigned char>(*p));
    if (!*text) return;
    if (!strcmp(text,"help")) Serial.println("Hold W in circuit to walk; release to stop. Commands: walk | stop | help | stand | crouch | up | down | center | status | test | test FL/ML/RL/FR/MR/RR");
    else if (!strcmp(text,"walk")) robot.walkForward();
    else if (!strcmp(text,"stop")) {
        if (robot.isWalking()) robot.stopWalking();
        else if (robot.isTesting()) robot.center();
        else Serial.println("Walking already stopped.");
    }
    else if (!strcmp(text,"status")) robot.status();
    else if (!strcmp(text,"stand")) { robot.stand(); Serial.println("Moving to STAND..."); }
    else if (!strcmp(text,"center")) { robot.center(); Serial.println("Moving to CENTER..."); }
    else if (!strcmp(text,"crouch")) { robot.crouch(); Serial.println("Moving to CROUCH test pose..."); }
    else if (!strcmp(text,"up")) { robot.bodyUp(); Serial.println("Moving to BODY UP test pose..."); }
    else if (!strcmp(text,"down")) { robot.bodyDown(); Serial.println("Moving to BODY DOWN test pose..."); }
    else if (!strcmp(text,"test")) robot.testAll();
    else if (!strncmp(text,"test ",5)) {
        const char* id = text + 5; while (*id == ' ') ++id;
        constexpr const char* names[] = {"fl","ml","rl","fr","mr","rr"};
        for (size_t i = 0; i < legCount; ++i)
            if (!strcmp(id,names[i])) { robot.testLeg(static_cast<LegID>(i)); return; }
        Serial.println("Unknown leg. Use FL ML RL FR MR RR.");
    } else Serial.println("Unknown command. Type help.");
}
void readSerial() {
    for (int budget = 64; budget > 0 && Serial.available(); --budget) {
        const char c = Serial.read();
        if (c == '\r' || c == '\n') {
            if (overflow) Serial.println("Command too long; discarded. Type help.");
            else { line[length] = '\0'; command(line); }
            length = 0; overflow = false;
        } else if (!overflow && (c == '\b' || c == 127)) { if (length) --length; }
        else if (c >= 32 && c <= 126 && !overflow) {
            if (length + 1 < sizeof(line)) line[length++] = c;
            else overflow = true;
        }
    }
}
}
void setup() {
    Serial.begin(115200);
    Serial.println("\r\n===========================\r\nHEXAPOD ROBOT\r\nV0.3 - TRIPOD SIMULATION\r\n===========================\r\nInitializing 6 legs...");
    pinMode(RobotConfig::forwardButtonPin, INPUT_PULLUP);
    initialized = robot.begin();
    if (!initialized) { Serial.println("ERROR: configuration/output initialization failed. Reset after fixing configuration."); return; }
    Serial.println("18 joints initialized.\r\nMoving to neutral stance..."); robot.stand();
}
void loop() {
    if (!initialized) { delay(10); return; }
    robot.update(millis());
    if (startup && !robot.isMoving()) { startup = false; Serial.println("READY\r\nType 'help' for commands."); }
    if (!startup) {
        // Only edges start/stop motion: a serial override stays in effect until
        // W is released and pressed again. A release also stops serial walk.
        if (walkButton.update(digitalRead(RobotConfig::forwardButtonPin) == LOW, millis())) {
            if (walkButton.pressed()) robot.walkForward();
            else robot.stopWalking();
        }
        readSerial();
    }
    delay(1);
}

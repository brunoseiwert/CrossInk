#include "Affirmation.h"

#include <Arduino.h>
#include <HalStorage.h>
#include <I18n.h>

#include <cctype>
#include <cstdint>
#include <cstring>

#include "CrossPointSettings.h"
#include "CrossPointState.h"

namespace {

constexpr const char* kAffirmationFilePath = "/affirmations/affirmations.txt";
constexpr const char* kBirthdayGreeting = "Alles Gute zum Geburtstag <3";

void setAffirmationText(const char* text) {
  strncpy(APP_STATE.affirmationText, text, CrossPointState::AFFIRMATION_MAX_CHARS);
  APP_STATE.affirmationText[CrossPointState::AFFIRMATION_MAX_CHARS] = '\0';
}

bool isLineSpace(uint8_t ch) { return ch == ' ' || ch == '\t'; }

bool copyTrimmedLine(char* lineBuf, uint16_t lineLen, bool overflowed, char* outText) {
  if (overflowed || lineLen == 0) {
    return false;
  }

  uint16_t start = 0;
  while (start < lineLen && isLineSpace(static_cast<uint8_t>(lineBuf[start]))) {
    start++;
  }
  uint16_t end = lineLen;
  while (end > start && isLineSpace(static_cast<uint8_t>(lineBuf[end - 1]))) {
    end--;
  }

  const uint16_t trimmedLen = end - start;
  if (trimmedLen == 0) {
    return false;
  }

  memcpy(outText, lineBuf + start, trimmedLen);
  outText[trimmedLen] = '\0';
  return true;
}

bool tryFinalizeLine(char* lineBuf, uint16_t lineLen, bool overflowed, uint32_t& validCount, char* chosenBuf) {
  char trimmedBuf[CrossPointState::AFFIRMATION_MAX_CHARS + 1] = {};
  if (!copyTrimmedLine(lineBuf, lineLen, overflowed, trimmedBuf)) {
    return false;
  }

  validCount++;
  if (random(static_cast<long>(validCount)) == 0) {
    strcpy(chosenBuf, trimmedBuf);
  }

  return true;
}

bool pickRandomAffirmationLine(char* outText) {
  HalFile file;
  if (!Storage.openFileForRead("AFF", kAffirmationFilePath, file)) {
    return false;
  }

  char lineBuf[CrossPointState::AFFIRMATION_MAX_CHARS + 1] = {};
  char chosenBuf[CrossPointState::AFFIRMATION_MAX_CHARS + 1] = {};
  uint16_t lineLen = 0;
  bool overflowed = false;
  uint32_t validCount = 0;

  while (file.available()) {
    const int r = file.read();
    if (r < 0) {
      break;
    }

    const uint8_t ch = static_cast<uint8_t>(r);
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      tryFinalizeLine(lineBuf, lineLen, overflowed, validCount, chosenBuf);
      lineLen = 0;
      overflowed = false;
      continue;
    }

    if (lineLen < CrossPointState::AFFIRMATION_MAX_CHARS) {
      lineBuf[lineLen++] = static_cast<char>(ch);
      lineBuf[lineLen] = '\0';
    } else {
      overflowed = true;
    }
  }

  tryFinalizeLine(lineBuf, lineLen, overflowed, validCount, chosenBuf);
  file.close();

  if (validCount == 0) {
    return false;
  }

  strcpy(outText, chosenBuf);
  return true;
}

}  // namespace

namespace Affirmation {

const char* textForSleepScreen() {
  if (!SETTINGS.enableAffirmations) {
    return nullptr;
  }

  char selected[CrossPointState::AFFIRMATION_MAX_CHARS + 1] = {};
  if (pickRandomAffirmationLine(selected)) {
    setAffirmationText(selected);
    return APP_STATE.affirmationText;
  }
  return tr(STR_DAILY_AFFIRMATION_FALLBACK);
}

bool isBirthdayToday() { return SETTINGS.enableBirthdayWish; }

const char* birthdayGreeting() { return kBirthdayGreeting; }

}  // namespace Affirmation

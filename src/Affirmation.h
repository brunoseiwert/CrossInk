#pragma once

namespace Affirmation {

// Returns the affirmation text to render on the sleep screen.
// A random non-empty line is selected each time sleep screen renders.
const char* textForSleepScreen();

// Returns whether the birthday wish overlay should be shown.
bool isBirthdayToday();

// Returns the birthday greeting message.
const char* birthdayGreeting();

}  // namespace Affirmation

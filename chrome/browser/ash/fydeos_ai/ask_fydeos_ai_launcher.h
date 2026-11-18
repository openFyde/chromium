// Copyright 2026 The FydeOS Authors

#ifndef CHROME_BROWSER_ASH_FYDEOS_AI_ASK_FYDEOS_AI_LAUNCHER_H_
#define CHROME_BROWSER_ASH_FYDEOS_AI_ASK_FYDEOS_AI_LAUNCHER_H_

#include <string>

class Profile;

namespace ash {

// Returns true if the "Ask FydeOS AI" entry point should be available for
// `profile`: the FydeAssistant feature is enabled and the user has not
// disabled it via the per-user preference.
bool IsAskFydeOSAIAvailable(Profile* profile);

// Launches the FydeOS AI System Web App in a fresh conversation with
// `selection_text` prefilled in the composer (no auto-submit) so the user
// can edit and send the question themselves.
void LaunchAskFydeOSAI(Profile* profile, const std::u16string& selection_text);

}  // namespace ash

#endif  // CHROME_BROWSER_ASH_FYDEOS_AI_ASK_FYDEOS_AI_LAUNCHER_H_

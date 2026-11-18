// Copyright (c) 2021 The FydeOS Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROMEOS_FYDEOS_PREFS_H_
#define CHROMEOS_FYDEOS_PREFS_H_

#include "fydeos/prefs/fydeos_pref_names.h"

class PrefRegistrySimple;
class PrefService;

namespace fydeos {

namespace prefs {

void RegisterLocalStatePrefs(PrefRegistrySimple* registry);
void RegisterProfilePrefs(PrefRegistrySimple* registry);

void KeepCurrentPrefs(PrefService* local_state);
void SetNotNecessaryForceTpmFallback(PrefService* local_state);

void ClearRebootMarkPrefs(PrefService* local_state);
void ClearOneShotProfilePrefs(PrefService* prefs);

// Returns whether the It2Me / remote-assistance confirmation dialog should be
// skipped. If the user has explicitly set kSkipRemoteAssistanceConfirmation it
// is honored; otherwise the default tracks enterprise enrollment (skip on
// enrolled devices, prompt on consumer devices).
bool ShouldSkipRemoteAssistanceConfirmation(PrefService* local_state);

} // prefs

} // fydeos
#endif /* ifndef FYDEOS_PREFS_H */

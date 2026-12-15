#pragma once

#include <Arduino.h>

// Mount LittleFS without automatic formatting. If the filesystem cannot be
// mounted, wait briefly for an explicit "format" command on Serial so existing
// data is never erased without confirmation.
bool storageBegin();

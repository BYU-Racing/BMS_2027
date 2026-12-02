#include <stdio.h>

enum ShutDownReason {
  NONE = 0
};

void TriggerShutdown(enum ShutDownReason reason);


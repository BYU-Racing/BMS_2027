# BMS C and C++ formatting guide

Use this style for hand-written BMS code, including unit tests and simulation code. The formatter reads the repo's
[`.clang-format`](../.clang-format).

## Indentation and line breaks

- Indent two spaces per level. Indent namespace contents and `case` and `default` labels. Indent class access labels
  two spaces from the class declaration and their members another two spaces.
- Use a 120-column limit. Wrap conditions before an outer `&&` or `||` when possible so each clause stays together.
- Fit several call arguments on each line when they fit. Align wrapped lines under the first argument when it starts on
  the call's opening line. Constructor initializers may also share a line.
- Put `*` and `&` next to the type, as in `const CellReading* reading` and `const PackReadings& pack`.
- Align consecutive declarations and assignments in columns. A blank line starts a new group for both. Put a standalone
  `//` or `/* ... */` comment between sets of assignments to align each set separately. Declaration names can still align
  across comments.
- Wrap prose comments at word boundaries. Indent preprocessor directives to match the surrounding code. The formatter
  preserves the indentation you give directives.
- Trailing commas in multiline initializer lists are optional.

## Braces and control flow

Put a space before the opening brace and keep it on the same line as the declaration or control statement. Start the
body on the next line and put the closing brace on its own line. Use `} else {` and `} else if (...) {` when joining
braced branches.

Every `for`, `while`, and `do` body needs braces. An `if`, `else if`, or `else` body needs braces when it spans multiple
lines, starts on the next line, or contains an assignment such as `=` or `+=`. A branch with one statement can omit
braces when the whole branch fits on one line. Returns, calls, `++`, and `--` qualify.

```cpp
if (module == nullptr) return false;
if (sensor_missing) ++missing_sensor_count;

if (sensor_missing) {
  inputs.temperatureSensorsPresent = false;
}

if (cell_voltage_mV > maximum_allowed_cell_voltage_mV
    || (module_temperature_dC > maximum_allowed_module_temperature_dC && temperature_sensor_present)) {
  disable_charging();
}

for (auto& module : modules) {
  clear_faults(module);
}
```

Add required braces while editing or reviewing. clang-format's brace insertion applies to short conditionals as well as
loops, so this configuration lets authors choose where to add braces.

## Include order

Separate the groups that apply with a blank line and use this order.

1. The source file's matching header, if it has one.
2. Order-dependent headers, in their required order. Add a short comment explaining the dependency and protect the block
   with `clang-format off` and `clang-format on` so sorting preserves it.
3. Standard library headers, alphabetized.
4. All remaining headers, alphabetized. This includes vendor, platform, and BMS headers.

```cpp
#include "app_bridge.h"

// clang-format off: task.h requires definitions from FreeRTOS.h.
#include "FreeRTOS.h"
#include "task.h"
// clang-format on

#include <array>
#include <cstdint>

#include "can_bus.h"
#include "stm32g4xx_hal.h"
#include "validation.hpp"
```

Place the group boundaries yourself. The formatter preserves the blocks and sorts within them.

## Applying the formatter

Run **Format Document** manually for hand-written files in VS Code. Format on save is off. Use clang-format 22 or newer,
or an editor formatter built with a compatible version.

- Keep CubeMX-generated code in its original style. Inside a CubeMX file, select only the hand-written lines between
  `USER CODE BEGIN` and `USER CODE END`, run **Format Selection**, and check that the diff stays within those sections.
- Leave generated CAN files in `app/can/generated/` in the generator's style. The directory has its own formatter config
  that disables formatting.
- Leave vendor code in `Drivers/` and `Middlewares/` out of bulk formatting. When ready, apply the BMS rules to
  hand-written code in one dedicated formatting commit.

To check a hand-written file without editing it, run this from the repo root with `clang-format` on `PATH`.

```powershell
clang-format --style=file --dry-run --Werror app/tasks/app_bridge.cpp
```

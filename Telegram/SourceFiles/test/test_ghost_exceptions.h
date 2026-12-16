/*
This file is part of SleepyGram Desktop.

For license and copyright information please follow this link:
https://github.com/slpkbt/SleepyGram/blob/dev/LEGAL
*/
#pragma once

#include "base/basic_types.h"

namespace Test {

class Runner;

// Verifies Ghost Mode chat and folder exceptions: selection matching,
// JSON normalization and legacy settings compatibility.
void AppendGhostExceptionsSelfTest(not_null<Runner*> runner);

} // namespace Test

/*
This file is part of SleepyGram Desktop.

For license and copyright information please follow this link:
https://github.com/slpkbt/SleepyGram/blob/dev/LEGAL
*/
#pragma once

namespace Test {

class Runner;

// Verifies the app accessibility layer: Provider to QAccessible bridge,
// stable child identity across reorder, queued actions, selection, events,
// and the real DiscreteSlider tab list (AT actions plus keyboard).
void AppendAccessibilitySelfTest(not_null<Runner*> runner);

} // namespace Test

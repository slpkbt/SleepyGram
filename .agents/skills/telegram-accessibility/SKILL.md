---
name: telegram-accessibility
description: Implement, review, and test screen-reader and UI Automation accessibility in SleepyGram (Telegram Desktop fork) for NVDA, JAWS, and Windows Narrator. Use for accessible names, roles, states, actions, focus order, keyboard navigation, announcements, painted-cell providers, menus, reactions, emoji pickers, forwarding, settings, or accessibility self-tests.
---

# SleepyGram accessibility

Use this skill whenever a task touches keyboard or screen-reader access in SleepyGram. The goal is not "some accessibility properties" — it is that a screen-reader user can complete the whole task: enter, understand, navigate, activate, cancel, recover from errors, and return to where they were.

## Project goal: accessible by default

SleepyGram's goal, unlike other Telegram Desktop forks, is to become **fully usable by blind and screen-reader users**. Accessibility is part of the feature, not an optional extra or a later cleanup.

- **Do not change the visible interface for accessibility.** Accessibility work exposes the existing UI through semantic roles, names, states, actions and focus order; it must not redesign or visibly change the client for sighted users. A visible UI change or a change in visible behaviour (even one that happens only while screen-reader mode is enabled) is allowed only after asking the user first — always, every time, before making it. If the existing interface needs a visible change to become accessible, explain why and get approval instead of changing it silently.
- **Screen readers we keep in mind.** NVDA is the most common Windows screen reader and the usual test reference, but it is not the only target: JAWS and **Windows Narrator** (built into Windows, no installation needed) are first-class too. Rely on standard Qt/UI Automation roles, states and events instead of NVDA-specific workarounds, and check Narrator/JAWS where available.
- **Make new features accessible while building them.** When adding a feature, add its accessible roles/names/states/actions and keyboard path together with the feature where practical. A feature that only works with a mouse is incomplete; a screen-reader user should be able to find it, understand it, operate it, and recover from it.
- **When returning to existing code, check its accessibility too.** If you touch a function, screen, menu, list, or widget for another task and notice its accessibility path is missing or broken, improve it in the same change when feasible. If it already works, keep it that way (add a regression check when practical).
- **Tests confirm mechanics; real screen-reader checks are recommended later.** You can verify behavior with the Debug build and automated `-testagent` checks. Testing with a real screen reader and ideally a real blind user (NVDA, plus JAWS/Narrator where available) is recommended later — it is **not a hard blocker** for committing or continuing work. Record the truth: "automated checks pass; real screen-reader check pending" is a valid status. Do not force manual testing when it is not possible.
- **Be honest about gaps.** If a full fix is too large for the current change, do not silently ignore it and do not claim it is accessible: make the touched path as usable as is reasonable, then note the gap (file/function, what fails, how to reproduce, what remains) in `docs/accessibility-plan.md` or the task report. A written, known gap is fine; an unknown or forgotten one is not.
- **Avoid "inaccessible by design" surfaces.** Painted cells, custom panels, popups, grids, sliders, drag-only shortcuts and canvas-like surfaces should use the patterns in this skill (Provider, real children, roles/states, keyboard handling) so they are operable without a mouse.
- **Ask when the path is unclear.** If you do not know how to make a surface accessible, check existing implementations in this repo, the lib_ui hooks, Unigram's reference peers, and the patterns below; if a product or architecture decision is still needed, ask the user with concrete options instead of guessing.

### Recommended accessibility bar for a feature

Before calling a feature finished, answer these questions and improve every "no" that is reasonable in the change:

1. Can the user **reach** it with keyboard and screen reader (Tab/arrows, focus not trapped behind popups, logical focus order)?
2. Does its focused control **announce what it is** (concise localized name, role, current value/state, position when relevant — no duplicated parent text)?
3. Can the user **operate every action** with Enter/Space/arrows and through the AT action interface, with the same result as mouse click (including destructive/confirm/cancel paths)?
4. Does the user **understand what changed** after an action (state/selection/value/name events, focus restored to the right place, announcement only when focus/state does not already say it)?
5. Are **disabled, hidden, empty, offscreen, loading and error** states exposed correctly (disabled announced and non-actionable, stale items never act on the wrong target)?
6. Is the result supported by the **Debug build and automated self-tests** where behavior can be asserted? If you could not run a real screen reader, say so plainly — real NVDA/JAWS/Narrator verification is recommended for later and does not block the change.

### If you find an inaccessible function while working nearby

1. Identify the user journey it blocks (use `docs/accessibility-journeys.md` as the map).
2. Pick the smallest correct pattern from this skill: standard control hooks, `Accessibility::Provider`, or real-child tree. Do not add a second parallel accessibility mechanism.
3. Wire role, name, state, action, keyboard and events; add/extend a self-test stage where useful; run the build and tests that are reasonable for the change.
4. If the surface cannot be fixed in this change, write the gap and a recommended follow-up into the plan/report; do not silently leave an inaccessible returned-to feature unflagged, and do not block unrelated work on it.

## Read first

- `AGENTS.md` — coding rules, comment rationing, file-format rules, build layout.
- `REVIEW.md` — mechanical style rules.
- `docs/accessibility-plan.md` — priorities, shared contracts, acceptance checklist.
- `docs/accessibility-journeys.md` — 28 real user journeys and edge cases.
- `docs/accessibility-upstream.md` — review of 53 upstream accessibility PRs and their pitfalls.
- `docs/accessibility-implementation.md` — what already exists in this fork and how to test it.
- `Telegram/SourceFiles/ui/accessibility/accessibility.h` and `.cpp` — the client-side Provider bridge.
- `Telegram/SourceFiles/test/test_accessibility.cpp` — the accessibility self-test.
- Upstream patterns in `Telegram/lib_ui/ui/accessible/` and `Telegram/lib_ui/ui/rp_widget.h` (`accessibility*` hooks).
- Reference implementation: Unigram (clone `https://github.com/UnigramDev/Unigram` outside the repo). Read `Telegram/Controls/Messages/ReactionsMenuFlyout.xaml.cs`, `EmojiMenuFlyout.xaml.cs`, `Telegram/Controls/Drawers/EmojiDrawer.xaml(.cs)`, `Telegram/Controls/Messages/ReactionsPanel.cs`, `ReactionButton.cs`, and `Telegram/Common/Automation.cs`.

## Two accessibility layers

SleepyGram has two layers. Prefer the existing working one; do not duplicate it.

1. **lib_ui hooks** on `Ui::RpWidget` for widgets that need a handful of virtual children or standard roles: `accessibilityRole`, `accessibilityName`, `accessibilityDescription`, `accessibilityState`, `accessibilityChildCount`, `accessibilityChildName/State/Rect/Role`, `accessibilityChildSupportsActions`, `accessibilityChildIdentity`, `accessibilityChildSetFocus/Activate`, `accessibilityChildFocused`, etc. Chats, message history, stories, boxes and standard controls already use this.
2. **`Ui::Accessibility::Provider`** in `ui/accessibility/` for painted grids, strips, lists and custom panels that need the full virtual-child model, selection, queued actions and targeted events. Implemented for emoji grid, reaction selector, GIF mosaic, stories row, discrete slider and peer list; use it as the model for new painted surfaces.

If a widget needs only a real child tree, a role and a name, a simple `accessibilityRole()` / `accessibilityName()` override (and keeping the real children reachable) is cheaper than a full Provider. If it paints many cells into one widget, use Provider.

## Provider contract

`Ui::Accessibility::Provider` lives in `ui/accessibility/accessibility.h`. Keep these invariants:

- **Stable ids.** Child ids must survive reorder, rename, section collapse/expand, filtering and reload while the item is the same logical item. Use a bit-packed kind/section/cell id (see `EmojiListWidget`), a document/message id, or a generation-scoped id (see `GifsListWidget`). Never use a plain current index as the id when rows can move.
- **O(1) or O(sections) lookup.** `a11yIndexOfChild(id)` must not scan every string; decode the id or walk sections. Never do O(n) child lookup inside another O(n) loop.
- **Query must be side-effect free.** `a11yChild`, names, states and rects must not download, submit, mark read, open media or mutate selection. Reading an emoji name must not load media.
- **Names are concise.** Name = label (plus position/count if useful). Do not put the panel name in every child description: repeating "Reactions" on every button is a bug. Position on each item once in the name ("Thumbs Up, 2 of 8") or via the platform's set-position support; never a repeated description.
- **States are accurate.** Set `focusable`, `focused`, `disabled`, `selectable`, `selected`, `checked`, `checkable`, `expandable`, `expanded` as applicable. The bridge adds disabled/hidden/offscreen/invisible from the widget and geometry, but the provider must supply per-item disabled/checked/selected.
- **Disabled items do nothing.** The bridge suppresses actions and selection when the root is disabled or the child reports `state.disabled`. Provider action handlers must still check disabled/invalid ids and never invoke a callback for them.
- **Real children vs virtual children.** `Child.widget` exposes a real QWidget child through its own accessible interface (standard buttons, scroll areas). Leave the scroll area as a real child and let the inner painted list implement Provider rather than flattening its thousands of cells into the parent. Do not return the same real widget as a child at the wrong parent level unless it is actually accessible through that tree.
- **Geometry from the layout you paint.** `Child.rect` is widget-local; the bridge converts to global and adds offscreen/invisible. Hidden/empty rects must be empty and stale rects must not stay hittable.
- **Actions resolve the target before dispatch.** `QAccessibleActionInterface::pressAction()` activates the item the AT referenced by id, even if the cursor is over another item or the model moved. `setFocusAction()` only moves focus/selection; it must not commit a reaction, send a message, mark read, pay, or open a dialog. Queue work off the UIA callback (`DispatchAction` does this) and guard lifetimes.
- **Structure events when content changes.** Call `Ui::Accessibility::StructureChanged(widget)` after append/remove/filter/expand/search result changes. Call `NameChanged`, `DescriptionChanged`, `ValueChanged`, `StateChanged`, `SelectionChanged`, `FocusChanged` with the child id when that child changes; unknown ids and foreign roots must be ignored safely.

## Event dispatch on Windows UIA

- Child events must target the child itself. In Qt 6.11 both routes reach it: the root QWidget with `event.setChild(index)` (matching lib_ui's `accessibilityChildFocused(index)` / `accessibilityChildNameChanged(index)` helpers), or a direct `QAccessibleEvent(virtualChildInterface, ...)` whose stored unique id the UIA bridge resolves through `event->accessibleInterface()`. `ui/accessibility/accessibility.cpp` uses `ResolveChildEvent` + `SendChildEvent` with the root QWidget; tests assert `event->object() == root` and `event->child() == index`.
- Never mix both styles on one event: `m_uniqueId` and `m_child` share a union, so calling `setChild()` on an event created from an interface pointer corrupts the id (QTBUG-105988). Keep the interface registered until delivery.
- Root-level events (focus leaves the widget, structure change, announcement) are sent with the widget as object and no child index.
- Focus-event ordering matters: emitting a child `FocusChanged` synchronously in `focusInEvent` lets Qt's own root focus event arrive afterwards, so NVDA reads only the root/grouping. Defer that announcement (`crl::on_main` / `base::call_delayed`) until focus has settled.
- `VirtualWidget::focusChild()` must trust `a11yFocusedChild()` and return null when it is 0. Never scan all children there. Likewise `childById` must resolve one id via `a11yIndexOfChild` instead of walking every sibling. A linear scan in a UIA callback over an emoji grid froze SleepyGram ("Not Responding") when focus moved; regression tests cover 200-child linear enumeration.
- `Announce(widget, text, assertive)` is for discrete spoken feedback (e.g. cancellation, "Saved", "Message forwarded") that is not already conveyed by focus moving or a state change. Do not double-announce a control name that focus already reads. Guard with `QAccessible::isActive()`.

## Focus and keyboard rules

- Separate **widget focus**, **browse/selection position**, **hover**, and **checked/selected state**. Mouse hover must not silently move keyboard focus or commit actions. Reading a child must not change state.
- **Entering a panel must announce the selected child.** When a widget gains focus and has a selected child, emit the child focus event (through root+`setChild`), not only a root focus event. Avoid sending both root and child focus events.
- **Expansion must move focus deliberately.** Opening a picker/strip from the keyboard, mouse, or AT must move focus into its interactive content (e.g. expanded reaction grid/list) once content is visible; clicking "More" with the mouse is no exception. If focus is already inside the scroll/search field, do not steal it. Use `base::call_delayed(0, ...)` or the widget's finish-show callback; guard with QPointer/lifetime.
- **Closing restores focus** to the opener or the logical item (message, story, button). If the item was deleted meanwhile, fall back to the nearest surviving item/list. Do not leave focus on a hidden/destroyed popup.
- **Menus and attached strips form one keyboard loop** (Unigram model): Tab from the menu moves into the reaction/effect strip; Up/Down from the first/last menu item returns to the strip; Tab from the strip returns to the menu; Up/Down from the strip moves to the first/last menu item; Left/Right moves within the strip; Escape closes the topmost layer only. When expanded, Up/Down/Left/Right operate the grid, not the strip. See `history_view_reactions_selector.cpp` `eventFilter`/`keyPressEvent`/`focusMenuItem`.
- Standard keys: arrows for local movement, Home/End for row/list ends, PageUp/PageDown for pages, Enter/Space activate, Escape cancels/closes top layer, Tab/Shift+Tab between regions. Respect RTL layouts (swap Left/Right). Do not hijack text editing in fields.
- Focus visuals must be visible (high contrast), the focused row must scroll into view before notifying, and offscreen rows must report offscreen rather than stealing focus.
- Keyboard path and mouse path must share the same command handler; do not duplicate business logic in accessibility methods. If mouse release resolves a row under the cursor, keyboard/AT must still act on the explicitly focused row.

## Painted surfaces checklist

When migrating a painted widget:

1. Build the flat child model from the same section/row data used for painting. Include only interactive items (cells, headers with actions, "+N", expand button, search shortcuts) and keep section math deterministic.
2. Pack stable ids and implement both directions: id -> index and index -> id/entry. `a11yChildCount` must not walk expensive strings; `a11yChild` must not iterate all cells.
3. Give each child the right role (`Button`, `CheckBox`, `ListItem`, `PageTab`, `MenuItem`) and state. Do not repeat parent/panel text in every child's description.
4. Reuse the layout hit-testing helper for rects so AT bounds, keyboard scroll, and mouse clicks agree.
5. Add keyboard handling on the painted widget (arrows/RTL/Home/End/Page/Enter/Space/Escape), focus in/out events, and action handlers for press/setFocus (queued via bridge).
6. Update names/states/structure when data changes (recents, search, skin tone, section expand, row append/remove/check).
7. Provide a real child for embedded standard controls (search field, scroll area) and ensure the parent chain carries role/name so the virtual children are reachable (e.g. Pane roles on panel containers).
8. Hide decorative icons/text from accessibility where a real control exists (standard Qt widgets already have UIA peers; avoid duplicate custom names on both parent and child).

## Menus, forwarding and send flows

- Popup menus are `Ui::PopupMenu` / `Ui::Menu`; items are real children with MenuItem role and action text as accessible name. Keep menu items keyboard reachable and announce selection changes. Checked actions must expose `checkable/checked` state (see `menu/menu_checked_action.cpp`); separators must not be focusable; disabled actions must be skipped by arrows and AT.
- Send/schedule menus (`menu/menu_send.cpp`): "Send silently", "Schedule message", "Send when online", "Reply to forward", "High quality", "Spoiler", caption/cover/price actions and the effect strip must all be traversable and named. Long-press on Send opens the same menu; keep the keyboard path working from the send button and from the menu itself.
- Forwarding/recipient boxes use `PeerListContent` inside `PeerListBox` and `PeerListsBox`: rows are painted and must implement Provider (List/ListItem or CheckBox when checkable), bounded lookup by row id, checked state from the delegate, disabled rows, search-result/filter updates, selection announcements on arrow keys, and press/Enter activation through the same controller click path. Search field and multi-select chips are real controls and remain separate focus stops. Row checkability is declared by the controller (`rowCheckable` / `rowToggleChecked`), never by a type check: Space (including with Ctrl) toggles checkable rows, Enter activates through `rowClicked`, and single-select recipient rows stay ListItems.
- In a multi-select recipient list, the row name must not repeat "checked"/"unchecked" if the state is already exposed; position/count belongs to the list. Changing a checkbox must emit a state change for that row; deleting/filtering rows must emit structure changes and resolve stale ids safely.
- For "Message forwarded" / "Scheduled" / errors, announce once via `Announce` only if no dialog/toast/focus change already conveys it.

## Testing and verification

Do not claim real screen-reader support just because it compiles. Use these verification levels and report honestly which ones you ran — automated checks are enough to continue, real screen-reader checks are recommended later, not mandatory:

1. **Debug build** (per AGENTS.md, never Release): target `Telegram` in `out`. Submodules must be synchronized with `python Telegram/build/sync_ayu_submodules.py` (CI does this) or the style generator fails on missing lib_ui fields. Avoid rebuilding all 1900+ targets when only a couple of .cpp files changed if you can compile the exact objects with `ninja -t commands` and re-run the link edge; if using Ninja normally, expect a long full rebuild after switching submodule commits. Build artifacts under `out/` are ignored and not committed.
2. **Automated `-testagent` self-test.** `test/test_accessibility.cpp` registers a scenario for `TDESKTOP_ACCESSIBILITY_SELF_TEST=1`. Run with a disposable workdir containing a `testing` file and an evidence directory:
   ```powershell
   $env:TDESKTOP_ACCESSIBILITY_SELF_TEST = '1'
   $env:QT_ACCESSIBILITY = '1'
   $env:TDESKTOP_TEST_EVIDENCE_DIR = 'D:/Temp/opencode/sg-a11y-evidence'
   & .\out\Debug\SleepyGram.exe -testagent -workdir D:/Temp/opencode/sg-a11y-portable
   ```
   Expect `SCENARIO_RESULT: PASS (failures: 0)` and `TEST_COMPLETE` in `test_log.txt`. Current suite: 19 stages covering real/root events, child index targeting, disabled/hidden/offscreen/empty state, stale ids and reorder, foreign/null/invalid selection, linear child lookup, and real `Ui::SettingsSlider` (selection, RTL, disabled, Home/End/Space, AT press). Extend this suite with a new stage for every fixed bug (regression first), and for every new Provider surface use a synthetic provider test at minimum plus a real-widget test where practical.
3. **Real screen-reader run — recommended later, not required to proceed.** On Windows, the usual pass is with NVDA (most common), plus JAWS and Windows Narrator (built into Windows) where available, and ideally a real blind user. This is the proof of actual speech/focus order; automated tests cannot replace it, but it is fine to commit with "real screen-reader check pending" and do it later. Launch with the reader running, open emoji panel, reactions context menu strip, expanded reactions, tab strips, stories, GIFs, forwarding/recipient box, send/schedule menu. Record exact speech on entry, arrow move, Tab, Enter/Space, Escape, and after closing (focus return). Check duplicate announcements ("Reactions" repeated per item is a bug), silent navigation, focus stuck on a grouping, and menu↔strip loops. Test scaling 100%/150% and narrow windows if layout changed. If a hang happens, attach `cdb -p PID -c "~*k; q"` or capture a dump from Task Manager before closing the process.

Useful evidence helpers:
- `Test::PressKey(widget, key)` for keyboard; `Qt::Key_Backtab` for Shift+Tab.
- `QAccessible::queryAccessibleInterface(widget)` in tests; track `QAccessible::installUpdateHandler` to count events; ignore `ObjectDestroyed` before touching interfaces.
- Temporary logs/evidence go in `D:/Temp/opencode`, not in the repo. Do not commit build outputs, crash dumps, or test logs.

## Common bugs to look for in review

- `focusChild()` scanning all children; `childById` walking all siblings; `a11yChild` formatting strings during hit-testing; O(n²) via helper loops.
- Child events sent on a virtual interface (object() null) so NVDA only reads the root grouping.
- Focus staying on the container after expand/press; Up/Down/Enter handled only on one state; Tab moving behind the popup; focus lost when popup closes.
- Description/name duplicated on every item ("Reactions", category, "button" repeated); unlocalized hardcoded English.
- Accessibility getter mutating selection/cursor, sending messages, opening media, or triggering downloads.
- Stale interface/id acting on a different row after reorder/removal; stale rect still hittable; reused index aliasing an old id.
- Disabled controls still advertising actions or accepting selection; hidden widgets leaving focusable children in the UIA tree; empty rects reported visible.
- Missing structure events after search/filter/section expand; missing state/selection/name events after toggles; events leaking to other roots or crashing on destroy.
- Unreal button labels: ensure decorative children have `AccessibilityView="Raw"` equivalent (do not add virtual children for purely decorative icons; standard child widgets can be role Pane/StaticText or ignored via a container without Provider).
- Violations of `AGENTS.md` / `REVIEW.md`: hardcoded sizes or colors, unnecessary comments, wrong line endings or BOM, banned casts, `auto`/return-type style — follow the repository instructions as written there.

## Definition of done

- The feature meets the "Recommended accessibility bar" above: reachable, announced, operable by keyboard and AT, understandable after changes, safe in edge states, and supported by automated checks where possible (with real screen-reader verification marked as recommended-later or an explicitly recorded gap).
- Roles, names (concise, localized), states, positions, actions (press/setFocus and any checked/expanded state) are correct for all visible items.
- Keyboard-only, mouse-only, and AT-only paths reach the same command with the same effect; hover/cursor position never redirects an AT action.
- Focus moves in on open/expand, stays visible while navigating, and returns on close/cancel; Escape only closes the top layer.
- Disabled, hidden, empty, offscreen, removed, reordered, searched, and RTL cases behave safely.
- Automated tests cover the new behavior and the regression that motivated it where practical; Debug build passes; real screen-reader speech is marked as recorded or "pending later check" honestly.
- Follow `AGENTS.md` and `REVIEW.md` for formatting, CRLF/LF and BOM rules, comment rationing, build layout and commit style — do not duplicate or override them here. Commit in small ordered units with plain-language messages; do not push before tests/user review unless explicitly asked.

# Accessibility in Telegram Desktop

[SleepyGram accessibility plan](accessibility-plan.md)

As of December 15, 2026, [rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pulls?q=is%3Apr+author%3Arezabakhshilaktasaraei) had submitted 53 pull requests. GitHub listed 28 as merged, 20 as open and 5 as closed without merging. This review includes sound and notification changes.

Test reports below often mention NVDA because that is what upstream authors tested; SleepyGram targets NVDA, JAWS, and Windows Narrator (built into Windows), not NVDA alone. Real screen-reader verification is recommended later and is not a blocker for automated test-backed work.

These AI-assisted summaries cover the diffs and descriptions available on that date, 96 comments, 27 reviews and 44 messages in code review threads. The links below each summary lead to nonempty messages grouped by type. Review counts include approvals without text. Test results reported by the author apply to the revision and environment they tested. Open pull requests may change.

## [#29808 — Introduce initial accessibility support to Telegram Desktop](https://github.com/telegramdesktop/tdesktop/pull/29808)

Merged · [Files changed (15)](https://github.com/telegramdesktop/tdesktop/pull/29808/files) · Comments (22) · Reviews (4) · Inline messages (4)

The author added a call to `InstallAccessibleFactory()` at application startup, gave `CountryInput` the button role, made it keyboard-focusable, and enabled Enter or the spacebar to open the country picker. Reviewer ilya-fedin asked the author to publish all changes needed to build locally and suggested that the `lib_webview` version might have been rolled back accidentally. The author replied that they had only updated the repository. After attempting a fix, the author asked for step-by-step help because the reviewer had now spotted changes in every `Telegram/ThirdParty` submodule. Before review, it is worth verifying that the project builds with the published dependency versions and that the diff includes only the intended submodule changes.

[1. CLAassistant](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3315951206) · [2. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3316055774) · [3. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3316057816) · [4. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3323053743) · [5. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3323163047) · [6. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3336997125) · [7. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3341401108) · [8. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3341439926) · [9. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3341804917) · [10. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3342136333) · [11. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3344603040) · [12. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3344631774) · [13. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3345355306) · [14. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3345382595) · [15. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3345400878) · [16. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3345421352) · [17. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3345437571) · [18. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3346585921) · [19. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3346618006) · [20. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3347376571) · [21. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3347500190) · [22. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#issuecomment-3347632596) · [23. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#discussion_r2366270370) · [24. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#discussion_r2386935884) · [25. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29808#discussion_r2366270832) · [26. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/29808#discussion_r2366284154)

## [#29964 — Accessibility: Add Value API, improve Slider, and refine Roles](https://github.com/telegramdesktop/tdesktop/pull/29964)

Merged · [Files changed (13)](https://github.com/telegramdesktop/tdesktop/pull/29964/files) · Comments (0) · Reviews (8) · Inline messages (15)

The author moved the `Dialog` role to the base class `Step` and added keyboard controls to `ContinuousSlider`. The arrow keys adjust the value in 1% increments, Page Up and Page Down in 10% increments, and Home and End jump to the minimum and maximum, respectively. As reviewer ilya-fedin suggested, the handler limits the value to the range from 0 to 1 after calling `_adjustCallback` and reports the result to the screen reader as a percentage when the value changes. Reviewer 23rd suggested using `clamp` for percentages, but only `accessibilityValue()` uses it in the final code. The key handler combines `min` and `max`. Moving formatting into a single function would ensure that the screen reader receives the same text when it queries the value and when it receives a notification.

[1. 23rd](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2483818443) · [2. 23rd](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2483819168) · [3. 23rd](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2483819343) · [4. 23rd](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2483819566) · [5. 23rd](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2483819643) · [6. 23rd](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2483819796) · [7. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2493648075) · [8. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2493649248) · [9. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2493649992) · [10. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2493667986) · [11. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2500802585) · [12. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2500819388) · [13. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2500819615) · [14. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2500819913) · [15. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/29964#discussion_r2501731054)

## [#30022 — Make chat filters sidebar accessible to screen readers](https://github.com/telegramdesktop/tdesktop/pull/30022)

Merged · [Files changed (3)](https://github.com/telegramdesktop/tdesktop/pull/30022/files) · Comments (3) · Reviews (6) · Inline messages (18)

The author added accessible names to the main menu and filter buttons. When the badge updates, `setAccessibleName` supplies the full count of unread chats even when the badge displays “99+”. When the count is zero, it supplies only the folder name. Reviewer ilya-fedin suggested assembling the label in code. Reviewer 23rd suggested putting the entire phrase, including the name and count, in the translation, and the diff implements that suggestion. When an NVDA user requested full UI Automation support, Aokromes suggested reporting gaps in issue #476. The virtual `PageTabList` tree and arrow-key navigation that the author described should be verified separately because the supplied diff shows neither.

[1. Nikita34196](https://github.com/telegramdesktop/tdesktop/pull/30022#issuecomment-3605768365) · [2. Aokromes](https://github.com/telegramdesktop/tdesktop/pull/30022#issuecomment-3606256479) · [3. CLAassistant](https://github.com/telegramdesktop/tdesktop/pull/30022#issuecomment-3608936567) · [4. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546007100) · [5. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546008388) · [6. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546009461) · [7. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546010725) · [8. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546011299) · [9. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546013906) · [10. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546014926) · [11. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546081254) · [12. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546081927) · [13. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546092743) · [14. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546252219) · [15. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546253214) · [16. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546269487) · [17. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546283106) · [18. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546285809) · [19. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2546309289) · [20. 23rd](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2607857360) · [21. 23rd](https://github.com/telegramdesktop/tdesktop/pull/30022#discussion_r2607860049)

## [#30169 — Add screen reader accessibility for chat list, message list, and selection lists](https://github.com/telegramdesktop/tdesktop/pull/30169)

Closed without merging · [Files changed (9)](https://github.com/telegramdesktop/tdesktop/pull/30169/files) · Comments (1) · Reviews (1) · Inline messages (1)

The author exposed chat, message, and country rows as virtual `ListItem` elements. For languages, the author used `RadioButton` with separate selection and focus states, although the description specifies `ListItem`. Reviewer ilya-fedin asked where the code in question was used. The discussion does not make clear which code the question referred to and contains no direct answer. The author reported that four separate PRs, one per list, replaced the closed PR (#30303–#30306). When adding virtual rows, it is worth moving index recalculation into a shared function. In the message history, `toggleMessageSelection` accounts for the unread message divider, while `showContextMenu` uses the focus index directly and may open the menu for an adjacent message after the divider.

[1. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/30169#issuecomment-3917949582) · [2. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30169#discussion_r2718152157)

## [#30303 — Add screen reader support for country select box](https://github.com/telegramdesktop/tdesktop/pull/30303)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30303/files) · Comments (1) · Reviews (0) · Inline messages (0)

The author exposed the countries returned by `current()` as virtual `ListItem` elements. Only in phone mode did the author add the country calling code to the spoken name and display it in a separate column. Contrary to the description, the author added the key `lng_sr_country_column_name` for the first column’s header. Reviewer john-preston thanked the author without making any technical comments. The discussion contains no reply from the author. When announcements are deferred, it is useful to recheck the position and focus, as `focusInEvent()` does before calling `accessibilityChildFocused()`, so the screen reader does not announce a row that is no longer current.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/30303#issuecomment-4266326495)

## [#30304 — Add screen reader support for language list](https://github.com/telegramdesktop/tdesktop/pull/30304)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30304/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author exposed languages as virtual `RadioButton` elements and combined `nativeName` and `name` in each row’s name. The `chosenIndex()` method determines which language has the `checked` flag, while `selected()` and `hasFocus()` together determine which row the screen reader treats as focused. The description lists `ListItem` and the `selected` state and says there are no new strings, although the code adds two localization keys for column headers. No discussion is included. The implementation illustrates why keyboard navigation should distinguish the current cursor position from the confirmed selection.

## [#30305 — Add screen reader support for chat list](https://github.com/telegramdesktop/tdesktop/pull/30305)

Merged · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/30305/files) · Comments (1) · Reviews (0) · Inline messages (0)

The author exposed rendered chat rows as virtual `ListItem` elements. For each row, `computeActiveColumns()` selects the nonempty fields from 23 possible fields. The key handlers shown contain no visible `hasFocus()` check for the arrow keys, page navigation, or the spacebar, despite the claim in the description. Reviewer john-preston said he would try to move at least the extensive column logic out of the widget, but it remains in `InnerWidget` in the supplied code. The discussion contains no reply from the author. It is useful to separate the rules for composing screen reader fields from input handling and focus management.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/30305#issuecomment-4449678927)

## [#30306 — Add screen reader support for message list](https://github.com/telegramdesktop/tdesktop/pull/30306)

Merged · [Files changed (5)](https://github.com/telegramdesktop/tdesktop/pull/30306/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author exposed messages to screen readers as virtual `ListItem` elements. For each message, `computeActiveColumns()` selects the nonempty fields from 46 possible fields. During keyboard navigation, `HistoryInner` uses the `_accessibilityFocusedItem` pointer to update the index and the same pointer to open the context menu. The materials include no reviewer comments or author replies, but the stated safeguard against a stale index after message deletion is incomplete. If the message lookup in `keyPressEvent()` fails, the old index and pointer remain in place. For dynamic lists, it is worth explicitly defining where focus moves when the current item is deleted.

## [#30340 — Add accessible name to search button in narrow layout](https://github.com/telegramdesktop/tdesktop/pull/30340)

Merged · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30340/files) · Comments (1) · Reviews (0) · Inline messages (0)

The author gave the `_searchForNarrowLayout` button an accessible name using `setAccessibleName(tr…lng_dlg_filter…)` so that in the narrow layout with the folder bar, the screen reader would announce “Search” instead of an unnamed button. The author’s test plan included navigating with Tab with the folder bar enabled. john-preston thanked the author and raised no issues. Test icon-only buttons in every layout where they appear.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/30340#issuecomment-3974743095)

## [#30350 — Rename accessibility lang keys to lng_sr_ prefix](https://github.com/telegramdesktop/tdesktop/pull/30350)

Closed without merging · [Files changed (8)](https://github.com/telegramdesktop/tdesktop/pull/30350/files) · Comments (1) · Reviews (0) · Inline messages (0)

The author proposed standardizing accessibility keys under the `lng_sr_` prefix. For the phone number, however, the author deleted `lng_phone_number` and used the existing `lng_new_contact_phone_number`, contrary to the description. Reviewer john-preston explained that new keys would deprive the application of existing translations and create duplicates on the cloud platform. Released versions still need the old keys. The author did not respond in the discussion, and the PR was closed without merging. Published localization keys must remain compatible with versions already installed, even when the string text stays the same.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/30350#issuecomment-3976695934)

## [#30445 — feat(accessibility): use ButtonMenu role for main menu buttons](https://github.com/telegramdesktop/tdesktop/pull/30445)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30445/files) · Comments (0) · Reviews (1) · Inline messages (0)

The author called `setIsMenuButton(true)` on the main menu buttons in the chat list and on the folder bar so that the screen reader receives the `ButtonMenu` role in both places. The accessible names and click handlers stayed the same. When several interface variants offer the same action, check that the button role is consistent across all of them.

## [#30758 — Engage chat search on typing instead of focus in screen reader mode](https://github.com/telegramdesktop/tdesktop/pull/30758)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30758/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author separated search focus from search activation through `searchActive()`, which uses `_searchEngaged` in screen reader mode and retains the `_searchHasFocus` check in normal mode. A nonempty query sets the flag. Clearing the text alone leaves it set, and `cancelSearch()` resets it. Contrary to the description, the mode check in the exit condition for an empty query applies only to Tab, so Backspace can still trigger this branch. When testing keyboard navigation, test each key separately with an empty query after deleting the text.

## [#30762 — Redirect chat list typing to the search field in screen reader mode](https://github.com/telegramdesktop/tdesktop/pull/30762)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30762/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author broadened the condition in `redirectToSearchPossible()` to `hasFocus() || _inner->hasFocus()`. When the chat list has focus, the existing `redirectKeyToSearch()` now moves focus to the search field and inserts the first character typed. The only addition to `InnerWidget` was a comment. Passing the event to the parent depends on the change in lib_ui#308 that stops `ElasticScroll` from swallowing unhandled keystrokes. When input is lost, check the entire event handling chain from the child widget to its parent.

## [#30763 — Add Chats accessibility automation id to the chat list](https://github.com/telegramdesktop/tdesktop/pull/30763)

Closed without merging · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30763/files) · Comments (12) · Reviews (0) · Inline messages (0)

The author proposed `setObjectName(u"Chats"_q)` to let users jump to the chat list with an NVDA hotkey. In response to a question from ilya-fedin, the author clarified that the original `AutomationId` was empty in Qt 5.15.19 and that Qt 6 would produce a path ending in `Chats`. The reviewer pointed out that `ClassName` was available through RTTI and questioned the need to label every widget manually. The author acknowledged that UIA works only on Windows but noted that the class name depends on the compiler and can change when a class is renamed. While discussing automatic generation of the identifier from an English string, ilya-fedin pointed out that the translation could change without any code changes. john-preston clarified that he had understood the proposal to mean defining constants manually. The author closed the PR in favor of generating `AutomationId` automatically from the chain of classes, with a backport to Qt 5.15 planned. This approach avoids manual labeling and reliance on translations that can change.

[1. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4732290204) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4740363184) · [3. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4740465371) · [4. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4741041345) · [5. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4741069415) · [6. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4745388607) · [7. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4745889328) · [8. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4748498347) · [9. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4750304233) · [10. john-preston](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4751779943) · [11. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4751794649) · [12. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/30763#issuecomment-4753929003)

## [#30769 — Support screen reader focus and activate on chat list rows](https://github.com/telegramdesktop/tdesktop/pull/30769)

Merged · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/30769/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author used `crl` to move focus and activation handling for virtual rows to the main thread, where `accessibilityChildIndexByIdentity()` looks up the row’s position again in case the rows have been reordered. An explicit `SetFocus` request runs without checking screen reader mode because the detector may not yet have recognized the client at startup. `defaultChildAt()` accounts for the collapsed Archive and `_skipTopDialog`. `selectChildByIndex()` clears the hover flags for auxiliary buttons to prevent row activation from accidentally deleting a hashtag. For deferred actions in a virtual list, it is important to locate the target again and prevent earlier mouse input from affecting the action.

## [#30772 — Expose chat folders strip as an accessible tab control](https://github.com/telegramdesktop/tdesktop/pull/30772)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30772/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author gave `TabListLayout` the `PageTabList` role and a vertical orientation. Locked folders remained ordinary buttons because they open the Premium window. In screen reader mode, only the active tab gets `TabFocus`. The others get `ClickFocus`. When navigating with the arrow keys, Home, or End, `applyFilterAt()` skips locked folders and stops at the ends of the list. When testing this interface, distinguish which tab is selected, which tabs can receive focus, and which are in the Tab order. On Windows with Qt 5.15, exposing selection and orientation to UIA depends on patch #254.

## [#30778 — Land on the chat list on entry for screen readers](https://github.com/telegramdesktop/tdesktop/pull/30778)

Closed without merging · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30778/files) · Comments (0) · Reviews (0) · Inline messages (0)

In a PR that was closed without merging, the author proposed moving focus to `_inner` once when a screen reader was active and recording that with the `_screenReaderListFocused` flag. Although the description said the change would replace the initial focus on the search field, the search branch retained priority. The new check replaced the behavior of focusing the container only on the first qualifying call to `setInnerFocus()`. The accepted PR #30930 has no one-time flag, and the available materials give no reason for closing #30778. For one-time behavior, it is important to distinguish entering the application from the first execution of a particular code branch.

## [#30879 — Expose the chat-folders strip as an accessible list](https://github.com/telegramdesktop/tdesktop/pull/30879)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/30879/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author exposed the folder panel as a vertical `List` of `ListItem` elements and enabled single selection through `accessibilitySelectionList()` only for that panel. The arrow keys move focus and scroll the list even to locked folders. Enter switches folders or opens the Premium window. On `FocusIn`, `setListTabStop()` keeps a single Tab stop between the menu and the edit button. `refresh()` restores that stop using the ID of the previously focused folder or falls back to the active folder. Keeping focus and selection separate lets users learn about an unavailable folder and its associated action without changing the current chat list.

## [#30886 — Restore Home/End navigation in the chat list](https://github.com/telegramdesktop/tdesktop/pull/30886)

Merged · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30886/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author attributes the loss of Home and End support to replacing a `switch` with a chain of conditions in `processKeyDispatch()`, which retained only arrow key and page navigation. The restored branch adds up the sizes of the list sections and search results, then passes a positive or negative row count to `selectSkip()`. The method itself keeps the move within the list bounds. When refactoring keyboard navigation, test every command in both unfiltered and filtered lists and use the actual data sizes instead of an arbitrarily large constant to navigate to either end.

## [#30930 — Focus chat list on launch in screen reader mode](https://github.com/telegramdesktop/tdesktop/pull/30930)

Merged · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30930/files) · Comments (0) · Reviews (0) · Inline messages (0)

According to the author, at startup the screen reader read out the chain of Qt class names for the unnamed dialogs container. In `setInnerFocus()`, the author kept search as the first priority and directed focus to `_inner` when a screen reader is active so it announces the list and the selected chat. Although the description focuses on startup, the accepted code does not limit this behavior to the first call, so testing should also cover subsequent focus changes.

## [#30931 — Hide the main menu hit-area button from screen readers](https://github.com/telegramdesktop/tdesktop/pull/30931)

Merged · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30931/files) · Comments (0) · Reviews (0) · Inline messages (0)

According to the author, an invisible button beneath the main menu icon created a second, unlabeled Tab stop, and the screen reader read out a chain of Qt class names. The new `MenuUnderButton` returns `NoRole` from `accessibilityRole()`, so the focus manager skips the button while the extended click area remains functional. An auxiliary click area for the same action should not add a separate stop to keyboard navigation.

## [#30940 — Support screen reader focus and activate on country list rows](https://github.com/telegramdesktop/tdesktop/pull/30940)

Merged · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30940/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author derives the token by hashing the `iso2` and calling code pair because a country can have multiple rows and both searches and country directory updates rebuild the list. On the main thread, `SetFocus` looks up the row again, highlights it, scrolls the list, and triggers a screen reader announcement. Activation calls the same `chooseCountry()` method as pressing Enter or clicking. The author considers the collision risk acceptable, but unique pairs do not guarantee unique hashes, and the code exposes no actions at all when the hash is zero. When choosing a key for a deferred command, check separately whether it distinguishes every row and how the code handles reserved values.

## [#30943 — Support screen reader focus and activate on language list rows](https://github.com/telegramdesktop/tdesktop/pull/30943)

Merged · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/30943/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author looks up the row on the main thread using a hash of the language identifier and calculates the offset for `mustScrollTo` when sending the request, by which time the filter may already have hidden the recent languages section. Before calling `activateByIndex()`, the `Invoke` handler focuses the row so the screen reader announces the change in check mark while the window remains open. When the user enters the list with Tab or Shift+Tab, `focusInEvent` returns focus to the checked language if it appears in the current list. Programmatic focus changes preserve the specified row. This case shows why it matters to distinguish current focus, confirmed selection, and how focus entered the list.

## [#30947 — Add keyboard message selection for screen reader users](https://github.com/telegramdesktop/tdesktop/pull/30947)

Merged · [Files changed (8)](https://github.com/telegramdesktop/tdesktop/pull/30947/files) · Comments (0) · Reviews (0) · Inline messages (0)

In screen reader mode, when the chat history has focus, Ctrl+Space toggles selection of the focused message. Space alone does so only if something is already selected. Otherwise, it controls playback. For Shift+↑ and Shift+↓, the author anchored the range to a message. When selection starts at the unread divider, the anchor moves to the first message row visited so the user can shrink the range. The `changeSelectionAsGroup` method, also used for mouse selection, preserves the album selection rules. Focus stays in the chat history when the last selected item is deselected. For a partially selected album, it helps to check whether the number of selected items changes, since the flag indicating full selection can remain false even after deselection.

## [#30948 — Support screen reader focus and activate on message history rows](https://github.com/telegramdesktop/tdesktop/pull/30948)

Merged · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/30948/files) · Comments (0) · Reviews (0) · Inline messages (0)

In `HistoryInner` and `ListWidget`, the author assigns each message a token from a monotonically increasing counter, removes the mapping in `itemRemoved()`, and waits until execution reaches the main thread to look up the current index by token. The unread divider gets neither a token nor any actions. The author describes activation as simply moving focus, but `Invoke` and `SetFocus` both call `applyAccessibilityFocus`, so either can scroll the chat history and mark messages as read. Deferred actions need to account for both address reuse and the side effects of the shared handler.

## [#30958 — Report multi-selection state on message history lists](https://github.com/telegramdesktop/tdesktop/pull/30958)

Merged · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/30958/files) · Comments (0) · Reviews (0) · Inline messages (0)

The author added `accessibilityState()` to `HistoryInner` and `ListWidget` with the `multiSelectable` and `extSelectable` flags from lib_ui#319. Without these flags, Qt told UIA that multiple selection was unavailable and that a selection became mandatory once the first message was selected, even though Escape clears the entire selection. The supplied materials contain no reviewer comments. The author verified the fix by querying UIA properties through NVDA and checking the JAWS prompts for Shift and Ctrl. Check the selection properties both when nothing is selected and after selecting an item, since the usual screen reader announcements may stay the same.

## [#30975 — Keep the message list visible and focused while a chat loads](https://github.com/telegramdesktop/tdesktop/pull/30975)

Merged · [Files changed (3)](https://github.com/telegramdesktop/tdesktop/pull/30975/files) · Comments (0) · Reviews (0) · Inline messages (0)

For all users, the author stopped hiding `_scroll` and temporarily moving focus to an unnamed `HistoryWidget` during the initial load. The `_firstLoadRequest` check in `visibleAreaUpdated` remains in place. In screen reader mode, an empty list sets the `_announceFirstMessages` flag, and `messagesReceived` uses `InvokeQueued` to recheck the flag and `hasFocus()` before announcing the message. The supplied materials contain no reviewer comments. The author reported testing with and without NVDA, including pressing Escape to leave during loading. When loading asynchronously, it helps to give the named list focus immediately and verify that the user is still in the list before making a deferred announcement.

## [#31032 — Mark messages read by focus instead of visibility with screen readers](https://github.com/telegramdesktop/tdesktop/pull/31032)

Open · [Files changed (3)](https://github.com/telegramdesktop/tdesktop/pull/31032/files) · Comments (2) · Reviews (0) · Inline messages (0)

In screen reader mode, both history implementations disable marking messages as read based on visibility. On automatic entry, focus moves to the unread divider or, if there is none, to the first unread message when possible, without sending a read receipt. Reviewer john-preston found two existing paths that bypassed this rule when the chat was scrolled to the bottom. One handled incoming messages in `newItemAdded`, and the other updated rows in `refreshRows`. The author added mode checks to both handlers, preserving the divider and the existing conditions under which deliberate navigation marks all messages up to and including the selected one as read. This cumulative effect is intentional even when navigating to an outgoing message, so checks of this rule should distinguish user actions from background updates across all list implementations.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31032#issuecomment-5819230776) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31032#issuecomment-5840159960)

## [#31097 — Expose discrete slider sections as accessible tabs](https://github.com/telegramdesktop/tdesktop/pull/31097)

Open · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31097/files) · Comments (3) · Reviews (4) · Inline messages (4)

`DiscreteSlider` exposes custom-drawn sections as virtual tabs that activate automatically or require explicit confirmation. When `StickersBox` rebuilds, it uses the section type to restore focus and the target of any pending switch. In response to john-preston’s comments, the author replaced label hashes with unique tokens to distinguish tabs with identical names and cancel stale actions, added screen reader mode checks for key handling and taking focus, and synchronized the browsing position with the clicked tab in automatic mode. After ilya-fedin objected, the author removed the incorrect `focused = false` from the container and cited a Windows fix in patches#263 for forwarding the event to `focusChild()`. For AT-SPI, john-preston requested a separate tab focus event. The author reported calling `accessibilityChildFocusedByEntry`, but the call is absent from the final `focusInEvent`, and the description explicitly says the event was dropped. Verify which element receives focus on each platform separately.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31097#issuecomment-5819064970) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31097#issuecomment-5836964227) · [3. UlisesMilani](https://github.com/telegramdesktop/tdesktop/pull/31097#issuecomment-7533547921) · [4. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/31097#discussion_r3838228047) · [5. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31097#discussion_r3851934177) · [6. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/31097#discussion_r3838231433) · [7. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31097#discussion_r3851937105)

## [#31098 — Make the chat folder tabs and the chat list column accessible](https://github.com/telegramdesktop/tdesktop/pull/31098)

Open · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31098/files) · Comments (3) · Reviews (0) · Inline messages (0)

Building on #31097, the author disabled automatic folder activation with `setAccessibilityActivateOnBrowse(false)`. The arrow keys scroll the tab strip and move focus, while Enter or Space opens the folder or displays the Premium offer. The keyboard menu is anchored to the tab being browsed or the active tab, `setVisualTabOrder(true)` sets a top-to-bottom tab order for the column, and `setInnerFocus` keeps focus on the tabs in single-column mode. Reviewer john-preston traced through the code how `SelectionItem.Select` incorrectly reports that a locked folder was successfully selected even though the active folder remains unchanged. In response, the author cleared only `selectable` in `accessibilityChildState`, preserving the ability to focus and press the tab. These capabilities should be described independently of whether the tab can be selected.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31098#issuecomment-5816964903) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31098#issuecomment-5839903470) · [3. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31098#issuecomment-5843129215)

## [#31110 — Make topic and sender tabs accessible to screen readers](https://github.com/telegramdesktop/tdesktop/pull/31110)

Open · [Files changed (9)](https://github.com/telegramdesktop/tdesktop/pull/31110/files) · Comments (2) · Reviews (0) · Inline messages (0)

The author exposed topics and senders as `PageTab` tabs with a single Tab stop and separated arrow-key focus movement from the choice of which topic to open. In a code review, the reviewer identified a risk of a button being deleted during focus handling, a loss of the association between focus and the topic during updates, and navigation remaining enabled after screen reader mode was turned off. The reviewer did not reproduce a crash at startup. In response, the author deferred scrolling via `InvokeQueued` and rechecked focus, keyed button reuse by `Thread`, and made focus return to the chat when the mode was turned off. The author reported successful tests with NVDA and on a model with 120 topics. Selection event delivery needs to be tested separately from reading the `selected` state. The author cited a patch in the Windows build of Qt 6.12, but the question remained open for AT-SPI on Linux, and delivery was unverified on stock Qt 6.11.2.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31110#issuecomment-5819124758) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31110#issuecomment-7290269715)

## [#31111 — Name the tab strips for screen readers](https://github.com/telegramdesktop/tdesktop/pull/31111)

Open · [Files changed (11)](https://github.com/telegramdesktop/tdesktop/pull/31111/files) · Comments (2) · Reviews (0) · Inline messages (0)

The author used `setAccessibleName` to give tab containers names that a screen reader can announce alongside the roles from #31097. The description mentions one new key, but the diff contains two, `lng_sr_message_options` and `lng_emoji_panel_tabs`. The reviewer pointed out that the bot earnings history had been missed and described this as a minor gap in coverage with no navigation regression. The author added `lng_channel_earn_history_title` immediately after creating the slider in `info_bot_earn_list.cpp`. This shows why coverage checks should include specialized variants of a component such as `CustomWidthSlider`.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31111#issuecomment-5819069478) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31111#issuecomment-5837035821)

## [#31123 — Name the hint dismiss buttons for screen readers](https://github.com/telegramdesktop/tdesktop/pull/31123)

Closed without merging · [Files changed (3)](https://github.com/telegramdesktop/tdesktop/pull/31123/files) · Comments (1) · Reviews (0) · Inline messages (0)

The author proposed using a new string, `lng_tooltip_dismiss`, as the accessible name for the close buttons on the Stories and AI editor tooltips. The screen reader announced them only as buttons. The author later explained that in lib_ui#335, the tooltip component already gets its name through `phraseButtonClose`, and the PR was closed without merging. Before adding strings and editing every call site, check what label the shared component already provides.

[1. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31123#issuecomment-5242249899)

## [#31124 — Order the chat controls and folders sidebar visually in the Tab chain](https://github.com/telegramdesktop/tdesktop/pull/31124)

Merged · [Files changed (7)](https://github.com/telegramdesktop/tdesktop/pull/31124/files) · Comments (1) · Reviews (0) · Inline messages (0)

In the accepted PR, the author enabled `setVisualTabOrder(true)` for the chat, nested panels, and folder sidebar. The author also grouped the corner buttons into a separate column overlaid on the list, with a mask matching the visible buttons. When the folder that serves as the sole Tab stop changes, `setListTabStop` immediately calls `refreshVisualTabOrder()` on both containers. The author reported testing with NVDA, including entering the folder list from both directions after reordering. The reviewer simply thanked the author. The tab order should also be refreshed when the keyboard entry point changes, even if the layout stays the same.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31124#issuecomment-5369517787)

## [#31145 — Name the chat corner buttons for screen readers](https://github.com/telegramdesktop/tdesktop/pull/31145)

Merged · [Files changed (3)](https://github.com/telegramdesktop/tdesktop/pull/31145/files) · Comments (1) · Reviews (0) · Inline messages (0)

The author used `setAccessibleName()` to give localized names to four navigation buttons for jumping down, to a mention, to a reaction, and to poll votes. After the counter updates, `updateAccessibleDescription()` writes the unread count to the description, clears the description when the count reaches zero, and explicitly calls `accessibilityDescriptionChanged()`. The reviewer thanked the author without raising any technical issues, and the PR was accepted. For buttons with custom-drawn counters, it helps to keep the fixed action name separate from the changing state description.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31145#issuecomment-5369497006)

## [#31169 — Leave the painted list focus announcement to the platform](https://github.com/telegramdesktop/tdesktop/pull/31169)

Open · [Files changed (8)](https://github.com/telegramdesktop/tdesktop/pull/31169/files) · Comments (2) · Reviews (0) · Inline messages (0)

To prevent NVDA from announcing a row twice, the author removed the deferred notification on entry to five lists. In both message lists, the author also separated identifying the row via `resolveAccessibilityFocusedChild()` from announcing it. The reviewer showed that Windows redirects the focus event through `focusChild()`, while AT-SPI delivers it for the container, and asked the author to retain the explicit row notification on Linux. The author reported a fix in lib_ui #372, but that PR was closed without merging. In the current diff, AT-SPI still loses the event directed at the row when focus enters the list. Focus redirection needs to be checked separately on each platform. The NVDA test covered an earlier revision, and no one measured what Orca actually announced.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31169#issuecomment-5819222799) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31169#issuecomment-5839799285)

## [#31171 — Announce selecting and deselecting a message](https://github.com/telegramdesktop/tdesktop/pull/31171)

Merged · [Files changed (2)](https://github.com/telegramdesktop/tdesktop/pull/31171/files) · Comments (0) · Reviews (0) · Inline messages (0)

In both message lists, the author retained `accessibilityChildStateChanged()` with the `selected` flag and added `accessibilityChildSelectionChanged(index)` for both selection and deselection. The author reported that NVDA on Windows 10 announced both transitions when pressing Space and when extending or shrinking the selection range with Shift and the arrow keys. The PR was accepted with no comments in the supplied discussion. A generic event signaling a flag change may be insufficient, so it’s worth checking which selection event each platform responds to.

## [#31176 — Expose the folders sidebar as tabs, not a list](https://github.com/telegramdesktop/tdesktop/pull/31176)

Open · [Files changed (6)](https://github.com/telegramdesktop/tdesktop/pull/31176/files) · Comments (3) · Reviews (0) · Inline messages (0)

The author assigned the `PageTabList` role to the folder panel, gave the folders the tab role via `setIsPageTab()`, and kept the edit button as a standard button. The reviewer noted that a deferred call to `parkListTabStop()` could put the folders back in the Tab order after the screen reader was turned off and that three explicit notifications duplicated events from Qt setters. The author moved the `ScreenReaderModeActive()` check inside the deferred call alongside `listFocused()`, removed the redundant notifications, and enabled `setVisualTabOrder(true)` in a separate commit so the sidebar would precede the chat list. Conditions for changing focus need to be checked when the deferred operation runs. When assessing duplication, it’s important to distinguish repeated events from repeated speech, which the reviewer did not measure.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31176#issuecomment-5819130529) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31176#issuecomment-5839951436) · [3. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31176#issuecomment-5846192418)

## [#31182 — Open keyboard-invoked list menus on their rows](https://github.com/telegramdesktop/tdesktop/pull/31182)

Open · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31182/files) · Comments (2) · Reviews (0) · Inline messages (0)

For keyboard invocation, the author anchored the chat menu to the bottom edge of the row and recreated `QContextMenuEvent` in both message lists so the menu and reaction panel would use the same point. The reviewer identified three issues in the code. Focus could remain on an off-screen message, the chat coordinate omitted the list offset, and the filter menu opened next to the link even on a mouse click. Instead of applying the suggested coordinate clamp, the author first scrolls to the message and uses the visible portion of its bounding rectangle. The author also added `dialogsOffset()` for chats and a `fromMouse` flag for the filter. When the handler also uses the event coordinates to identify the target, the point must fall within both the visible area and the intended item.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31182#issuecomment-5819138886) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31182#issuecomment-5840027517)

## [#31184 — Keep the search tabs on manual activation](https://github.com/telegramdesktop/tdesktop/pull/31184)

Open · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/31184/files) · Comments (2) · Reviews (0) · Inline messages (0)

The author disabled automatic activation of search tabs with `setAccessibilityActivateOnBrowse(false)` so that the arrow keys would no longer trigger intermediate searches and Enter or Space would confirm the selection. The reviewer supported manual activation but noted that focus could move out of view in a narrow column because scrolling depended on `sectionActivated()`. The author subscribed to `accessibilitySectionBrowsed()` in `setupTabs()` and called `scrollToIndex()` with the usual animation, keeping the existing subscription for mouse and programmatic tab changes. When browsing and selection are separate, the virtual tab needs to stay visible as soon as focus moves to it.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31184#issuecomment-5819086974) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31184#issuecomment-5839925273)

## [#31191 — Expose value-picking sliders as a slider and a radio group](https://github.com/telegramdesktop/tdesktop/pull/31191)

Open · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31191/files) · Comments (2) · Reviews (0) · Inline messages (0)

The author exposed the notification count from 1 to 5 as a single slider and the proxy switching intervals as a horizontal group of radio buttons. The reviewer supported both roles but showed that requests to set values such as 99 or NaN changed the setting and that a mouse click saved the new value without firing an accessibility event. The author added checks in `accessibilitySetValue()` to ensure the value is finite and within range before selecting the nearest section. The author also moved the notification to `setActiveSection()`, which sends it only when the index changes in `Value` mode. For every input method, it’s worth checking both whether the event fires and what it contains. The reviewer addressed including the numeric value in the event in a separate change, lib_ui #354.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31191#issuecomment-5819112178) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31191#issuecomment-5839828591)

## [#31211 — Expose the unread bar as a separator to screen readers](https://github.com/telegramdesktop/tdesktop/pull/31211)

Merged · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31211/files) · Comments (0) · Reviews (0) · Inline messages (0)

In `HistoryInner` and `ListWidget`, `accessibilityChildRoleAt()` compares the row index with `accessibilityUnreadBarIndex()` and returns `Separator` for the unread message boundary while retaining `ListItem` for messages. The author verified with NVDA on Windows 10 that the screen reader announced the separator’s name and role when navigating with Tab and the arrow keys. The supplied material contains no reviewer comments. In lists with mixed row types, a row’s role and whether it counts toward numbering should be defined separately. This PR changes the role. #31218 excludes the separator from the count.

## [#31212 — Keep the unread counter in the tray icon tooltip](https://github.com/telegramdesktop/tdesktop/pull/31212)

Merged · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31212/files) · Comments (0) · Reviews (0) · Inline messages (0)

The shared `TrayIconToolTip()` function gets the count from `unreadBadge()` and appends it in parentheses to the application name only when the count is positive. On Windows, the tooltip now updates in `updateIcon()`. On Linux, it updates when the icon is created or updated. Using MSAA and NVDA on Windows 10, the author confirmed that the counts in the tooltip and the accessible name matched. The author did not test Linux. The supplied material contains no reviewer comments. For the accessible name to reflect the icon’s settings and current state, both representations need to use the same data source and update in sync.

## [#31218 — Leave the unread bar out of the message count for screen readers](https://github.com/telegramdesktop/tdesktop/pull/31218)

Open · [Files changed (4)](https://github.com/telegramdesktop/tdesktop/pull/31218/files) · Comments (2) · Reviews (0) · Inline messages (0)

In `HistoryInner` and `ListWidget`, `accessibilityChildSetPosition()` returns an empty position for the unread message separator, reduces the total item count by one, and adjusts the numbers of messages after the separator. Reviewer john-preston asked the author to resolve the conflicts. The author reported that rebasing the branch onto `dev`, which already included #31211, left a single commit that applies cleanly. In the author’s NVDA test, message numbering had no gaps and NVDA still announced the separator separately. When counting messages, it’s important to distinguish the members of the set from the full list of accessible rows.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31218#issuecomment-5819154371) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31218#issuecomment-5839754388)

## [#31237 — Let Tab reach the settings and buttons of the poll and checklist boxes with a screen reader](https://github.com/telegramdesktop/tdesktop/pull/31237)

Open · [Files changed (6)](https://github.com/telegramdesktop/tdesktop/pull/31237/files) · Comments (2) · Reviews (0) · Inline messages (0)

In screen reader mode, handlers leave requests with `defaultOrder` unhandled so Tab can move beyond the cycle of text fields to buttons and settings. `setVisualTabOrder(true)` accounts for the positions of added and moved rows. In a static review, john-preston found no significant regression in focus order and asked for emoji panel opening to be tested together with #31240. The reviewer confirmed duplicate `NameChanged` events but could not confirm duplicate announcements. The author removed the explicit call to `accessibilityNameChanged()` while retaining the initial name and the subscription to answer changes. Before sending a notification manually, check which events `setAccessibleName()` already generates in the Qt version in use.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31237#issuecomment-5819235929) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31237#issuecomment-5840048797)

## [#31240 — Walk the emoji panel with the keyboard and a screen reader](https://github.com/telegramdesktop/tdesktop/pull/31240)

Open · [Files changed (10)](https://github.com/telegramdesktop/tdesktop/pull/31240/files) · Comments (8) · Reviews (0) · Inline messages (0)

`EmojiListWidget` exposes the cells of a custom-drawn grid as list items and uses `ensureStaticLoaded()` to obtain their names before rendering. Reviewer john-preston flagged clicks that failed to insert emoji with the screen reader enabled, stale cell IDs, continued key interception after the screen reader was disabled, empty names, and Escape being blocked in embedded dialogs. The author added a mode check and forwarded Escape to the parent. After testing, they stopped returning focus before insertion. Enter leaves the panel open and focus on the emoji, while `emojiChosenFor()` determines which field receives insertions and Backspace in polls and checklists. When rebuilding the list, handle delayed actions and the current selection separately. `childrenChanged()` changes the generation to reject stale tokens. If the list has focus, it restores the selection by name within the section, then falls back to the position and finally to the first cell.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5819242652) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5840835148) · [3. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5851745394) · [4. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5852028524) · [5. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5852202685) · [6. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5853332835) · [7. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5854849120) · [8. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31240#issuecomment-5858446350)

## [#31241 — Choose the skin tone of an emoji from the keyboard](https://github.com/telegramdesktop/tdesktop/pull/31241)

Open · [Files changed (10)](https://github.com/telegramdesktop/tdesktop/pull/31241/files) · Comments (4) · Reviews (0) · Inline messages (0)

In screen reader mode, pressing Enter or Space opens the skin tone list immediately on the first selection. Once a skin tone has been saved, holding either key for 500 ms opens the list. Reviewer john-preston pointed out that a stale index could activate a skin tone for a different emoji, a delayed selection could fire after the panel closed, switching emoji lost track of the original field, and disabling the screen reader did not stop key handling. The author added the list generation to the index, saves the original field only when focus enters from outside, and cancels the timer when the screen reader is disabled. Contrary to the original description, the panel stays open after selection and focus returns to the emoji list. The requested checks that the list itself is visible and enabled are absent from the code shown for `accessibilityChildShowMenu`. When a delayed action runs, check both whether the item is still current and whether its owner is in the right state.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31241#issuecomment-5819251096) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31241#issuecomment-5840879008) · [3. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31241#issuecomment-5853333038) · [4. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31241#issuecomment-5858447309)

## [#31242 — Walk the categories and the search of the emoji panel with the keyboard](https://github.com/telegramdesktop/tdesktop/pull/31242)

Open · [Files changed (16)](https://github.com/telegramdesktop/tdesktop/pull/31242/files) · Comments (5) · Reviews (0) · Inline messages (0)

Reviewer john-preston showed how intercepting Down broke selection with Shift+Down and how a stale index could activate the wrong item after groups and categories were reordered. The author added the list generation to the indices, now restores the position by ID, preserves the explicit SetFocus target, and restricts navigation out of the field via Enter and Down to screen reader mode. After testing, the author changed how Enter works on a category. Focus stays on the category bar, and Shift+Tab moves it to the first emoji in the section. For asynchronous search, it is important to keep the request and the focus return target separate, as `_pendingResultsFocus` and `takeFocusReturn()` do. The diff does not show the reviewer’s proposed cancellation of the focus transfer when the user deliberately leaves search.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31242#issuecomment-5819257580) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31242#issuecomment-5840967823) · [3. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31242#issuecomment-5841150625) · [4. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31242#issuecomment-5858446693) · [5. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31242#issuecomment-5859452353)

## [#31243 — Walk the stickers and the GIFs of the panel with the keyboard](https://github.com/telegramdesktop/tdesktop/pull/31243)

Open · [Files changed (20)](https://github.com/telegramdesktop/tdesktop/pull/31243/files) · Comments (6) · Reviews (1) · Inline messages (0)

Reviewer john-preston supported keyboard navigation for screen reader users but requested fixes for six issues. Grid updates lost the selection, invisible stickers were accessible, the GIF panel closed prematurely, focus moved to stale results, key interception continued after the screen reader was disabled, and Escape handling needed fixing across windows. The author reported fixing all six. In the code, `childrenChanged()` invalidates old tokens and restores the selection by document and set or by search result. `renderedCount()` limits the preview to one row, and `selectInlineResult()` allows the panel to close only after a local selection event. The reported focus transfer from the bottom bar to the first GIF remains unconfirmed. The `setChosen()` handler shown calls only `searchForGifs(query)`, while `_pendingResultsFocus` is set when search is activated. In an asynchronous interface, test each focus transfer path separately, especially when new results are delayed and the old ones are still visible.

[1. john-preston](https://github.com/telegramdesktop/tdesktop/pull/31243#issuecomment-5819262652) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31243#issuecomment-5841150343) · [3. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31243#issuecomment-5851745575) · [4. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31243#issuecomment-5858447028) · [5. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31243#issuecomment-5882864144) · [6. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31243#issuecomment-5885204760)

## [#31344 — Play in-chat sounds for sent and received messages](https://github.com/telegramdesktop/tdesktop/pull/31344)

Open · [Files changed (13)](https://github.com/telegramdesktop/tdesktop/pull/31344/files) · Comments (0) · Reviews (2) · Inline messages (2)

The incoming sound plays when a message is marked as read in the open chat. The outgoing sound plays when the server ID replaces the local ID via `itemIdChanged()`. `playInChatSound()` enforces minimum intervals of 500 ms and 100 ms respectively. To prevent the standard notification sound from also playing for a reply marked as read, `clearIncomingFromItem()` dismisses that message’s notification and removes it from the notification queue and schedule. Reviewer ilya-fedin suggested removing the inversion of the setting and naming the key `in-chat-sound`. The author explained that they had copied the inversion from `screen-reader-mode-disabled` and overlooked the option to specify a default in `readPref`. They now store `in-chat-sounds` directly and return `true` when the key is absent.

[1. ilya-fedin](https://github.com/telegramdesktop/tdesktop/pull/31344#discussion_r4057716274) · [2. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31344#discussion_r4058088242)

## [#31361 — Play a typing sound while someone is typing](https://github.com/telegramdesktop/tdesktop/pull/31361)

Open · [Files changed (18)](https://github.com/telegramdesktop/tdesktop/pull/31361/files) · Comments (0) · Reviews (0) · Inline messages (0)

On `animationUpdated()` events, widgets check `typingShown()`. `updateTypingSound()` tracks a set of owners and stops the single looping track when the set becomes empty. The author explained that the sound plays continuously because a pause can easily be mistaken for the end of typing. They enabled the sound by default for private chats, groups, and the chat list. Hovering over the chat list can trigger a sound request even when the open chat has focus, although the description says the open chat takes precedence in that case. Before distribution, verify both source priority and the rights to the recording. The author said Microsoft owns the recording and that it came from MSN Messenger.

## [#31383 — Let Tab leave the message field when there is nothing to complete](https://github.com/telegramdesktop/tdesktop/pull/31383)

Open · [Files changed (1)](https://github.com/telegramdesktop/tdesktop/pull/31383/files) · Comments (0) · Reviews (0) · Inline messages (0)

With a single emoji in the field, the sticker list opened with no row selected, but autocomplete intercepted Tab and Shift+Tab, preventing users from leaving the field. `InitFieldAutocomplete` now sets `request->handled` only when the list is visible, navigation is forward, and `chooseSelected()` succeeds. Shift+Tab is always available for backward navigation, and Tab still completes mentions, hashtags, and commands when a row is preselected. A widget should intercept a navigation key only after successfully performing the action.

## [#31384 — Tell a screen reader whether the emoji panel is open](https://github.com/telegramdesktop/tdesktop/pull/31384)

Open · [Files changed (3)](https://github.com/telegramdesktop/tdesktop/pull/31384/files) · Comments (1) · Reviews (0) · Inline messages (0)

In `HistoryWidget` and `ComposeControls`, the subscription to `shownValue()` passes the panel’s state to `setAccessibilityExpanded()`. When the panel is pinned in the third column, passing `nullopt` from `std` restores the button’s usual role. The author explained that they added a separate announcement for when the panel closes while the button lacks focus. The comment says “Emoji panel closed” while the resources say “Panel closed”. To prevent the screen reader from announcing the closure at initialization or twice, the subscription skips the first value and checks whether the button has focus. This requires changes to `lib_ui`. Announcing the state on Windows also requires porting ExpandCollapse support.

[1. rezabakhshilaktasaraei](https://github.com/telegramdesktop/tdesktop/pull/31384#issuecomment-5855176584)

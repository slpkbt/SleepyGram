# Keyboard and screen reader test cases

[Client accessibility plan](accessibility-plan.md)

These 28 cases supplement the chat and reaction scenarios in the plan. Each link identifies an implementation site at revision `323c740c3a`. The checks describe expected behavior after implementation. They have not been run. Use test accounts, synthetic messages and simulated purchases for actions with external effects.

For each case, first exercise the keyboard path with the screen reader off. Check focus, roles, values, states, enabled actions and their effects through Qt. On Windows, verify the same path with a screen reader — NVDA is the most common reference, and JAWS and Windows Narrator (built into Windows) are also targets — including speech order, repeated speech and focus recovery. Record the client revision, Qt and screen-reader versions, language and layout alongside the result. Keep actual speech separate from expected meaning. These real screen-reader checks are recommended for profile/quality and should be done later, ideally with a real blind user; they are not mandatory before continuing development. Where a case below says "with NVDA running", read it as the chosen screen reader, with NVDA as the usual example.

## Login, QR, two-step verification, passcode lock, accounts, privacy settings

### 1. Switch from QR login to phone-number login using the keyboard

[intro_qr.cpp line 557](../Telegram/SourceFiles/intro/intro_qr.cpp#L557) · QrWidget::activate() focuses the _skip link when present, and its click handler calls submit() to open PhoneWidget.

**Proposed change** — Give the focused link an accessible description explaining that phone login is available without scanning the QR code.

**Check** — With the screen reader running (NVDA, JAWS, or Windows Narrator), open QR login, verify the focused link announces the phone alternative and its description, then press Enter and verify focus reaches the phone form.

### 2. Request an email recovery code during two-step verification

[intro_password_check.cpp line 282](../Telegram/SourceFiles/intro/intro_password_check.cpp#L282) · PasswordCheckWidget::toRecover() focuses _codeField before the first recovery response, then recoverStarted() updates the description with the masked email address.

**Proposed change** — Associate the recovery instructions with the code field and announce the masked destination once when the response arrives.

**Check** — With the screen reader running (NVDA, JAWS, or Windows Narrator) and the first recovery response delayed, activate password recovery with Enter and verify the masked destination is announced once when it arrives while focus stays in the code field.

### 3. Correct a mistyped local passcode on the lock screen

[window_lock_widgets.cpp line 955](../Telegram/SourceFiles/window/window_lock_widgets.cpp#L955) · PasscodeLockWidget::error() selects the input, calls showError() and schedules a repaint of the wrong-passcode message.

**Proposed change** — Expose the localized error as an accessible alert associated with the passcode field and clear its invalid state on editing.

**Check** — With the screen reader running (NVDA, JAWS, or Windows Narrator), submit a wrong passcode with Enter, verify one error announcement without spoken digits, then type a replacement and verify the field no longer reports the error.

### 4. Review the account deletion period for inactivity in Privacy and Security

[settings_privacy_security.cpp line 1101](../Telegram/SourceFiles/settings/sections/settings_privacy_security.cpp#L1101) · The privacy/self_destruct_button row uses SelfDestructionBox::DaysLabel to format daysAccountTTL() as a separate label and opens SelfDestructionBox in account mode.

**Proposed change** — Expose the current inactivity period as the button’s accessible value and announce changes while the row has focus.

**Check** — With the screen reader running (NVDA, JAWS, or Windows Narrator), focus the inactivity row, verify its title and current period are spoken together, press Enter to open the account dialog, then press Escape and verify focus returns to the same row with its unchanged value.

## Compose, autocomplete, voice recording, file sending, polls and checklists

### 5. Choose a group member from mention suggestions while composing a message

[field_autocomplete.cpp line 1812](../Telegram/SourceFiles/chat_helpers/field_autocomplete.cpp#L1812) · FieldAutocomplete::Inner::setSel updates the highlighted row and requests scrolling without emitting an accessibility selection event.

**Proposed change** — Expose the active suggestion’s display name, username and position to screen readers while keeping focus in the composer.

**Check** — Type a prefix matching exactly two members, press Down, verify the screen reader announces the second member and “2 of 2,” then press Enter and verify that member’s mention appears in the unsent draft.

### 6. Keep a recorded voice draft by cancelling its discard confirmation with the keyboard

[history_view_voice_record_bar.cpp line 3356](../Telegram/SourceFiles/history/view/controls/history_view_voice_record_bar.cpp#L3356) · VoiceRecordBar::installListenStateFilter checks _discardBox before handling Enter but consumes a nonrepeating Space press for _listen->playPause() without that check.

**Proposed change** — Let the discard dialog handle Space and Enter whenever it is open.

**Check** — With a paused voice preview, open the discard dialog, Tab to Cancel and press Space, then verify the dialog closes, the draft remains paused and a subsequent Space starts playback.

### 7. Add more photos to an album before sending it

[send_files_box.cpp line 2681](../Telegram/SourceFiles/boxes/send_files_box.cpp#L2681) · SendFilesBox::addPreparedAsyncFile adds a prepared file, queues the next one and calls refreshAllAfterChanges when the file count grows.

**Proposed change** — Announce the number of accepted files and the new album total once preparation finishes for each batch.

**Check** — With one photo in the send dialog, press Ctrl+O and select two valid photos, then verify the screen reader announces “2 added, 3 total” once after preparation and nothing is sent.

### 8. Correct a quiz poll submitted without marking a correct answer

[create_poll_box.cpp line 3365](../Telegram/SourceFiles/boxes/create_poll_box.cpp#L3365) · The Error::Correct branch shows the lng_polls_choose_correct toast and scrolls to options->layoutWidget() without explicitly focusing a correct-answer checkbox.

**Proposed change** — Focus the first populated option’s correct-answer checkbox and associate the validation message and option text with it.

**Check** — Submit a quiz with a question and two unmarked answers, verify the screen reader announces the error and first unchecked answer, then press Space and resubmit to confirm the correct-answer error clears.

## Calls, group calls, screen sharing, playback and media viewer

### 9. Start and stop screen sharing in a one-to-one call with a single capture source

[calls_panel.cpp line 801](../Telegram/SourceFiles/calls/calls_panel.cpp#L801) · The panel uses isSharingScreen() to update _screencast progress but retains the same lng_call_screencast accessible name even when activation calls chooseSourceStop().

**Proposed change** — Update the accessible name to “Start screen sharing” or “Stop screen sharing” as the single source becomes inactive or active.

**Check** — With one capture source, focus the button with a screen reader, start sharing, then activate it again and verify the announced action changes from Start to Stop and back to Start.

### 10. Identify the microphone action after switching a connected group call to wide mode

[calls_group_panel.cpp line 921](../Telegram/SourceFiles/calls/group/calls_group_panel.cpp#L921) · PanelMode::Wide sets text to an empty QString that is passed to both _mute->outer()->setAccessibleName(text) and the visible button state.

**Proposed change** — Derive the accessible name from the call and microphone states independently of whether the layout displays a caption.

**Check** — Join muted with permission to speak, widen the panel, focus the microphone with a screen reader and verify it announces “Unmute” before activation and “Mute” afterward.

### 11. Choose a specific window from the screen-sharing source picker before confirming the share

[desktop_capture_choose_source.cpp line 179](../Telegram/SourceFiles/calls/group/ui/desktop_capture_choose_source.cpp#L179) · Source::setActive updates _active, requests a repaint and fires an activation event on selection, while Source::paint draws the active rectangle.

**Proposed change** — Expose the tiles as a single-select group with each source title as its accessible name, arrow-key navigation and an announced selection state.

**Check** — With two adjacent windows named Notes and Slides, focus Notes, press Right and verify the screen reader announces Slides as the sole selection and sharing waits for confirmation.

### 12. Seek through a full-screen video in the media viewer using the arrow keys

[media_view_overlay_widget.cpp line 5723](../Telegram/SourceFiles/media/view/media_view_overlay_widget.cpp#L5723) · OverlayWidget::seekRelativeTime clamps the five-second arrow-key jump to the video bounds and calls restartAtSeekPosition(newTime) without an explicit accessibility announcement.

**Proposed change** — Announce the resulting elapsed time and duration after a keyboard seek, combining rapid repeats into one update.

**Check** — Pause a one-minute video at three seconds, press Left and then Right after the first announcement, and verify the screen reader reports zero and then five seconds out of one minute.

## Payments, stars, gifts, premium, wallet and web apps

### 13. Choose how many Stars to spend on a paid reaction

[payments_reaction_box.cpp line 855](../Telegram/SourceFiles/payments/ui/payments_reaction_box.cpp#L855) · PaidReactionSlider converts the slider ratio to an allowed integer and passes it to update and changed during movement and on release.

**Proposed change** — Expose the slider value in Stars and let arrow keys move between adjacent allowed amounts.

**Check** — With a minimum of 5 and an explicitly allowed amount of 1, focus the slider at 1 and press Right then Left to verify NVDA announces 5 Stars then 1 Star without sending the reaction.

### 14. Check why a pending Premium gift link is hidden

[gift_premium_box.cpp line 1051](../Telegram/SourceFiles/boxes/gift_premium_box.cpp#L1051) · The spoiler button covers the link label and its setClickedCallback shows the lng_gift_link_pending_toast message.

**Proposed change** — Give the spoiler a focusable button role named “Why is my gift link pending?” and announce the explanation on activation.

**Check** — Tab to the pending gift button with the screen reader (NVDA, JAWS, or Windows Narrator), press Space and verify the localized explanation is spoken once while focus stays on the button.

### 15. Copy a wallet receiving address as a QR image or plain text

[wallet_content.cpp line 4591](../Telegram/SourceFiles/wallet/wallet_content.cpp#L4591) · qrTarget copies a ReceiveQrImage to the clipboard and textTarget copies the address through SetClipboardText.

**Proposed change** — Expose two keyboard-focusable buttons named “Copy QR code” and “Copy wallet address” with distinct spoken confirmations.

**Check** — On Receive, Tab to “Copy QR code” and press Enter to verify an image reaches the clipboard, then Tab to “Copy wallet address” and press Enter to verify the exact displayed address is copied as text.

### 16. Choose between a Mini App’s main and secondary bottom actions

[attach_bot_webview.cpp line 3605](../Telegram/SourceFiles/ui/chat/attach/attach_bot_webview.cpp#L3605) · Panel::createButton checks isDisabled before dispatching main_button_pressed or secondary_button_pressed according to the clicked button.

**Proposed change** — Expose each bottom button’s current caption and enabled state to screen readers and route keyboard activation through the existing click callback.

**Check** — In a test Mini App, Tab to “Continue” and press Enter, then focus “Back” and press Space, verifying one corresponding event each and no further main event after disabling “Continue” and retrying.

## Stories, forums, bots, inline results, instant view and games

### 17. Expand the Stories strip above the chat list and open the second person's story

[dialogs_stories_list.cpp line 931](../Telegram/SourceFiles/dialogs/ui/dialogs_stories_list.cpp#L931) · For a matching press and release, List::mouseReleaseEvent requests expansion when collapsed or emits the selected element ID through _clicks when expanded.

**Proposed change** — Make the strip keyboard focusable, let Enter expand it and focus the first person, and support arrow navigation and Enter to open the focused story.

**Check** — With Alice and Ben in that order in a left-to-right layout, Tab to Stories, press Enter, verify focus on Alice without opening the viewer, then press Right and Enter and verify Ben's story opens.

### 18. Create a forum topic and correct a blank title after submitting it

[edit_forum_topic_box.cpp line 526](../Telegram/SourceFiles/boxes/peers/edit_forum_topic_box.cpp#L526) · The create callback checks title->getLastText().trimmed().isEmpty(), calls title->showError() and returns before reserving a topic ID.

**Proposed change** — Keep focus on the title field, mark it invalid and announce a localized required-title error until the user supplies a nonblank title.

**Check** — With a screen reader active, enter three spaces in the new topic title and press Enter, verify one required-title announcement and title focus, then type Travel and press Enter to verify the Travel topic opens.

### 19. Choose a game from an inline bot's results and send it to the current chat

[inline_bot_layout_internal.cpp line 1883](../Telegram/SourceFiles/inline_bots/inline_bot_layout_internal.cpp#L1883) · Game::getState returns the same _send handler for the thumbnail and text regions, and Inner::mouseReleaseEvent routes send handlers to selectInlineResult.

**Proposed change** — Expose each game as one focusable result named “Send game” plus its title, with arrow navigation and Enter invoking the existing send path.

**Check** — With two game results, Tab to the first, press Down once, verify the screen reader announces the second game's title and send action, then press Enter and verify exactly one message containing the second game.

### 20. Search an Instant View article and move forward and backward through matches

[iv_search_bar.cpp line 202](../Telegram/SourceFiles/iv/iv_search_bar.cpp#L202) · SearchBar::setResults displays the current position and total as a slash-separated label for positive totals and hides the label at zero.

**Proposed change** — Announce the match position or “No matches” after a nonempty search completes and after navigation while keeping focus in the search field.

**Check** — Search for a term with three matches, verify Enter from the first announces “2 of 3” and Shift+Enter announces “1 of 3”, then enter an absent term and verify “No matches” with search focus retained.

## Search, folders, contacts, forwarding, profile, administration and moderation

### 21. Switch chat folders from the sidebar using the keyboard

[window_filters_menu.cpp line 895](../Telegram/SourceFiles/window/window_filters_menu.cpp#L895) · The folder’s setClickedCallback reads QCursor::pos() and launches ChatNextUnread when the pointer falls in the upper-right quadrant.

**Proposed change** — Restrict the badge hit test to pointer clicks so plain keyboard activation selects the folder independently of cursor position.

**Check** — Park the pointer over an inactive folder’s unread badge, focus that folder with Down, press Enter and verify the folder changes without opening an unread chat.

### 22. Search for a contact in the forwarding dialog and select a recipient

[share_box.cpp line 1442](../Telegram/SourceFiles/boxes/share_box.cpp#L1442) · ShareBox::Inner::selectActive passes the active result or index zero to changeCheckState when the search field submits without Ctrl or Meta.

**Proposed change** — Announce the active recipient’s name, result position and checked state while keeping focus in the search field.

**Check** — With two unselected contacts matching the query, arrow to the second and press Enter, then verify the screen reader identifies the second contact as selected and the first remains unchecked.

### 23. Open your profile QR code with or without a username

[info_profile_actions.cpp line 1838](../Telegram/SourceFiles/info/profile/info_profile_actions.cpp#L1838) · UsernameValue switches visibility between phoneQr and qrButton, which share the same generic accessible name and showQr callback.

**Proposed change** — Give both controls the localized accessible name “Show my profile QR code” and expose only the visible control in keyboard navigation.

**Check** — With and without a username, Tab through your profile and verify exactly one button announces “Show my profile QR code” and Enter opens your QR card.

### 24. As a group administrator, review message and reaction deletion options for one member before confirming moderation

[moderate_messages_box.cpp line 883](../Telegram/SourceFiles/boxes/moderate_messages_box.cpp#L883) · The ExpanderButton click callback flips its checkView state and toggles the initially collapsed SlideWrap containing the deletion options.

**Proposed change** — Expose the expander as a keyboard-operable disclosure named for the member with an expanded or collapsed state and a selected-option count.

**Check** — With both options unchecked, press Space on the disclosure, Tab to Messages and press Space, then Shift+Tab back and verify the screen reader announces expanded and one of two selected before cancelling.

## Settings, Ayu additions, notifications, system tray and updates

### 25. Adjust avatar corner rounding in Ayu appearance settings

[settings_appearance.cpp line 156](../Telegram/SourceFiles/ayu/ui/settings/settings_appearance.cpp#L156) · AyuSectionBuilder::addSlider receives an empty title and showTitle set to false for ayu/avatarCornersSlider, whose change handler updates the avatar preview.

**Proposed change** — Give the slider a localized accessible name and expose its current value, range and one-step arrow controls.

**Check** — With the screen reader running (NVDA, JAWS, or Windows Narrator) and the value below maximum, Tab to the slider, verify it announces Avatar corners and the current value, then press Right and verify the announced value increases by one.

### 26. Move custom desktop notifications to the top center of the screen

[settings_notifications.cpp line 642](../Telegram/SourceFiles/settings/sections/settings_notifications.cpp#L642) · NotificationsCount::mouseReleaseEvent calls setNotificationsCorner when the pointer is released over the same position where it was pressed and that position differs from the selection.

**Proposed change** — Expose the five positions as a named radio group with arrow navigation and route keyboard selection through the same settings update.

**Check** — Starting at Top left, Tab into the position group, press Right to select Top center, then reopen settings and verify the screen reader announces Top center as selected.

### 27. Switch between two similarly named accounts from the unlocked system tray menu

[tray_accounts_menu.cpp line 64](../Telegram/SourceFiles/tray_accounts_menu.cpp#L64) · TrayAccountsMenu::Fill truncates names longer than 30 UTF-16 code units to the first 30 plus an ellipsis before passing them to tray.addAction.

**Proposed change** — Preserve each full account name in the accessible menu label so users can distinguish names with identical prefixes.

**Check** — With two accounts sharing the first 30 ASCII characters of their names, arrow through the tray menu with the screen reader (NVDA, JAWS, or Windows Narrator), verify both distinct endings are spoken, then press Enter on the second and verify it becomes active.

### 28. Run a manual update check from Advanced settings and learn that it failed

[settings_advanced.cpp line 1205](../Telegram/SourceFiles/settings/sections/settings_advanced.cpp#L1205) · SubscribeToUpdateChecker handles checker.failed() by hiding the update button, restoring mouse interaction and emitting lng_settings_update_fail through texts.

**Proposed change** — Announce checking and failure as localized status changes and keep keyboard focus on the check button for retry.

**Check** — With the screen reader running (NVDA, JAWS, or Windows Narrator) and a delayed failure fixture, press Enter on the check button, verify checking and failure are each spoken once, then press Enter again without moving focus and verify a second check starts.

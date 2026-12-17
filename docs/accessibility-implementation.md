# Client accessibility implementation

This note describes the accessibility layer added on top of the existing lib_ui
hooks and the surfaces migrated to it. It complements
[the plan](accessibility-plan.md), [the user journeys](accessibility-journeys.md)
and [the upstream review](accessibility-upstream.md). Real screen-reader speech
(NVDA, JAWS, Windows Narrator; ideally with a real blind user) has not yet been
recorded — that check is recommended for later, not a blocker. The evidence
below is from Qt's accessibility interfaces and automated `-testagent` checks.

## Architecture

`Telegram/SourceFiles/ui/accessibility/accessibility.h/.cpp` provides
`Ui::Accessibility::Provider`, a second opt-in interface for widgets whose
children are painted rather than separate QWidgets. It does not replace the
lib_ui virtual-child API; existing widgets keep using it. New Provider widgets
are served by `QAccessibleWidget` / `QAccessibleSelectionInterface` through a
factory installed immediately after `Ui::Accessible::Init()` in
`core/application.cpp`.

Key properties:

- **Root and children.** A provider returns a role, name, description, value,
  state, and a list of children. A child carries a stable non-zero id, role,
  text, full `QAccessible::State`, widget-local rectangle, actions, or a real
  child `QWidget*`. Real children are delegated to Qt so standard buttons and
  fields keep their native interfaces.
- **Stable identity.** Child interfaces are cached by id. Index lookups and
  actions resolve the id against current provider content, so an interface
  obtained before a reorder, insertion, or removal still addresses the same
  logical item. Removed interfaces are retired on the next main-loop turn,
  avoiding deletion inside a platform query or action call.
- **Validated, queued actions.** `QAccessibleActionInterface` validates the
  action against the current child and dispatches it through `crl::on_main`,
  keeping re-entrant assistive-technology callbacks out of Qt/UIA code. Before
  invoking the provider it resolves it again by widget, checks the widget and
  provider state, rejects a changed `a11yRevision()`, and revalidates that the
  child id, action list and disabled/invisible state are still current.
- **No cached provider pointers.** Accessible interfaces keep only a
  `QPointer<QWidget>` and resolve the provider on each call, so an uninstalled
  external adapter cannot leave a dangling pointer in cached interfaces or
  queued actions. Registry entries are also removed when the widget dies.
- **Events.** `NameChanged`, `DescriptionChanged`, `ValueChanged`,
  `StateChanged`, `SelectionChanged`, `FocusChanged`, `StructureChanged`,
  `Announce`, and `Position` map to Qt accessibility events. Child events target
  the child through the root QWidget with `event.setChild(index)`, matching
  lib_ui's helpers. In Qt 6.11 a direct `QAccessibleEvent(virtualChildInterface,
  ...)` also resolves the same child via its stored unique id in
  `event->accessibleInterface()`; never mix both styles on one event because
  the unique id and child index share a union (QTBUG-105988). The earlier
  "Reactions grouping" symptom came from child focus notifications emitted
  synchronously in `focusInEvent` being overtaken by Qt's later root focus
  event, not from the event's target; deferred child focus events fixed it.
  When Qt's accessibility bridge is inactive, events and announcements are
  no-ops.
- **External providers.** `InstallProvider(widget, provider)` /
  `UninstallProvider(provider)` attach a provider from a separate QObject
  adapter when deriving the widget from `Provider` would change its memory
  layout and force rebuilding every translation unit that includes its header.
  `PeerListContent` uses this for searchable/forward recipient rows. Providers
  that can reuse a child id for a different logical item override
  `a11yRevision()`; a revision change invalidates actions queued earlier.
- **Geometry.** Virtual child rectangles are widget-local in the provider and
  exposed to Qt in global screen coordinates. Invisible, clipped, and offscreen
  states are derived from the widget visibility and the child rectangle.
- **Screen reader speech.** `Announce` replaces the AyuGram-only
  `ayu/ui/ayu_screen_reader` helper; `Position(index, count)` formats the
  localized position phrase. Both use the same client accessibility path.

## Provider sketch

```cpp
class PaintedList : public Ui::RpWidget, public Ui::Accessibility::Provider {
public:
    QAccessible::Role a11yRole() const override { return QAccessible::List; }
    QString a11yName() const override { return u"Example list"_q; }
    int a11yChildCount() const override { return int(_items.size()); }

    Ui::Accessibility::Child a11yChild(int index) const override {
        auto result = Ui::Accessibility::Child();
        result.id = _items[index].stableId;
        result.role = QAccessible::ListItem;
        result.name = _items[index].title;
        result.rect = _items[index].rect;
        result.actions = {
            QAccessibleActionInterface::pressAction(),
            QAccessibleActionInterface::setFocusAction(),
        };
        result.state.focusable = true;
        result.state.selectable = true;
        result.state.selected = (index == _selected);
        return result;
    }
    // Implement index lookup, actions, selection and keyboard focus next.
};
```

Provider state changes must emit the narrowest matching notification after
changing the model (for example `Ui::Accessibility::StateChanged(this, id)`
for selection and `StructureChanged(this)` after rebuilding children).

## Migrated surfaces

| Surface | File | Accessible model |
| --- | --- | --- |
| Emoji and custom-emoji grid | `chat_helpers/emoji_list_widget.cpp` | Flat list of painted cells, section headers, collapsed "+N" and action buttons; stable bit-packed ids; arrow/Page/Home/End keyboard navigation; press selects the emoji; structure events on recents/search/expand. |
| Reaction picker strip and panel | `history/view/reactions/history_view_reactions_selector.cpp` + `history_view_reactions_strip.cpp` | Strip reactions and "More" as virtual children; expanded scroll area as a real child; arrow/Home/End/Enter/Space navigation; press chooses a reaction, "More" expands and moves focus into the picker even when invoked by mouse or AT; Up/Down on the panel forwards into the grid; each item has a concise name without a repeated "Reactions" description. |
| Panel tab strip and containers | `ui/widgets/discrete_sliders.cpp`, `chat_helpers/tabbed_selector.cpp`, `chat_helpers/tabbed_panel.cpp` | `PageTabList` / `PageTab` with selection interface, keyboard arrows and Enter/Space activation; panel containers expose `Pane` roles so their real tab strip and scroll area stay reachable. |
| Stories row | `dialogs/ui/dialogs_stories_list.cpp` | `List` of story buttons with unread count in the name and story total in the description; Left/Right/Home/End; Enter/Space expands or opens the story; structure events on content changes. |
| GIF and inline-result mosaic | `chat_helpers/gifs_list_widget.cpp` | `List` of mosaic cells with generation-scoped ids, inline result title/description or media label, directional navigation using mosaic rectangles, scrolling into view, and the same send/click activation as mouse release; generation bumps and structure events on rebuild. |
| Forward / recipient / peer lists | `boxes/peer_list_box.cpp` via `PeerListProvider` | `List` of shown rows (including search results), stable row ids with fallback ids for zero-id rows, `ListItem` or checked `CheckBox` state, disabled rows without actions, press/setFocus actions through the controller click path, selection/focus events on keyboard movement, structure/state events on refresh/check changes. Row checkability comes from `PeerListController::rowCheckable(row)` and toggling through `rowToggleChecked(row)` (defaulting to `rowClicked(row)`), so single-select recipients are not exposed as checkboxes and checkbox controllers outside forwarding are. Space and Ctrl+Space toggle a checkable row; Enter/Return activates through `rowClicked`; AT press toggles a checkable row. |
| Reaction context menu ↔ strip | `history/view/reactions/history_view_reactions_selector.cpp` | Tab from the attached `Ui::PopupMenu` returns to the strip; Up/Down at the first/last enabled menu item enters the strip; Up/Down from the strip focuses the first/last enabled menu item; Escape closes the menu; expanded grid receives focus and owns arrows/Enter/Space. |
| Checked menu actions | `menu/menu_checked_action.cpp` | Menu actions that represent toggles (for example high-quality or spoiler send options) expose `checkable`/`checked` through `Ui::AccessibilityState`. |

Existing lib_ui-based accessibility for chats, messages, controls, and boxes is
left in place. The new layer is additive and does not change their behavior.
Row checkability is a controller capability, not a type test: checkable
controllers override `rowCheckable`, and only controllers whose checkbox toggle
differs from row activation override `rowToggleChecked`.

## Automated checks

`test/test_accessibility.cpp` registers a `-testagent` scenario selected by
`TDESKTOP_ACCESSIBILITY_SELF_TEST=1`. Its 23 stages cover a synthetic
provider with virtual and real children, selection and actions, stable identity
after a reorder, removed-child staleness and id reuse, foreign/null/invalid
selection targets, disabled/hidden/offscreen/empty states, isolated event
routing (including the root-object + child-index shape of child focus events, asserted as `child focus event uses root object and child index`),
large-provider linear lookup, the real `Ui::SettingsSlider` tab list via
selection, keyboard (including RTL and Home/End/Space), disabled state, and AT
press actions, plus queue-time-to-dispatch revalidation (removed child,
disabled child, removed action, disabled root), provider revision changes,
and external provider uninstall invalidation.

Last recorded Debug x64 run on December 15, 2026: `SCENARIO_RESULT: PASS
(failures: 0)` followed by `TEST_COMPLETE`, with `accessibility active=1`.
The event handler received state=8, selection=5, focus=1, name=1,
description=1, value=1, structure=2 and announcement=1 for the harness root.

Run it with a disposable `-workdir` containing a `testing` marker and an
evidence directory; the runner writes `test_log.txt` and ends with
`TEST_COMPLETE`:

```powershell
$env:TDESKTOP_ACCESSIBILITY_SELF_TEST = '1'
$env:QT_ACCESSIBILITY = '1'
$env:TDESKTOP_TEST_EVIDENCE_DIR = 'D:/Temp/sleepygram-a11y-evidence'
& .\out\Debug\SleepyGram.exe -testagent -workdir D:/Temp/sleepygram-a11y-portable
```

On Windows the test account fixture is not required for this self-test: an
empty disposable folder passes the session gate as `no-authorized-account`.
Event-count assertions run only when `QAccessible::isActive()` reports an
active bridge; the interface, action, selection, keyboard, and structure checks
always run.

## Still to verify or extend

- Real screen-reader verification (NVDA, plus JAWS and Windows Narrator where
  available, ideally with a real blind user) is recommended for later and is
  not required to continue: emoji, reactions including the menu↔strip loop,
  forwarding/recipient lists, send/schedule menus, tab strips, stories and GIFs,
  in English and Russian at 100% and 150% scaling. Record real speech honestly
  as "pending later check" until then.
- The painted stickers grid in the media panel still needs a Provider model
  (it remains a painted list without virtual children). GIF cells and the peer
  list are exposed but have no dedicated real-surface automated scenario yet.
- Painted profile/media/call screens listed in the plan are not migrated yet.
- Shared contributor guidance lives at
  `.agents/skills/telegram-accessibility/SKILL.md` (pointed to from
  `AGENTS.md`); keep feature/verification notes in sync with it.

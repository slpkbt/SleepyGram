/*
This file is part of SleepyGram Desktop.

For license and copyright information please follow this link:
https://github.com/slpkbt/SleepyGram/blob/dev/LEGAL
*/
#if defined _DEBUG || defined TDESKTOP_RELEASE_TEST_HARNESS

#include "test/test_accessibility.h"

#include "test/test_log.h"
#include "test/test_runner.h"
#include "boxes/peer_list_box.h"
#include "test/test_widgets.h"
#include "ui/accessibility/accessibility.h"
#include "ui/widgets/discrete_sliders.h"

#include <QtGui/QAccessible>
#include <QtGui/QKeyEvent>
#include <QtWidgets/QApplication>
#include <QtWidgets/QPushButton>

#include <algorithm>
#include <memory>
#include <optional>

#include <crl/crl_on_main.h>

namespace Test {
namespace {

struct EventCounters {
	QObject *root = nullptr;
	QAccessibleInterface *rootInterface = nullptr;
	int stateChanges = 0;
	int selectionChanges = 0;
	int focusChanges = 0;
	int nameChanges = 0;
	int descriptionChanges = 0;
	int valueChanges = 0;
	int structureChanges = 0;
	int announcements = 0;
	int lastFocusChild = -2;
	bool focusEventHadRootObject = false;
};

EventCounters *gCounters = nullptr;

void HandleAccessibilityEvent(QAccessibleEvent *event) {
	if (!gCounters || !event || !gCounters->root
		|| !gCounters->rootInterface) {
		return;
	}
	if (event->type() == QAccessible::ObjectDestroyed) {
		return;
	}
	if (event->object() && event->object() != gCounters->root) {
		return;
	}
	auto iface = event->accessibleInterface();
	if (!iface) {
		return;
	}
	const auto ours = (iface == gCounters->rootInterface)
		|| (iface->parent() == gCounters->rootInterface);
	if (!ours) {
		return;
	}
	switch (event->type()) {
	case QAccessible::StateChanged:
		++gCounters->stateChanges;
		break;
	case QAccessible::SelectionAdd:
	case QAccessible::SelectionRemove:
		++gCounters->selectionChanges;
		break;
	case QAccessible::Focus:
		++gCounters->focusChanges;
		gCounters->lastFocusChild = event->child();
		gCounters->focusEventHadRootObject = (event->object() == gCounters->root);
		break;
	case QAccessible::NameChanged:
		++gCounters->nameChanges;
		break;
	case QAccessible::DescriptionChanged:
		++gCounters->descriptionChanges;
		break;
	case QAccessible::ValueChanged:
		++gCounters->valueChanges;
		break;
	case QAccessible::ObjectReorder:
		++gCounters->structureChanges;
		break;
	case QAccessible::Announcement:
		++gCounters->announcements;
		break;
	default:
		break;
	}
}

struct HarnessItem {
	quint64 id = 0;
	QString name;
	QString description;
	bool checked = false;
	bool disabled = false;
	QString value;
	std::optional<QRect> rect;
};

class HarnessWidget final
	: public QWidget
	, public Ui::Accessibility::Provider {
public:
	HarnessWidget() {
		_button = new QPushButton(u"Actual button"_q, this);
		_button->setGeometry(10, 70, 140, 28);
		_items = {
			{ quint64(11), u"Alpha"_q, u"First item"_q, false },
			{ quint64(22), u"Beta"_q, u"Second item"_q, true },
		};
	}
	~HarnessWidget() override = default;

	[[nodiscard]] QPushButton *button() const {
		return _button;
	}
	[[nodiscard]] quint64 alphaId() const {
		return 11;
	}
	[[nodiscard]] quint64 betaId() const {
		return 22;
	}

	void swapItems() {
		std::swap(_items[0], _items[1]);
	}
	void addItem(
			quint64 id,
			const QString &name,
			const QString &description = {},
			bool checked = false) {
		_items.push_back(HarnessItem{
			.id = id,
			.name = name,
			.description = description,
			.checked = checked,
		});
	}
	bool removeItem(quint64 id) {
		const auto i = std::find_if(
			_items.begin(),
			_items.end(),
			[=](const HarnessItem &item) { return item.id == id; });
		if (i == _items.end()) {
			return false;
		}
		_items.erase(i);
		if (_selectedId == id) {
			_selectedId = 0;
		}
		return true;
	}
	bool renameItem(quint64 id, const QString &name) {
		if (auto item = findItem(id)) {
			item->name = name;
			return true;
		}
		return false;
	}
	bool setItemValue(quint64 id, const QString &value) {
		if (auto item = findItem(id)) {
			item->value = value;
			return true;
		}
		return false;
	}
	bool setItemDisabled(quint64 id, bool disabled) {
		if (auto item = findItem(id)) {
			item->disabled = disabled;
			return true;
		}
		return false;
	}
	bool setItemRect(quint64 id, const QRect &rect) {
		if (auto item = findItem(id)) {
			item->rect = rect;
			return true;
		}
		return false;
	}
	bool resetItemRect(quint64 id) {
		if (auto item = findItem(id)) {
			item->rect.reset();
			return true;
		}
		return false;
	}
	void clearSelection() {
		_selectedId = 0;
	}
	[[nodiscard]] quint64 selectedId() const {
		return _selectedId;
	}

	QAccessible::Role a11yRole() const override {
		return QAccessible::List;
	}
	QString a11yName() const override {
		return u"Accessibility harness"_q;
	}
	QAccessible::State a11yState() const override {
		auto state = QAccessible::State();
		state.focusable = true;
		state.focused = hasFocus();
		return state;
	}
	int a11yChildCount() const override {
		return int(_items.size()) + (_button ? 1 : 0);
	}
	Ui::Accessibility::Child a11yChild(int index) const override {
		if (index >= 0 && index < int(_items.size())) {
			const auto &item = _items[index];
			auto result = Ui::Accessibility::Child();
			result.id = item.id;
			result.role = item.checked
				? QAccessible::CheckBox
				: QAccessible::Button;
			result.name = item.name;
			result.description = item.description;
			result.value = item.value;
			result.rect = item.rect.value_or(
				QRect(10, 10 + index * 24, 120, 20));
			result.actions = {
				QAccessibleActionInterface::pressAction(),
				QAccessibleActionInterface::setFocusAction(),
			};
			result.state.focusable = true;
			result.state.selectable = true;
			result.state.checked = item.checked;
			result.state.disabled = item.disabled;
			result.state.selected = (_selectedId == item.id);
			result.state.focused = hasFocus() && (_selectedId == item.id);
			return result;
		}
		if (_button && index == int(_items.size())) {
			auto result = Ui::Accessibility::Child();
			result.widget = _button;
			return result;
		}
		return {};
	}
	int a11yIndexOfChild(quint64 id) const override {
		for (auto i = 0; i != int(_items.size()); ++i) {
			if (_items[i].id == id) {
				return i;
			}
		}
		return -1;
	}
	QStringList a11yActions(quint64 id) const override {
		return (a11yIndexOfChild(id) >= 0)
			? QStringList{
				QAccessibleActionInterface::pressAction(),
				QAccessibleActionInterface::setFocusAction(),
			}
			: QStringList();
	}
	void a11yDoAction(quint64 id, const QString &action) override {
		if (a11yIndexOfChild(id) < 0) {
			++invalidActions;
			return;
		}
		if (action == QAccessibleActionInterface::setFocusAction()) {
			_selectedId = id;
			++focusActions;
			if (!hasFocus()) {
				setFocus(Qt::OtherFocusReason);
			}
			Ui::Accessibility::StateChanged(this, id);
			Ui::Accessibility::FocusChanged(this, id);
		} else if (action == QAccessibleActionInterface::pressAction()) {
			_selectedId = id;
			lastPressedId = id;
			++pressActions;
			Ui::Accessibility::StateChanged(this, id);
		}
	}
	quint64 a11yFocusedChild() const override {
		return hasFocus() ? _selectedId : 0;
	}
	bool a11ySelectionList() const override {
		return true;
	}
	std::vector<quint64> a11ySelectedChildren() const override {
		return _selectedId ? std::vector<quint64>{ _selectedId } : std::vector<quint64>{};
	}
	bool a11ySelectChild(quint64 id, bool selected) override {
		if (a11yIndexOfChild(id) < 0) {
			return false;
		}
		if (selected) {
			_selectedId = id;
		} else if (_selectedId == id) {
			_selectedId = 0;
		}
		++selectCalls;
		Ui::Accessibility::StateChanged(this, id);
		Ui::Accessibility::SelectionChanged(this, id);
		return true;
	}

	int pressActions = 0;
	int focusActions = 0;
	int selectCalls = 0;
	int invalidActions = 0;
	quint64 lastPressedId = 0;

private:
	HarnessItem *findItem(quint64 id) {
		const auto i = std::find_if(
			_items.begin(),
			_items.end(),
			[=](const HarnessItem &item) { return item.id == id; });
		return (i != _items.end()) ? &*i : nullptr;
	}

	std::vector<HarnessItem> _items;
	QPushButton *_button = nullptr;
	quint64 _selectedId = 0;
};

class CountingProviderWidget final
	: public QWidget
	, public Ui::Accessibility::Provider {
public:
	static constexpr auto kChildren = 200;

	QAccessible::Role a11yRole() const override {
		return QAccessible::List;
	}
	QString a11yName() const override {
		return u"Counting provider"_q;
	}
	int a11yChildCount() const override {
		return kChildren;
	}
	Ui::Accessibility::Child a11yChild(int index) const override {
		++childLookups;
		if (index < 0 || index >= kChildren) {
			return {};
		}
		auto result = Ui::Accessibility::Child();
		result.id = quint64(index + 1);
		result.role = QAccessible::ListItem;
		result.name = u"Item %1"_q.arg(index + 1);
		result.rect = QRect(0, 0, 10, 10);
		result.state.selectable = true;
		return result;
	}
	int a11yIndexOfChild(quint64 id) const override {
		const auto index = int(id) - 1;
		return (id && index >= 0 && index < kChildren) ? index : -1;
	}
	quint64 a11yFocusedChild() const override {
		return 0;
	}

	mutable int childLookups = 0;
};

class MutableProviderWidget final
	: public QWidget
	, public Ui::Accessibility::Provider {
public:
	struct Entry {
		quint64 id = 0;
		QString name;
		bool disabled = false;
		QStringList actions;
	};

	MutableProviderWidget() {
		setWindowTitle(u"Mutable accessibility provider"_q);
		resize(200, 120);
	}
	~MutableProviderWidget() override = default;

	void add(quint64 id, const QString &name) {
		_entries.push_back({
			.id = id,
			.name = name,
			.actions = { QAccessibleActionInterface::pressAction() },
		});
	}
	bool remove(quint64 id) {
		const auto i = find(id);
		if (i == _entries.end()) {
			return false;
		}
		_entries.erase(i);
		return true;
	}
	void setDisabled(quint64 id, bool disabled) {
		if (const auto i = find(id); i != _entries.end()) {
			i->disabled = disabled;
		}
	}
	void clearActions(quint64 id) {
		if (const auto i = find(id); i != _entries.end()) {
			i->actions.clear();
		}
	}
	void replaceName(quint64 id, const QString &name) {
		if (const auto i = find(id); i != _entries.end()) {
			i->name = name;
			++revision;
		}
	}

	QAccessible::Role a11yRole() const override {
		return QAccessible::List;
	}
	QString a11yName() const override {
		return u"Mutable provider"_q;
	}
	quint64 a11yRevision() const override {
		return revision;
	}
	int a11yChildCount() const override {
		return int(_entries.size());
	}
	Ui::Accessibility::Child a11yChild(int index) const override {
		if (index < 0 || index >= int(_entries.size())) {
			return {};
		}
		const auto &entry = _entries[index];
		auto result = Ui::Accessibility::Child();
		result.id = entry.id;
		result.role = QAccessible::Button;
		result.name = entry.name;
		result.rect = QRect(0, index * 20, 120, 20);
		result.state.disabled = entry.disabled;
		result.actions = entry.actions;
		return result;
	}
	int a11yIndexOfChild(quint64 id) const override {
		for (auto i = 0; i != int(_entries.size()); ++i) {
			if (_entries[i].id == id) {
				return i;
			}
		}
		return -1;
	}
	QStringList a11yActions(quint64 id) const override {
		if (const auto i = find(id); i != _entries.end()) {
			return i->actions;
		}
		return {};
	}
	void a11yDoAction(quint64 id, const QString &action) override {
		if (action == QAccessibleActionInterface::pressAction()) {
			++activations;
			lastActivated = id;
		}
	}

	std::vector<Entry> _entries;
	quint64 revision = 1;
	int activations = 0;
	quint64 lastActivated = 0;

private:
	[[nodiscard]] std::vector<Entry>::iterator find(quint64 id) {
		return std::find_if(
			_entries.begin(),
			_entries.end(),
			[=](const Entry &entry) { return entry.id == id; });
	}
	[[nodiscard]] std::vector<Entry>::const_iterator find(
			quint64 id) const {
		return std::find_if(
			_entries.begin(),
			_entries.end(),
			[=](const Entry &entry) { return entry.id == id; });
	}
};

class ExternalProvider final
	: public QObject
	, public Ui::Accessibility::Provider {
public:
	explicit ExternalProvider(not_null<QWidget*> widget)
	: QObject(widget) {
		Ui::Accessibility::InstallProvider(widget, this);
	}
	~ExternalProvider() override {
		Ui::Accessibility::UninstallProvider(this);
	}

	QAccessible::Role a11yRole() const override {
		return QAccessible::List;
	}
	QString a11yName() const override {
		return u"External provider"_q;
	}
	int a11yChildCount() const override {
		return 1;
	}
	Ui::Accessibility::Child a11yChild(int index) const override {
		if (index != 0) {
			return {};
		}
		auto result = Ui::Accessibility::Child();
		result.id = 1;
		result.role = QAccessible::Button;
		result.name = u"External item"_q;
		result.rect = QRect(0, 0, 100, 24);
		result.actions = { QAccessibleActionInterface::pressAction() };
		return result;
	}
	int a11yIndexOfChild(quint64 id) const override {
		return (id == 1) ? 0 : -1;
	}
	QStringList a11yActions(quint64 id) const override {
		if (id == 1) {
			return { QAccessibleActionInterface::pressAction() };
		}
		return {};
	}
	void a11yDoAction(quint64 id, const QString &action) override {
		if (id == 1 && action == QAccessibleActionInterface::pressAction()) {
			++activations;
		}
	}

	int activations = 0;
};

struct SelfTestState {
	std::unique_ptr<HarnessWidget> root;
	std::unique_ptr<HarnessWidget> other;
	std::unique_ptr<CountingProviderWidget> large;
	QAccessibleInterface *otherInterface = nullptr;
	QAccessibleActionInterface *staleAction = nullptr;
	QAccessibleInterface *gammaInterface = nullptr;
	QAccessibleInterface *largeInterface = nullptr;
	std::unique_ptr<Ui::SettingsSlider> slider;
	QAccessibleInterface *rootInterface = nullptr;
	QAccessibleInterface *alphaInterface = nullptr;
	QAccessibleInterface *betaInterface = nullptr;
	QAccessibleInterface *sliderInterface = nullptr;
	EventCounters counters;
	QAccessible::UpdateHandler previousHandler = nullptr;
	bool handlerInstalled = false;
	rpl::lifetime sliderLifetime;
	int sliderActivations = 0;
	int lastSliderSection = -1;
	std::unique_ptr<MutableProviderWidget> mutableProvider;
	QAccessibleInterface *mutableInterface = nullptr;
	std::unique_ptr<QWidget> externalWidget;
	ExternalProvider *externalAdapter = nullptr;
	QAccessibleInterface *externalInterface = nullptr;
	QAccessibleInterface *externalChild = nullptr;
	bool externalReady = false;
	bool mutableReady = false;
};

} // namespace

void AppendAccessibilitySelfTest(not_null<Runner*> runner) {
	const auto state = std::make_shared<SelfTestState>();

	runner->onFinish([=] {
		if (state->handlerInstalled) {
			QAccessible::installUpdateHandler(state->previousHandler);
			state->handlerInstalled = false;
		}
		gCounters = nullptr;
		state->counters.root = nullptr;
		state->counters.rootInterface = nullptr;
		state->sliderLifetime.destroy();
		state->slider.reset();
		state->externalAdapter = nullptr;
		state->externalChild = nullptr;
		state->externalInterface = nullptr;
		state->externalWidget.reset();
		state->externalReady = false;
		state->mutableInterface = nullptr;
		state->mutableProvider.reset();
		state->mutableReady = false;
		state->largeInterface = nullptr;
		state->large.reset();
		state->gammaInterface = nullptr;
		state->staleAction = nullptr;
		state->otherInterface = nullptr;
		state->other.reset();
		state->root.reset();
	});

	runner->add({
		.name = u"accessibility core: build provider and query interface"_q,
		.run = [=] {
			state->root = std::make_unique<HarnessWidget>();
			state->root->setWindowTitle(u"Accessibility self-test"_q);
			state->root->resize(320, 180);
			state->root->show();
			state->counters.root = state->root.get();
			gCounters = &state->counters;
			if (!state->handlerInstalled) {
				state->previousHandler = QAccessible::installUpdateHandler(
					&HandleAccessibilityEvent);
				state->handlerInstalled = true;
			}
			state->rootInterface = QAccessible::queryAccessibleInterface(
				state->root.get());
			state->counters.rootInterface = state->rootInterface;
			Note(u"accessibility active=%1 interface=%2"_q
				.arg(QAccessible::isActive() ? 1 : 0)
				.arg(state->rootInterface ? 1 : 0));
		},
		.until = [=] {
			return state->rootInterface != nullptr;
		},
		.then = [=] {
			auto iface = state->rootInterface;
			if (!iface) {
				Check(false, u"Provider interface is created"_q);
				return;
			}
			Check(
				iface->role() == QAccessible::List,
				u"root role is List"_q,
				u"role=%1"_q.arg(int(iface->role())));
			Check(
				iface->text(QAccessible::Name) == u"Accessibility harness"_q,
				u"root name comes from Provider"_q,
				iface->text(QAccessible::Name));
			Check(
				iface->childCount() == 3,
				u"two virtual children plus one real child"_q,
				u"count=%1"_q.arg(iface->childCount()));

			auto alpha = iface->child(0);
			auto beta = iface->child(1);
			auto real = iface->child(2);
			state->alphaInterface = alpha;
			state->betaInterface = beta;
			Check(
				alpha && alpha->role() == QAccessible::Button
					&& alpha->text(QAccessible::Name) == u"Alpha"_q,
				u"first virtual child is Alpha button"_q);
			Check(
				alpha
					&& alpha->text(QAccessible::Description) == u"First item"_q,
				u"child description is exposed"_q);
			auto actions = alpha
				? alpha->actionInterface()
				: nullptr;
			Check(
				actions && actions->actionNames().contains(
					QAccessibleActionInterface::pressAction())
					&& actions->actionNames().contains(
						QAccessibleActionInterface::setFocusAction()),
				u"press and setFocus actions are advertised"_q);
			Check(
				beta && beta->role() == QAccessible::CheckBox
					&& beta->state().checked
					&& beta->state().selectable,
				u"second virtual child exposes CheckBox checked state"_q);
			Check(
				alpha && alpha->parent() == iface,
				u"virtual child parent is the root interface"_q);
			Check(
				iface->indexOfChild(alpha) == 0
					&& iface->indexOfChild(beta) == 1,
				u"indexOfChild maps virtual children back"_q);
			const auto expectedRect = QRect(
				state->root->mapToGlobal(QPoint(10, 10)),
				QSize(120, 20));
			Check(
				alpha && alpha->rect() == expectedRect,
				u"virtual child geometry matches provider rect"_q,
				u"actual=%1,%2 %3x%4 expected=%5,%6 %7x%8"_q
					.arg(alpha ? alpha->rect().x() : -1)
					.arg(alpha ? alpha->rect().y() : -1)
					.arg(alpha ? alpha->rect().width() : 0)
					.arg(alpha ? alpha->rect().height() : 0)
					.arg(expectedRect.x())
					.arg(expectedRect.y())
					.arg(expectedRect.width())
					.arg(expectedRect.height()));
			Check(
				iface->childAt(50, 20) == alpha,
				u"childAt resolves the virtual child rectangle"_q);
			auto expectedReal = QAccessible::queryAccessibleInterface(
				state->root->button());
			Check(
				real && real == expectedReal,
				u"real child is delegated to Qt's accessible interface"_q);
			Check(
				iface->indexOfChild(real) == 2,
				u"real child index is preserved"_q);
			Check(
				real && real->text(QAccessible::Name) == u"Actual button"_q,
				u"real QPushButton keeps its accessible name"_q);
			auto selection = iface->selectionInterface();
			Check(selection != nullptr, u"selection interface is exposed"_q);
			if (selection && alpha && beta) {
				Check(
					selection->selectedItemCount() == 0,
					u"selection starts empty"_q);
				Check(
					selection->select(alpha),
					u"selectionInterface.select accepts Alpha"_q);
				Check(
					selection->selectedItemCount() == 1
						&& selection->selectedItem(0) == alpha,
					u"selected item is Alpha"_q);
				Check(
					selection->select(beta),
					u"selecting Beta replaces single selection"_q);
				Check(
					selection->selectedItemCount() == 1
						&& selection->selectedItem(0) == beta,
					u"selection replaces Alpha with Beta"_q);
				Check(
					selection->unselect(beta),
					u"unselect clears Beta"_q);
				Check(
					selection->selectedItemCount() == 0,
					u"selection is empty after unselect"_q);
				Check(
					state->root->selectCalls == 3,
					u"every selection call reaches Provider"_q,
					u"calls=%1"_q.arg(state->root->selectCalls));
			}
			Check(
				actions && actions->actionNames().contains(
					QAccessibleActionInterface::setFocusAction()),
				u"alpha has setFocus action"_q);
		},
	});

	runner->add({
		.name = u"accessibility core: queued press and reorder identity"_q,
		.run = [=] {
			if (state->alphaInterface) {
				state->alphaInterface->actionInterface()->doAction(
					QAccessibleActionInterface::pressAction());
			}
		},
		.until = [=] {
			return state->root && state->root->pressActions == 1;
		},
		.then = [=] {
			Check(
				state->root && state->root->lastPressedId == 11,
				u"press action dispatches to Alpha's id"_q);
			state->root->swapItems();
			Ui::Accessibility::StructureChanged(state->root.get());
			Check(
				state->rootInterface
					&& state->rootInterface->child(0)
					&& state->rootInterface->child(0)->text(
						QAccessible::Name) == u"Beta"_q,
				u"child order follows the reordered model"_q);
			Check(
				state->rootInterface
					&& state->rootInterface->indexOfChild(
						state->alphaInterface) == 1,
				u"old Alpha interface resolves its new index"_q);
			if (state->alphaInterface) {
				state->alphaInterface->actionInterface()->doAction(
					QAccessibleActionInterface::pressAction());
			}
		},
	});

	runner->add({
		.name = u"accessibility core: stale child id and events"_q,
		.until = [=] {
			return state->root && state->root->pressActions == 2;
		},
		.then = [=] {
			Check(
				state->root && state->root->lastPressedId == 11
					&& state->root->pressActions == 2,
				u"action on stale Alpha interface still presses Alpha"_q);
			if (!state->root || !state->rootInterface) {
				return;
			}
			Ui::Accessibility::NameChanged(state->root.get(), 11);
			Ui::Accessibility::DescriptionChanged(state->root.get(), 11);
			Ui::Accessibility::ValueChanged(state->root.get(), 11);
			Ui::Accessibility::StateChanged(state->root.get(), 11);
			if (auto selection = state->rootInterface->selectionInterface()) {
				if (state->alphaInterface) {
					selection->select(state->alphaInterface);
				}
			}
			Ui::Accessibility::SelectionChanged(state->root.get(), 11);
			Ui::Accessibility::FocusChanged(state->root.get(), 11);
			Ui::Accessibility::StructureChanged(state->root.get());
			if (QAccessible::isActive()) {
				Ui::Accessibility::Announce(
					state->root.get(),
					u"Accessibility test announcement"_q);
			}
			Note(u"events: state=%1 selection=%2 focus=%3 name=%4 description=%5 value=%6 structure=%7 announcement=%8 active=%9"_q
				.arg(state->counters.stateChanges)
				.arg(state->counters.selectionChanges)
				.arg(state->counters.focusChanges)
				.arg(state->counters.nameChanges)
				.arg(state->counters.descriptionChanges)
				.arg(state->counters.valueChanges)
				.arg(state->counters.structureChanges)
				.arg(state->counters.announcements)
				.arg(QAccessible::isActive() ? 1 : 0));
			Check(
				state->counters.lastFocusChild == 1
					&& state->counters.focusEventHadRootObject,
				u"child focus event uses root object and child index"_q,
				u"child=%1 rootObject=%2"_q
					.arg(state->counters.lastFocusChild)
					.arg(state->counters.focusEventHadRootObject ? 1 : 0));
			if (QAccessible::isActive()) {
				Check(
					state->counters.stateChanges > 0
						&& state->counters.focusChanges > 0
						&& state->counters.nameChanges > 0
						&& state->counters.descriptionChanges > 0
						&& state->counters.valueChanges > 0
						&& state->counters.structureChanges > 0
						&& state->counters.announcements > 0,
					u"targeted accessibility events reach the update handler"_q);
			}
		},
	});

	runner->add({
		.name = u"accessibility core: removed child becomes stale safely"_q,
		.run = [=] {
			if (!state->root || !state->rootInterface) {
				return;
			}
			if (state->alphaInterface) {
				state->staleAction = state->alphaInterface->actionInterface();
			}
			state->root->removeItem(11);
			Ui::Accessibility::StructureChanged(state->root.get());
		},
		.until = [=] {
			return true;
		},
		.then = [=] {
			if (!state->root || !state->rootInterface) {
				Check(false, u"root exists for stale child checks"_q);
				return;
			}
			const auto beforePress = state->root->pressActions;
			const auto beforeId = state->root->lastPressedId;
			if (state->staleAction) {
				state->staleAction->doAction(
					QAccessibleActionInterface::pressAction());
			}
			Check(
				state->staleAction != nullptr,
				u"stale child had an action interface before removal"_q);
			Check(
				state->root->pressActions == beforePress
					&& state->root->lastPressedId == beforeId,
				u"removed child action is ignored"_q,
				u"press=%1 last=%2"_q
					.arg(state->root->pressActions)
					.arg(state->root->lastPressedId));
			auto alpha = state->alphaInterface;
			Check(
				alpha && !alpha->isValid(),
				u"removed child interface is invalid"_q);
			Check(
				alpha && alpha->role() == QAccessible::NoRole,
				u"removed child reports NoRole"_q);
			Check(
				alpha && alpha->text(QAccessible::Name).isEmpty(),
				u"removed child has no name"_q);
			Check(
				alpha && alpha->rect().isEmpty(),
				u"removed child has no rect"_q);
			Check(
				state->rootInterface->indexOfChild(alpha) == -1,
				u"removed child is not in the tree"_q);
			Check(
				state->rootInterface->childCount() == 2,
				u"root count drops after removal"_q,
				u"count=%1"_q.arg(state->rootInterface->childCount()));
			Check(
				state->rootInterface->childAt(50, 45) == nullptr,
				u"old child rectangle is no longer hittable"_q);

			state->root->addItem(33, u"Gamma"_q, u"Third item"_q);
			Ui::Accessibility::StructureChanged(state->root.get());
			state->gammaInterface = state->rootInterface->child(1);
			auto gamma = state->gammaInterface;
			Check(
				state->rootInterface->childCount() == 3,
				u"root count grows after insertion"_q);
			Check(
				gamma && gamma->text(QAccessible::Name) == u"Gamma"_q
					&& gamma->text(QAccessible::Description)
						== u"Third item"_q,
				u"inserted child exposes its name and description"_q);
			Check(
				state->rootInterface->indexOfChild(gamma) == 1,
				u"inserted child maps to its index"_q);
			Check(
				alpha && !alpha->isValid()
					&& alpha->text(QAccessible::Name).isEmpty(),
				u"old removed interface does not alias the reused index"_q);
			Check(
				state->rootInterface->childAt(50, 45) == gamma,
				u"childAt resolves the inserted child"_q);
			state->root->setItemValue(33, u"v=7"_q);
			Check(
				gamma && gamma->text(QAccessible::Value) == u"v=7"_q,
				u"child value is read dynamically"_q);
			state->root->renameItem(33, u"Gamma prime"_q);
			Check(
				gamma && gamma->text(QAccessible::Name) == u"Gamma prime"_q,
				u"renamed child updates immediately"_q);
			state->root->renameItem(33, u"Gamma"_q);
		},
	});

	runner->add({
		.name = u"accessibility core: selection edges and foreign children"_q,
		.run = [=] {
			if (!state->other) {
				state->other = std::make_unique<HarnessWidget>();
				state->other->resize(320, 180);
				state->otherInterface = QAccessible::queryAccessibleInterface(
					state->other.get());
			}
		},
		.until = [=] {
			return state->otherInterface != nullptr;
		},
		.then = [=] {
			if (!state->root || !state->rootInterface || !state->otherInterface) {
				Check(false, u"selection edge fixtures exist"_q);
				return;
			}
			auto selection = state->rootInterface->selectionInterface();
			auto otherAlpha = state->otherInterface->child(0);
			Check(
				selection != nullptr,
				u"selection interface exists for edge checks"_q);
			Check(
				otherAlpha
					&& otherAlpha->text(QAccessible::Name) == u"Alpha"_q,
				u"second root exposes its own Alpha"_q);
			if (!selection || !otherAlpha || !state->gammaInterface
				|| !state->betaInterface) {
				return;
			}
			auto &root = *state->root;
			state->root->clearSelection();
			const auto before = root.selectCalls;
			Check(
				!selection->select(otherAlpha),
				u"selection rejects a child from another root"_q);
			Check(
				!selection->isSelected(otherAlpha),
				u"foreign child is not reported selected"_q);
			Check(
				!selection->select(nullptr)
					&& !selection->unselect(nullptr)
					&& !selection->isSelected(nullptr),
				u"null selection targets are rejected safely"_q);
			Check(
				!root.a11ySelectChild(9999, true),
				u"provider rejects unknown selection id"_q);
			Check(
				root.selectCalls == before,
				u"rejected selection calls do not reach Provider"_q,
				u"calls=%1"_q.arg(root.selectCalls));
			Check(
				!selection->select(state->alphaInterface)
					&& root.selectCalls == before,
				u"selection rejects a removed child interface"_q);
			Check(
				selection->selectedItemCount() == 0,
				u"rejected selections leave selection empty"_q);
			Check(
				selection->select(state->gammaInterface)
					&& root.selectedId() == 33
					&& state->gammaInterface->state().selected,
				u"valid child becomes selected"_q);
			Check(
				selection->selectedItemCount() == 1
					&& selection->selectedItem(0) == state->gammaInterface,
				u"selected item resolves to the chosen child"_q);
			Check(
				selection->select(state->betaInterface)
					&& root.selectedId() == 22
					&& state->betaInterface->state().selected
					&& !state->gammaInterface->state().selected,
				u"single selection replaces the previous child"_q);
			Check(
				selection->unselect(state->betaInterface)
					&& selection->selectedItemCount() == 0
					&& root.selectedId() == 0,
				u"unselect clears the selected child"_q);
			Check(
				root.selectCalls == before + 3,
				u"valid selection calls reach Provider once each"_q,
				u"calls=%1 expected=%2"_q
					.arg(root.selectCalls)
					.arg(before + 3));
			root.clearSelection();
		},
	});

	runner->add({
		.name = u"accessibility core: disabled state propagates safely"_q,
		.run = [=] {
		},
		.until = [=] {
			return true;
		},
		.then = [=] {
			if (!state->root || !state->rootInterface
				|| !state->betaInterface || !state->gammaInterface) {
				Check(false, u"disabled fixtures exist"_q);
				return;
			}
			auto iface = state->rootInterface;
			auto beta = state->betaInterface;
			auto gamma = state->gammaInterface;
			Check(
				state->root->isVisible()
					&& !beta->state().disabled
					&& !gamma->state().disabled,
				u"fixtures start enabled and visible"_q);
			Check(
				beta->actionInterface() != nullptr
					&& gamma->actionInterface() != nullptr,
				u"enabled children advertise actions"_q);
			state->root->setItemDisabled(33, true);
			Check(
				gamma->state().disabled,
				u"provider-disabled child reports disabled"_q);
			Check(
				gamma->actionInterface() == nullptr,
				u"disabled child exposes no action interface"_q);
			state->root->setEnabled(false);
			Check(
				iface->state().disabled,
				u"disabled root reports disabled"_q);
			Check(
				beta->state().disabled,
				u"disabling root disables enabled virtual children"_q);
			Check(
				beta->actionInterface() == nullptr,
				u"disabled root suppresses child actions"_q);
			Check(
				iface->focusChild() == nullptr,
				u"disabled root has no accessible focus child"_q);
			auto selection = iface->selectionInterface();
			Check(
				!selection || !selection->select(beta),
				u"disabled root rejects selection"_q);
			Check(
				state->root->selectedId() == 0,
				u"rejected selection does not change provider state"_q);
			state->root->setEnabled(true);
			Check(
				!iface->state().disabled && !beta->state().disabled,
				u"re-enabling root clears inherited disabled state"_q);
			Check(
				beta->actionInterface() != nullptr,
				u"re-enabled child actions return"_q);
			Check(
				gamma->state().disabled
					&& gamma->actionInterface() == nullptr,
				u"individually disabled child stays disabled"_q);
			state->root->setItemDisabled(33, false);
			Check(
				!gamma->state().disabled
					&& gamma->actionInterface() != nullptr,
				u"re-enabled child restores its actions"_q);
		},
	});

	runner->add({
		.name = u"accessibility core: hidden root marks tree invisible"_q,
		.run = [=] {
			if (state->root) {
				state->root->hide();
			}
		},
		.until = [=] {
			return state->root && !state->root->isVisible();
		},
		.then = [=] {
			if (!state->root || !state->rootInterface
				|| !state->betaInterface) {
				Check(false, u"hidden fixtures exist"_q);
				return;
			}
			Check(
				state->rootInterface->state().invisible,
				u"hidden root reports invisible"_q);
			Check(
				!state->betaInterface->isValid(),
				u"hidden root invalidates child interfaces"_q);
			Check(
				state->betaInterface->state().invisible,
				u"hidden root marks children invisible"_q);
		},
	});

	runner->add({
		.name = u"accessibility core: shown root restores visible state"_q,
		.run = [=] {
			if (state->root) {
				state->root->show();
			}
		},
		.until = [=] {
			return state->root && state->root->isVisible();
		},
		.then = [=] {
			if (!state->root || !state->rootInterface
				|| !state->betaInterface) {
				Check(false, u"shown fixtures exist"_q);
				return;
			}
			Check(
				!state->rootInterface->state().invisible,
				u"shown root reports visible"_q);
			Check(
				state->betaInterface->isValid(),
				u"shown root validates child interfaces again"_q);
			Check(
				!state->betaInterface->state().invisible,
				u"shown root clears invisible child state"_q);
		},
	});

	runner->add({
		.name = u"accessibility core: offscreen and empty rectangles"_q,
		.run = [=] {
			if (state->root) {
				state->root->setItemRect(22, QRect(5000, 10, 120, 20));
				state->root->setItemRect(33, QRect());
			}
		},
		.until = [=] {
			return true;
		},
		.then = [=] {
			if (!state->root || !state->rootInterface
				|| !state->betaInterface || !state->gammaInterface) {
				return;
			}
			auto iface = state->rootInterface;
			auto beta = state->betaInterface;
			auto gamma = state->gammaInterface;
			Check(
				beta->state().offscreen && !beta->state().invisible,
				u"off-widget child reports offscreen"_q);
			Check(
				beta->rect().size() == QSize(120, 20),
				u"offscreen child keeps its global rect size"_q);
			Check(
				gamma->state().invisible && gamma->rect().isEmpty(),
				u"empty child rectangle reports invisible"_q);
			Check(
				iface->childAt(50, 20) == nullptr
					&& iface->childAt(50, 45) == nullptr,
				u"childAt ignores offscreen and empty children"_q);
			state->root->resetItemRect(22);
			state->root->resetItemRect(33);
			Check(
				!beta->state().offscreen && !beta->state().invisible,
				u"restored child is visible again"_q);
			Check(
				!gamma->state().invisible,
				u"restored empty child is visible again"_q);
			Check(
				iface->childAt(50, 20) == beta
					&& iface->childAt(50, 45) == gamma,
				u"childAt resolves restored children"_q);
		},
	});

	runner->add({
		.name = u"accessibility core: event routing is isolated"_q,
		.run = [=] {
		},
		.until = [=] {
			return true;
		},
		.then = [=] {
			if (!state->root || !state->rootInterface) {
				Check(false, u"event routing fixtures exist"_q);
				return;
			}
			auto &c = state->counters;
			const auto before = c;
			const auto other = state->other.get();
			if (other) {
				Ui::Accessibility::NameChanged(other, 11);
				Ui::Accessibility::DescriptionChanged(other, 11);
				Ui::Accessibility::ValueChanged(other, 11);
				Ui::Accessibility::StateChanged(other, 11);
				Ui::Accessibility::SelectionChanged(other, 11);
				Ui::Accessibility::FocusChanged(other, 11);
				Ui::Accessibility::StructureChanged(other);
				Ui::Accessibility::Announce(other, u"other root"_q);
			}
			Ui::Accessibility::NameChanged(nullptr, 11);
			Ui::Accessibility::DescriptionChanged(nullptr, 11);
			Ui::Accessibility::ValueChanged(nullptr, 11);
			Ui::Accessibility::StateChanged(nullptr, 11);
			Ui::Accessibility::SelectionChanged(nullptr, 11);
			Ui::Accessibility::FocusChanged(nullptr, 11);
			Ui::Accessibility::StructureChanged(nullptr);
			Ui::Accessibility::Announce(nullptr, u"no widget"_q);
			const auto root = state->root.get();
			for (const auto id : { quint64(999999), quint64(1), quint64(0) }) {
				if (id) {
					Ui::Accessibility::NameChanged(root, id);
					Ui::Accessibility::DescriptionChanged(root, id);
					Ui::Accessibility::ValueChanged(root, id);
					Ui::Accessibility::StateChanged(root, id);
					Ui::Accessibility::SelectionChanged(root, id);
					Ui::Accessibility::FocusChanged(root, id);
				}
			}
			Check(
				c.stateChanges == before.stateChanges
					&& c.selectionChanges == before.selectionChanges
					&& c.focusChanges == before.focusChanges
					&& c.nameChanges == before.nameChanges
					&& c.descriptionChanges == before.descriptionChanges
					&& c.valueChanges == before.valueChanges
					&& c.structureChanges == before.structureChanges
					&& c.announcements == before.announcements,
				u"events for other roots, null objects and unknown ids are isolated"_q,
				u"state=%1 name=%2 structure=%3"_q
					.arg(c.stateChanges - before.stateChanges)
					.arg(c.nameChanges - before.nameChanges)
					.arg(c.structureChanges - before.structureChanges));
			const auto namesBefore = c.nameChanges;
			Ui::Accessibility::NameChanged(root);
			Check(
				c.nameChanges == namesBefore + 1,
				u"root-level NameChanged reaches the handler"_q);
			const auto structuresBefore = c.structureChanges;
			Ui::Accessibility::StructureChanged(root);
			Check(
				c.structureChanges == structuresBefore + 1,
				u"root-level StructureChanged reaches the handler"_q);
			if (QAccessible::isActive()) {
				const auto announcementsBefore = c.announcements;
				Ui::Accessibility::Announce(
					root,
					u"Scoped announcement"_q,
					true);
				Check(
					c.announcements == announcementsBefore + 1,
					u"root-level Announce reaches the handler once"_q);
			}
			const auto position = Ui::Accessibility::Position(2, 5);
			Check(
				position.contains(u"2"_q) && position.contains(u"5"_q),
				u"Position inserts the index and total"_q,
				position);
		},
	});

	runner->add({
		.name = u"accessibility core: large provider lookup stays linear"_q,
		.run = [=] {
			state->large = std::make_unique<CountingProviderWidget>();
			state->large->resize(50, 50);
			state->large->show();
			state->largeInterface = QAccessible::queryAccessibleInterface(
				state->large.get());
		},
		.until = [=] {
			return state->largeInterface != nullptr;
		},
		.then = [=] {
			auto iface = state->largeInterface;
			if (!iface || !state->large) {
				Check(false, u"counting provider interface is created"_q);
				return;
			}
			Check(
				iface->childCount() == CountingProviderWidget::kChildren,
				u"counting provider exposes all children"_q,
				u"count=%1"_q.arg(iface->childCount()));
			state->large->childLookups = 0;
			Check(
				iface->focusChild() == nullptr,
				u"focusChild returns null when provider reports no focus"_q);
			Check(
				state->large->childLookups == 0,
				u"focusChild does not scan all children"_q,
				u"lookups=%1"_q.arg(state->large->childLookups));
			state->large->childLookups = 0;
			auto probesOk = true;
			for (const auto index : { 0, 50, 100, 150, 199 }) {
				auto child = iface->child(index);
				probesOk = probesOk
					&& child
					&& child->text(QAccessible::Name)
						== u"Item %1"_q.arg(index + 1);
			}
			Check(
				probesOk,
				u"child by index resolves the requested item"_q);
			Check(
				state->large->childLookups <= 12,
				u"indexed child probes do not scan siblings"_q,
				u"lookups=%1"_q.arg(state->large->childLookups));
			state->large->childLookups = 0;
			for (auto i = 0; i != CountingProviderWidget::kChildren; ++i) {
				iface->child(i);
			}
			Check(
				state->large->childLookups <= CountingProviderWidget::kChildren,
				u"full child enumeration is linear"_q,
				u"lookups=%1 children=%2"_q
					.arg(state->large->childLookups)
					.arg(CountingProviderWidget::kChildren));
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: query tabs and selection"_q,
		.run = [=] {
			if (!state->root) {
				return;
			}
			state->slider = std::make_unique<Ui::SettingsSlider>(
				state->root.get());
			state->slider->setSections({
				u"One"_q,
				u"Two"_q,
				u"Three"_q,
			});
			state->slider->resize(300, 44);
			state->slider->show();
			state->slider->sectionActivated(
			) | rpl::on_next([=](int index) {
				state->lastSliderSection = index;
				++state->sliderActivations;
			}, state->sliderLifetime);
			state->sliderInterface = QAccessible::queryAccessibleInterface(
				state->slider.get());
		},
		.until = [=] {
			return state->sliderInterface != nullptr;
		},
		.then = [=] {
			auto iface = state->sliderInterface;
			if (!iface) {
				Check(false, u"DiscreteSlider interface is created"_q);
				return;
			}
			Check(
				iface->role() == QAccessible::PageTabList,
				u"DiscreteSlider role is PageTabList"_q,
				u"role=%1"_q.arg(int(iface->role())));
			Check(
				iface->childCount() == 3,
				u"DiscreteSlider exposes one child per section"_q,
				u"count=%1"_q.arg(iface->childCount()));
			auto tab1 = iface->child(1);
			Check(
				tab1 && tab1->role() == QAccessible::PageTab
					&& tab1->text(QAccessible::Name) == u"Two"_q,
				u"slider section label becomes PageTab name"_q);
			auto selection = iface->selectionInterface();
			Check(
				selection != nullptr && tab1 != nullptr,
				u"tab list exposes selection interface"_q);
			if (selection && tab1) {
				Check(
					selection->select(tab1),
					u"tab selection accepts second tab"_q);
				Check(
					state->slider->activeSection() == 1,
					u"tab selection updates activeSection"_q,
					u"active=%1"_q.arg(state->slider->activeSection()));
				Check(
					iface->child(1)->state().selected,
					u"selected PageTab exposes selected state"_q);
			}
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: selection callback"_q,
		.until = [=] {
			return state->sliderActivations >= 1
				&& state->lastSliderSection == 1;
		},
		.then = [=] {
			Check(
				state->sliderActivations == 1
					&& state->lastSliderSection == 1,
				u"tab selection fires sectionActivated once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			if (state->slider) {
				Test::PressKey(state->slider.get(), Qt::Key_Right);
				Test::PressKey(state->slider.get(), Qt::Key_Return);
			}
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: keyboard activation"_q,
		.until = [=] {
			return state->sliderActivations >= 2
				&& state->lastSliderSection == 2;
		},
		.then = [=] {
			Check(
				state->slider && state->slider->activeSection() == 2,
				u"keyboard moves and activates third tab"_q);
			Check(
				state->sliderActivations == 2
					&& state->lastSliderSection == 2,
				u"keyboard activation propagates once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			if (state->sliderInterface) {
				auto tab0 = state->sliderInterface->child(0);
				if (tab0 && tab0->actionInterface()) {
					tab0->actionInterface()->doAction(
						QAccessibleActionInterface::pressAction());
				}
			}
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: AT press activation"_q,
		.until = [=] {
			return state->sliderActivations >= 3
				&& state->lastSliderSection == 0;
		},
		.then = [=] {
			Check(
				state->slider && state->slider->activeSection() == 0,
				u"AT press selects first tab"_q);
			Check(
				state->sliderActivations == 3
					&& state->lastSliderSection == 0,
				u"AT press activation propagates once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			Check(
				state->sliderInterface
					&& state->sliderInterface->child(0)
					&& state->sliderInterface->child(0)->state().selected,
				u"first tab is selected after AT press"_q);
			if (state->slider && state->sliderInterface) {
				state->slider->setLayoutDirection(Qt::RightToLeft);
				if (auto selection = state->sliderInterface->selectionInterface()) {
					if (auto tab2 = state->sliderInterface->child(2)) {
						selection->select(tab2);
					}
				}
			}
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: RTL selection"_q,
		.until = [=] {
			return state->sliderActivations >= 4
				&& state->lastSliderSection == 2;
		},
		.then = [=] {
			Check(
				state->slider && state->slider->activeSection() == 2,
				u"AT selection works in right-to-left layout"_q);
			Check(
				state->sliderActivations == 4
					&& state->lastSliderSection == 2,
				u"RTL selection activation fires once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			if (state->slider) {
				Test::PressKey(state->slider.get(), Qt::Key_Right);
				Test::PressKey(state->slider.get(), Qt::Key_Return);
			}
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: RTL keyboard and disabled"_q,
		.until = [=] {
			return state->sliderActivations >= 5
				&& state->lastSliderSection == 1;
		},
		.then = [=] {
			Check(
				state->slider && state->slider->activeSection() == 1,
				u"RTL Right arrow moves to previous tab"_q);
			Check(
				state->sliderActivations == 5
					&& state->lastSliderSection == 1,
				u"RTL keyboard activation fires once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			auto iface = state->sliderInterface;
			auto slider = state->slider.get();
			if (!iface || !slider) {
				return;
			}
			auto tab0 = iface->child(0);
			Check(
				tab0 && tab0->actionInterface() != nullptr,
				u"enabled tab advertises actions before disabling"_q);
			const auto activations = state->sliderActivations;
			slider->setEnabled(false);
			Check(
				iface->state().disabled,
				u"disabled slider root reports disabled"_q);
			Check(
				tab0 && tab0->state().disabled,
				u"disabled slider marks tabs disabled"_q);
			Check(
				tab0 && tab0->actionInterface() == nullptr,
				u"disabled slider hides tab actions"_q);
			Check(
				iface->focusChild() == nullptr,
				u"disabled slider has no accessible focus child"_q);
			auto selection = iface->selectionInterface();
			Check(
				!selection || !tab0 || !selection->select(tab0),
				u"disabled slider rejects tab selection"_q);
			Check(
				slider->activeSection() == 1
					&& state->sliderActivations == activations,
				u"rejected disabled selection changes nothing"_q);
			slider->setEnabled(true);
			Check(
				!iface->state().disabled
					&& tab0 && !tab0->state().disabled,
				u"re-enabled slider clears disabled state"_q);
			Check(
				tab0 && tab0->actionInterface() != nullptr,
				u"re-enabled tab advertises actions again"_q);
			slider->setLayoutDirection(Qt::LeftToRight);
			Test::PressKey(slider, Qt::Key_Home);
			Test::PressKey(slider, Qt::Key_Return);
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: Home navigation"_q,
		.until = [=] {
			return state->sliderActivations >= 6
				&& state->lastSliderSection == 0;
		},
		.then = [=] {
			Check(
				state->slider && state->slider->activeSection() == 0,
				u"Home activates the first tab"_q);
			Check(
				state->sliderActivations == 6
					&& state->lastSliderSection == 0,
				u"Home activation fires once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			auto iface = state->sliderInterface;
			if (iface) {
				auto selection = iface->selectionInterface();
				Check(
					selection
						&& selection->isSelected(iface->child(0))
						&& !selection->isSelected(iface->child(2)),
					u"selection interface reports the active tab"_q);
			}
			if (state->slider) {
				Test::PressKey(state->slider.get(), Qt::Key_End);
				Test::PressKey(state->slider.get(), Qt::Key_Space);
			}
		},
	});

	runner->add({
		.name = u"accessibility DiscreteSlider: End and Space navigation"_q,
		.until = [=] {
			return state->sliderActivations >= 7
				&& state->lastSliderSection == 2;
		},
		.then = [=] {
			Check(
				state->slider && state->slider->activeSection() == 2,
				u"End and Space activate the last tab"_q);
			Check(
				state->sliderActivations == 7
					&& state->lastSliderSection == 2,
				u"End/Space activation fires once"_q,
				u"activations=%1 last=%2"_q
					.arg(state->sliderActivations)
					.arg(state->lastSliderSection));
			Check(
				state->sliderInterface
					&& state->sliderInterface->child(2)
					&& state->sliderInterface->child(2)->state().selected,
				u"last tab reports selected after End/Space"_q);
		},
	});

	runner->add({
		.name = u"accessibility hardening: external provider uninstall is safe"_q,
		.run = [=] {
			state->externalWidget = std::make_unique<QWidget>();
			auto widget = state->externalWidget.get();
			widget->resize(200, 120);
			state->externalAdapter = new ExternalProvider(widget);
			widget->show();
			state->externalInterface = QAccessible::queryAccessibleInterface(
				widget);
			state->externalChild = state->externalInterface
				? state->externalInterface->child(0)
				: nullptr;
			if (auto action = state->externalChild
				? state->externalChild->actionInterface()
				: nullptr) {
				action->doAction(QAccessibleActionInterface::pressAction());
			}
			Ui::Accessibility::UninstallProvider(state->externalAdapter);
			state->externalReady = false;
			crl::on_main([=] {
				state->externalReady = true;
			});
		},
		.until = [=] {
			return state->externalReady;
		},
		.then = [=] {
			const auto adapter = state->externalAdapter;
			Check(
				state->externalInterface != nullptr,
				u"external provider interface was created"_q);
			Check(
				state->externalInterface
					&& !state->externalInterface->isValid()
					&& state->externalInterface->childCount() == 0,
				u"uninstalled provider interface becomes invalid"_q);
			Check(
				state->externalChild
					&& !state->externalChild->isValid()
					&& state->externalChild->role() == QAccessible::NoRole,
				u"cached virtual child is invalid after uninstall"_q);
			Check(
				adapter && adapter->activations == 0,
				u"queued action is dropped after provider uninstall"_q,
				u"activations=%1"_q.arg(adapter ? adapter->activations : -1));
			state->externalAdapter = nullptr;
			state->externalChild = nullptr;
			state->externalInterface = nullptr;
			state->externalWidget.reset();
		},
	});

	runner->add({
		.name = u"accessibility hardening: queued actions revalidate current state"_q,
		.run = [=] {
			state->mutableProvider = std::make_unique<MutableProviderWidget>();
			auto provider = state->mutableProvider.get();
			provider->add(10, u"Valid"_q);
			provider->add(11, u"Removed"_q);
			provider->add(12, u"Disabled"_q);
			provider->add(13, u"Action gone"_q);
			provider->show();
			state->mutableInterface = QAccessible::queryAccessibleInterface(
				provider);
			const auto queuePress = [&](quint64 id) {
				const auto index = provider->a11yIndexOfChild(id);
				const auto child = (state->mutableInterface && index >= 0)
					? state->mutableInterface->child(index)
					: nullptr;
				auto action = child ? child->actionInterface() : nullptr;
				if (action) {
					action->doAction(
						QAccessibleActionInterface::pressAction());
				}
			};
			queuePress(10);
			queuePress(11);
			queuePress(12);
			queuePress(13);
			provider->remove(11);
			provider->setDisabled(12, true);
			provider->clearActions(13);
			state->mutableReady = false;
			crl::on_main([=] {
				state->mutableReady = true;
			});
		},
		.until = [=] {
			return state->mutableReady;
		},
		.then = [=] {
			const auto provider = state->mutableProvider.get();
			Check(
				provider
					&& provider->activations == 1
					&& provider->lastActivated == 10,
				u"only the still-valid queued child action runs"_q,
				u"activations=%1 last=%2"_q
					.arg(provider ? provider->activations : -1)
					.arg(provider ? provider->lastActivated : 0));
			state->mutableInterface = nullptr;
			state->mutableProvider.reset();
		},
	});

	runner->add({
		.name = u"accessibility hardening: child revision revokes queued action"_q,
		.run = [=] {
			state->mutableProvider = std::make_unique<MutableProviderWidget>();
			auto provider = state->mutableProvider.get();
			provider->add(20, u"Old item"_q);
			provider->add(21, u"Stable item"_q);
			provider->show();
			state->mutableInterface = QAccessible::queryAccessibleInterface(
				provider);
			const auto queuePress = [&](quint64 id) {
				const auto index = provider->a11yIndexOfChild(id);
				const auto child = (state->mutableInterface && index >= 0)
					? state->mutableInterface->child(index)
					: nullptr;
				auto action = child ? child->actionInterface() : nullptr;
				if (action) {
					action->doAction(
						QAccessibleActionInterface::pressAction());
				}
			};
			queuePress(21);
			provider->replaceName(20, u"New item"_q);
			queuePress(20);
			state->mutableReady = false;
			crl::on_main([=] {
				state->mutableReady = true;
			});
		},
		.until = [=] {
			return state->mutableReady;
		},
		.then = [=] {
			const auto provider = state->mutableProvider.get();
			Check(
				provider
					&& provider->activations == 1
					&& provider->lastActivated == 20,
				u"revision rejects old queue but allows new action"_q,
				u"activations=%1 last=%2"_q
					.arg(provider ? provider->activations : -1)
					.arg(provider ? provider->lastActivated : 0));
			state->mutableInterface = nullptr;
			state->mutableProvider.reset();
		},
	});

	runner->add({
		.name = u"accessibility hardening: disabled widget drops queued action"_q,
		.run = [=] {
			state->mutableProvider = std::make_unique<MutableProviderWidget>();
			auto provider = state->mutableProvider.get();
			provider->add(30, u"Item"_q);
			provider->show();
			state->mutableInterface = QAccessible::queryAccessibleInterface(
				provider);
			const auto child = state->mutableInterface
				? state->mutableInterface->child(0)
				: nullptr;
			auto action = child ? child->actionInterface() : nullptr;
			if (action) {
				action->doAction(QAccessibleActionInterface::pressAction());
			}
			provider->setEnabled(false);
			state->mutableReady = false;
			crl::on_main([=] {
				state->mutableReady = true;
			});
		},
		.until = [=] {
			return state->mutableReady;
		},
		.then = [=] {
			const auto provider = state->mutableProvider.get();
			Check(
				provider && provider->activations == 0,
				u"disabling the root widget rejects the queued action"_q,
				u"activations=%1"_q.arg(provider ? provider->activations : -1));
			state->mutableInterface = nullptr;
			state->mutableProvider.reset();
		},
	});

	runner->add({
		.name = u"accessibility peer list: unpainted rows keep their names"_q,
		.run = [] {
			struct UnpaintedRow final : PeerListRow {
				UnpaintedRow() : PeerListRow(PeerListRowId(1)) {
				}
				QString generateName() override {
					return u"Alice"_q;
				}
			};
			auto row = UnpaintedRow();
			Check(
				row.accessibilityName() == u"Alice"_q,
				u"an uninitialized peer row falls back to its generated name"_q);
			struct EmptyNamedRow final : PeerListRow {
				EmptyNamedRow() : PeerListRow(PeerListRowId(2)) {
				}
				QString generateName() override {
					return QString();
				}
				QString generateShortName() override {
					return u"Fallback"_q;
				}
			};
			auto fallback = EmptyNamedRow();
			Check(
				fallback.accessibilityName() == u"Fallback"_q,
				u"empty generated name falls back to the short name"_q);
		},
		.until = [] { return true; },
	});
}

[[maybe_unused]] const auto kAccessibilityScenarioRegistered = [] {
	RegisterScenarioProvider([](not_null<Runner*> runner) {
		if (!qEnvironmentVariableIsSet("TDESKTOP_ACCESSIBILITY_SELF_TEST")) {
			return false;
		}
		AppendAccessibilitySelfTest(runner);
		return true;
	});
	return true;
}();

} // namespace Test

#endif // _DEBUG || TDESKTOP_RELEASE_TEST_HARNESS

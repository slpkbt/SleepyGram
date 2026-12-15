/*
This file is part of SleepyGram Desktop.

For license and copyright information please follow this link:
https://github.com/slpkbt/SleepyGram/blob/dev/LEGAL
*/
#include "ui/accessibility/accessibility.h"

#include "base/algorithm.h"
#include "lang/lang_keys.h"

#include <QAccessibleWidget>
#include <QWidget>

#include <algorithm>
#include <QWindow>
#include <crl/crl_on_main.h>

#include <unordered_map>

namespace Ui::Accessibility {
namespace {

std::unordered_map<QWidget*, Provider*> &InstalledProviders() {
	static auto result = std::unordered_map<QWidget*, Provider*>();
	return result;
}

Provider *FindProvider(QObject *object) {
	if (!object) {
		return nullptr;
	}
	if (auto provider = dynamic_cast<Provider*>(object)) {
		return provider;
	}
	if (!object->isWidgetType()) {
		return nullptr;
	}
	auto &providers = InstalledProviders();
	const auto i = providers.find(static_cast<QWidget*>(object));
	return (i != providers.cend()) ? i->second : nullptr;
}

std::vector<QAccessible::Id> &Retired() {
	static auto result = std::vector<QAccessible::Id>();
	return result;
}

// UIA may keep a raw interface pointer across one call; deleting registered
// child interfaces inline can invalidate it mid-call, so retire on next turn.
void Retire(QAccessible::Id id) {
	if (!id) {
		return;
	}
	auto &list = Retired();
	const auto schedule = list.empty();
	list.push_back(id);
	if (schedule) {
		crl::on_main([] {
			for (const auto id : base::take(Retired())) {
				QAccessible::deleteAccessibleInterface(id);
			}
		});
	}
}

// AT callbacks can arrive re-entrantly while Qt pumps platform messages;
// dispatch after returning so handlers never run inside a UIA query.
void DispatchAction(
	QPointer<QWidget> widget,
	Provider *provider,
	quint64 id,
	const QString &action) {
	crl::on_main([widget, provider, id, action] {
		if (!widget || !provider) {
			return;
		}
		provider->a11yDoAction(id, action);
	});
}

} // namespace

QString Provider::a11yName() const {
	return {};
}

QString Provider::a11yDescription() const {
	return {};
}

QString Provider::a11yValue() const {
	return {};
}

QAccessible::State Provider::a11yState() const {
	return {};
}

int Provider::a11yIndexOfChild(quint64 id) const {
	const auto count = a11yChildCount();
	for (auto i = 0; i != count; ++i) {
		if (a11yChild(i).id == id) {
			return i;
		}
	}
	return -1;
}

QStringList Provider::a11yActions(quint64 id) const {
	return {};
}

void Provider::a11yDoAction(quint64 id, const QString &action) {
}

quint64 Provider::a11yFocusedChild() const {
	return 0;
}

bool Provider::a11ySelectionList() const {
	return false;
}

std::vector<quint64> Provider::a11ySelectedChildren() const {
	return {};
}

bool Provider::a11ySelectChild(quint64 id, bool selected) {
	return false;
}

// Own the full accessible interface instead of lib_ui's minimal bridge:
// arbitrary QAccessible states, per-child events, validated actions and
// direct child identity lookup live here.
class VirtualWidget;

class VirtualChild final
	: public QAccessibleInterface
	, public QAccessibleActionInterface {
public:
	VirtualChild(
		QWidget *widget,
		Provider *provider,
		quint64 id);

	[[nodiscard]] QWidget *rootWidget() const {
		return _widget.data();
	}
	[[nodiscard]] quint64 id() const {
		return _id;
	}

	bool isValid() const override;
	QObject *object() const override;
	QWindow *window() const override;

	QAccessible::Role role() const override;
	QAccessible::State state() const override;

	QString text(QAccessible::Text t) const override;
	void setText(QAccessible::Text t, const QString &text) override;
	QRect rect() const override;

	int childCount() const override;
	QAccessibleInterface *child(int index) const override;
	int indexOfChild(const QAccessibleInterface *child) const override;
	QAccessibleInterface *childAt(int x, int y) const override;
	QAccessibleInterface *parent() const override;

	void *interface_cast(QAccessible::InterfaceType type) override;

	QStringList actionNames() const override;
	void doAction(const QString &actionName) override;
	QStringList keyBindingsForAction(
		const QString &actionName) const override;

private:
	[[nodiscard]] int currentIndex() const;
	[[nodiscard]] bool resolve(Child &child) const;

	QPointer<QWidget> _widget;
	Provider *_provider = nullptr;
	quint64 _id = 0;

};

class VirtualWidget final
	: public QAccessibleWidget
	, public QAccessibleSelectionInterface {
public:
	VirtualWidget(QWidget *widget, Provider *provider);
	~VirtualWidget() override;

	bool isValid() const override;

	QAccessible::Role role() const override;
	QAccessible::State state() const override;

	QString text(QAccessible::Text t) const override;
	void setText(QAccessible::Text t, const QString &text) override;

	int childCount() const override;
	QAccessibleInterface *child(int index) const override;
	int indexOfChild(const QAccessibleInterface *child) const override;
	QAccessibleInterface *childAt(int x, int y) const override;
	QAccessibleInterface *focusChild() const override;
	QAccessibleInterface *parent() const override;

	void *interface_cast(QAccessible::InterfaceType type) override;

	QStringList actionNames() const override;
	void doAction(const QString &actionName) override;
	QStringList keyBindingsForAction(
		const QString &actionName) const override;

	int selectedItemCount() const override;
	QList<QAccessibleInterface*> selectedItems() const override;
	bool isSelected(QAccessibleInterface *childItem) const override;
	bool select(QAccessibleInterface *childItem) override;
	bool unselect(QAccessibleInterface *childItem) override;
	bool selectAll() override;
	bool clear() override;

	[[nodiscard]] QAccessibleInterface *childById(quint64 id) const;
	[[nodiscard]] Provider *provider() const;

private:
	[[nodiscard]] QWidget *rootWidget() const;
	[[nodiscard]] QAccessibleInterface *childFromData(
		const Child &data) const;

	QPointer<QWidget> _widget;
	Provider *_provider = nullptr;
	mutable std::unordered_map<quint64, QAccessible::Id> _children;

};

VirtualChild::VirtualChild(
	QWidget *widget,
	Provider *provider,
	quint64 id)
: _widget(widget)
, _provider(provider)
, _id(id) {
}

// Resolve the stable child id against current provider content on every use;
// a cached index could silently describe another item after a reorder.
int VirtualChild::currentIndex() const {
	const auto widget = _widget.data();
	if (!widget || !_provider) {
		return -1;
	}
	return _provider->a11yIndexOfChild(_id);
}

bool VirtualChild::resolve(Child &child) const {
	const auto widget = _widget.data();
	const auto index = currentIndex();
	if (!widget || !_provider || index < 0) {
		return false;
	}
	child = _provider->a11yChild(index);
	return true;
}

bool VirtualChild::isValid() const {
	const auto widget = _widget.data();
	if (!widget || !_provider || !widget->isVisible()) {
		return false;
	}
	const auto count = _provider->a11yChildCount();
	const auto index = currentIndex();
	return index >= 0 && index < count;
}

QObject *VirtualChild::object() const {
	return nullptr;
}

QWindow *VirtualChild::window() const {
	const auto widget = _widget.data();
	const auto top = widget ? widget->window() : nullptr;
	return top ? top->windowHandle() : nullptr;
}

QAccessible::Role VirtualChild::role() const {
	auto child = Child();
	if (!resolve(child)) {
		return QAccessible::NoRole;
	}
	return child.role;
}

// Geometry drives invisible/offscreen flags so clipped painted cells are not
// reported as visible items by the platform bridge.
QAccessible::State VirtualChild::state() const {
	auto state = QAccessible::State();
	auto child = Child();
	const auto widget = _widget.data();
	if (!widget || !resolve(child)) {
		state.invisible = true;
		return state;
	}
	state = child.state;
	if (!widget->isEnabled()) {
		state.disabled = true;
	}
	if (!widget->isVisible() || child.rect.isEmpty()) {
		state.invisible = true;
	} else if (!child.rect.intersects(widget->rect())) {
		state.offscreen = true;
	}
	return state;
}

QString VirtualChild::text(QAccessible::Text t) const {
	auto child = Child();
	if (!resolve(child)) {
		return {};
	}
	switch (t) {
	case QAccessible::Name:
		return child.name;
	case QAccessible::Description:
		return child.description;
	case QAccessible::Value:
		return child.value;
	default:
		return {};
	}
}

void VirtualChild::setText(QAccessible::Text t, const QString &text) {
}

QRect VirtualChild::rect() const {
	auto child = Child();
	const auto widget = _widget.data();
	if (!widget || !resolve(child) || child.rect.isEmpty()) {
		return {};
	}
	return QRect(widget->mapToGlobal(child.rect.topLeft()), child.rect.size());
}

int VirtualChild::childCount() const {
	return 0;
}

QAccessibleInterface *VirtualChild::child(int index) const {
	return nullptr;
}

int VirtualChild::indexOfChild(const QAccessibleInterface *child) const {
	return -1;
}

QAccessibleInterface *VirtualChild::childAt(int x, int y) const {
	return nullptr;
}

QAccessibleInterface *VirtualChild::parent() const {
	const auto widget = _widget.data();
	return widget ? QAccessible::queryAccessibleInterface(widget) : nullptr;
}

void *VirtualChild::interface_cast(QAccessible::InterfaceType type) {
	if (type == QAccessible::ActionInterface && !actionNames().isEmpty()) {
		return static_cast<QAccessibleActionInterface*>(this);
	}
	return nullptr;
}

QStringList VirtualChild::actionNames() const {
	auto child = Child();
	const auto widget = _widget.data();
	if (!widget
		|| !widget->isEnabled()
		|| !resolve(child)
		|| child.state.disabled) {
		return {};
	}
	return child.actions;
}

void VirtualChild::doAction(const QString &actionName) {
	auto child = Child();
	const auto widget = _widget.data();
	if (!widget
		|| !widget->isEnabled()
		|| !resolve(child)
		|| child.state.disabled
		|| !child.actions.contains(actionName)) {
		return;
	}
	DispatchAction(_widget, _provider, _id, actionName);
}

QStringList VirtualChild::keyBindingsForAction(const QString &actionName) const {
	return {};
}

VirtualWidget::VirtualWidget(QWidget *widget, Provider *provider)
: QAccessibleWidget(widget, provider->a11yRole())
, _widget(widget)
, _provider(provider) {
}

QWidget *VirtualWidget::rootWidget() const {
	return _widget.data();
}

Provider *VirtualWidget::provider() const {
	return _provider;
}

bool VirtualWidget::isValid() const {
	return _widget && _provider && QAccessibleWidget::isValid();
}

QAccessible::Role VirtualWidget::role() const {
	const auto widget = _widget.data();
	return (widget && _provider)
		? _provider->a11yRole()
		: QAccessible::NoRole;
}

QAccessible::State VirtualWidget::state() const {
	const auto widget = _widget.data();
	if (!widget || !_provider) {
		return {};
	}
	auto state = _provider->a11yState();
	if (!widget->isEnabled()) {
		state.disabled = true;
	}
	if (!widget->isVisible()) {
		state.invisible = true;
	}
	if (widget->hasFocus() && !_provider->a11yFocusedChild()) {
		state.focused = true;
	}
	return state;
}

QString VirtualWidget::text(QAccessible::Text t) const {
	const auto widget = _widget.data();
	if (!widget || !_provider) {
		return {};
	}
	switch (t) {
	case QAccessible::Name: {
		const auto name = _provider->a11yName();
		return name.isEmpty() ? widget->accessibleName() : name;
	} case QAccessible::Description: {
		const auto description = _provider->a11yDescription();
		return description.isEmpty()
			? widget->accessibleDescription()
			: description;
	} case QAccessible::Value:
		return _provider->a11yValue();
	default:
		return {};
	}
}

void VirtualWidget::setText(QAccessible::Text t, const QString &text) {
}

int VirtualWidget::childCount() const {
	return (_widget && _provider)
		? std::max(0, _provider->a11yChildCount())
		: 0;
}

QAccessibleInterface *VirtualWidget::childFromData(
		const Child &data) const {
	if (data.widget) {
		return QAccessible::queryAccessibleInterface(data.widget);
	}
	if (!data.id || !_widget || !_provider) {
		return nullptr;
	}
	const auto i = _children.find(data.id);
	if (i != end(_children)) {
		return QAccessible::accessibleInterface(i->second);
	}
	auto child = new VirtualChild(_widget, _provider, data.id);
	const auto registered = QAccessible::registerAccessibleInterface(child);
	if (!registered) {
		delete child;
		return nullptr;
	}
	_children.emplace(data.id, registered);
	return child;
}

// Virtual children are cached per stable id; real QWidget children are
// delegated to Qt so standard controls keep their native accessible interface.
QAccessibleInterface *VirtualWidget::childById(quint64 id) const {
	if (!_widget || !_provider || !id) {
		return nullptr;
	}
	const auto i = _children.find(id);
	if (i != end(_children)) {
		return QAccessible::accessibleInterface(i->second);
	}
	// Resolve one id directly; walking every sibling here made UIA child
	// enumeration quadratic and froze large painted grids.
	const auto index = _provider->a11yIndexOfChild(id);
	if (index < 0 || index >= _provider->a11yChildCount()) {
		return nullptr;
	}
	const auto data = _provider->a11yChild(index);
	if (data.id != id) {
		return nullptr;
	}
	return childFromData(data);
}

QAccessibleInterface *VirtualWidget::child(int index) const {
	if (!_widget || !_provider) {
		return nullptr;
	}
	const auto count = _provider->a11yChildCount();
	if (index < 0 || index >= count) {
		return nullptr;
	}
	return childFromData(_provider->a11yChild(index));
}

int VirtualWidget::indexOfChild(const QAccessibleInterface *child) const {
	if (!_widget || !_provider || !child) {
		return -1;
	}
	if (const auto item = dynamic_cast<const VirtualChild*>(child)) {
		if (item->rootWidget() != _widget.data()) {
			return -1;
		}
		const auto index = _provider->a11yIndexOfChild(item->id());
		return (index >= 0 && index < childCount()) ? index : -1;
	}
	const auto count = _provider->a11yChildCount();
	for (auto index = 0; index != count; ++index) {
		const auto data = _provider->a11yChild(index);
		if (data.widget
			&& QAccessible::queryAccessibleInterface(data.widget) == child) {
			return index;
		}
	}
	return -1;
}

QAccessibleInterface *VirtualWidget::childAt(int x, int y) const {
	const auto count = childCount();
	const auto widget = _widget.data();
	if (!widget || !_provider) {
		return nullptr;
	}
	const auto origin = widget->mapToGlobal(QPoint(0, 0));
	const auto point = origin + QPoint(x, y);
	for (auto i = 0; i != count; ++i) {
		const auto data = _provider->a11yChild(i);
		if (data.widget) {
			if (auto child = QAccessible::queryAccessibleInterface(data.widget);
				child && child->rect().contains(point)) {
				return child;
			}
		} else if (data.rect.contains(QPoint(x, y))) {
			return childFromData(data);
		}
	}
	return nullptr;
}

QAccessibleInterface *VirtualWidget::focusChild() const {
	const auto widget = _widget.data();
	if (!widget || !_provider || !widget->isVisible() || !widget->isEnabled()) {
		return nullptr;
	}
	const auto focused = _provider->a11yFocusedChild();
	if (!focused) {
		return nullptr;
	}
	// Focus is reported explicitly by the provider; scanning all painted
	// children here could cost O(n) per focus event and trigger UIA timeouts.
	const auto index = _provider->a11yIndexOfChild(focused);
	if (index < 0 || index >= _provider->a11yChildCount()) {
		return nullptr;
	}
	const auto data = _provider->a11yChild(index);
	return (data.id == focused) ? childFromData(data) : nullptr;
}

QAccessibleInterface *VirtualWidget::parent() const {
	return QAccessibleWidget::parent();
}

void *VirtualWidget::interface_cast(QAccessible::InterfaceType type) {
	if (type == QAccessible::SelectionInterface
		&& _widget
		&& _provider
		&& _provider->a11ySelectionList()) {
		return static_cast<QAccessibleSelectionInterface*>(this);
	}
	return QAccessibleWidget::interface_cast(type);
}

QStringList VirtualWidget::actionNames() const {
	const auto widget = _widget.data();
	return (widget && widget->isEnabled() && _provider)
		? _provider->a11yActions(0)
		: QStringList();
}

void VirtualWidget::doAction(const QString &actionName) {
	const auto widget = _widget.data();
	if (!widget || !widget->isEnabled() || !_provider) {
		return;
	}
	const auto actions = _provider->a11yActions(0);
	if (!actions.contains(actionName)) {
		return;
	}
	DispatchAction(_widget, _provider, 0, actionName);
}

QStringList VirtualWidget::keyBindingsForAction(
		const QString &actionName) const {
	return {};
}

int VirtualWidget::selectedItemCount() const {
	const auto widget = _widget.data();
	return (widget && _provider)
		? int(_provider->a11ySelectedChildren().size())
		: 0;
}

QList<QAccessibleInterface*> VirtualWidget::selectedItems() const {
	auto result = QList<QAccessibleInterface*>();
	const auto widget = _widget.data();
	if (!widget || !_provider) {
		return result;
	}
	for (const auto id : _provider->a11ySelectedChildren()) {
		if (auto item = childById(id)) {
			result.push_back(item);
		}
	}
	return result;
}

bool VirtualWidget::isSelected(QAccessibleInterface *childItem) const {
	const auto item = dynamic_cast<const VirtualChild*>(childItem);
	if (!item || !_widget || item->rootWidget() != _widget.data() || !_provider) {
		return false;
	}
	const auto index = _provider->a11yIndexOfChild(item->id());
	if (index < 0) {
		return false;
	}
	return _provider->a11yChild(index).state.selected;
}

bool VirtualWidget::select(QAccessibleInterface *childItem) {
	const auto item = dynamic_cast<const VirtualChild*>(childItem);
	if (!item
		|| !_widget
		|| !_widget->isEnabled()
		|| item->rootWidget() != _widget.data()
		|| !_provider) {
		return false;
	}
	const auto index = _provider->a11yIndexOfChild(item->id());
	if (index < 0) {
		return false;
	}
	return _provider->a11ySelectChild(item->id(), true);
}

bool VirtualWidget::unselect(QAccessibleInterface *childItem) {
	const auto item = dynamic_cast<const VirtualChild*>(childItem);
	if (!item
		|| !_widget
		|| !_widget->isEnabled()
		|| item->rootWidget() != _widget.data()
		|| !_provider) {
		return false;
	}
	const auto index = _provider->a11yIndexOfChild(item->id());
	if (index < 0) {
		return false;
	}
	return _provider->a11ySelectChild(item->id(), false);
}

bool VirtualWidget::selectAll() {
	return false;
}

bool VirtualWidget::clear() {
	return false;
}

VirtualWidget::~VirtualWidget() {
	for (const auto &[id, accessibleId] : _children) {
		Retire(accessibleId);
	}
}

QAccessibleInterface *Factory(const QString &className, QObject *object) {
	if (!object || !object->isWidgetType()) {
		return nullptr;
	}
	auto provider = FindProvider(object);
	if (!provider) {
		return nullptr;
	}
	return new VirtualWidget(static_cast<QWidget*>(object), provider);
}

// Qt calls the most recently installed factory first. Init() runs right after
// Ui::Accessible::Init(), so Provider widgets win and all others fall back.
void Init() {
	static auto installed = false;
	if (!installed) {
		installed = true;
		QAccessible::installFactory(Factory);
	}
}

void InstallProvider(QWidget *widget, Provider *provider) {
	if (widget && provider) {
		InstalledProviders()[widget] = provider;
	}
}

void UninstallProvider(Provider *provider) {
	if (!provider) {
		return;
	}
	auto &providers = InstalledProviders();
	for (auto i = providers.begin(); i != providers.end();) {
		if (i->second == provider) {
			i = providers.erase(i);
		} else {
			++i;
		}
	}
}

void Announce(QWidget *widget, const QString &text, [[maybe_unused]] bool assertive) {
	if (!widget || text.isEmpty() || !QAccessible::isActive()) {
		return;
	}
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0) || defined(QT_ACCESSIBLE_ANNOUNCEMENT_EVENT)
	auto event = QAccessibleAnnouncementEvent(widget, text);
	if (assertive) {
		event.setPoliteness(QAccessible::AnnouncementPoliteness::Assertive);
	}
	QAccessible::updateAccessibility(&event);
#endif
}

QString Position(int index, int count) {
	return tr::lng_sr_position(
		tr::now,
		lt_index,
		QString::number(index),
		lt_total,
		QString::number(count));
}

namespace {

QAccessibleInterface *RootInterface(QWidget *widget) {
	return widget ? QAccessible::queryAccessibleInterface(widget) : nullptr;
}

// Root + setChild(index) matches lib_ui and carries a real QObject on the event.
bool ResolveChildEvent(
		QWidget *widget,
		quint64 childId,
		int &childIndex) {
	childIndex = -1;
	auto root = RootInterface(widget);
	if (!root) {
		return false;
	}
	if (!childId) {
		return true;
	}
	const auto virtualWidget = dynamic_cast<VirtualWidget*>(root);
	if (!virtualWidget) {
		return false;
	}
	auto provider = virtualWidget->provider();
	if (!provider) {
		return false;
	}
	const auto count = provider->a11yChildCount();
	const auto index = provider->a11yIndexOfChild(childId);
	if (index < 0 || index >= count) {
		return false;
	}
	if (provider->a11yChild(index).id != childId) {
		return false;
	}
	childIndex = index;
	return true;
}

void SendChildEvent(
		QWidget *widget,
		int childIndex,
		QAccessibleEvent &event) {
	if (childIndex >= 0) {
		event.setChild(childIndex);
	}
	QAccessible::updateAccessibility(&event);
}

} // namespace

void NameChanged(QWidget *widget, quint64 childId) {
	auto child = -1;
	if (!ResolveChildEvent(widget, childId, child)) {
		return;
	}
	auto event = QAccessibleEvent(widget, QAccessible::NameChanged);
	SendChildEvent(widget, child, event);
}

void DescriptionChanged(QWidget *widget, quint64 childId) {
	auto child = -1;
	if (!ResolveChildEvent(widget, childId, child)) {
		return;
	}
	auto event = QAccessibleEvent(widget, QAccessible::DescriptionChanged);
	SendChildEvent(widget, child, event);
}

void ValueChanged(QWidget *widget, quint64 childId) {
	auto child = -1;
	if (!ResolveChildEvent(widget, childId, child)) {
		return;
	}
	auto event = QAccessibleValueChangeEvent(widget, QVariant());
	SendChildEvent(widget, child, event);
}

void StateChanged(QWidget *widget, quint64 childId) {
	auto child = -1;
	if (!ResolveChildEvent(widget, childId, child)) {
		return;
	}
	const auto root = RootInterface(widget);
	const auto target = (child >= 0) ? root->child(child) : root;
	if (!target) {
		return;
	}
	auto event = QAccessibleStateChangeEvent(widget, target->state());
	SendChildEvent(widget, child, event);
}

void SelectionChanged(QWidget *widget, quint64 childId) {
	auto child = -1;
	if (!ResolveChildEvent(widget, childId, child)) {
		return;
	}
	const auto root = RootInterface(widget);
	const auto target = (child >= 0) ? root->child(child) : root;
	if (!target) {
		return;
	}
	auto event = QAccessibleEvent(
		widget,
		target->state().selected
			? QAccessible::SelectionAdd
			: QAccessible::SelectionRemove);
	SendChildEvent(widget, child, event);
}

void FocusChanged(QWidget *widget, quint64 childId) {
	auto child = -1;
	if (!ResolveChildEvent(widget, childId, child)) {
		return;
	}
	auto event = QAccessibleEvent(widget, QAccessible::Focus);
	SendChildEvent(widget, child, event);
}

void StructureChanged(QWidget *widget) {
	if (!RootInterface(widget)) {
		return;
	}
	auto event = QAccessibleEvent(widget, QAccessible::ObjectReorder);
	QAccessible::updateAccessibility(&event);
}

} // namespace Ui::Accessibility

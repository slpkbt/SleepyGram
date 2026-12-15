/*
This file is part of SleepyGram Desktop.

For license and copyright information please follow this link:
https://github.com/slpkbt/SleepyGram/blob/dev/LEGAL
*/
#pragma once

#include <QtCore/QPointer>
#include <QtCore/QRect>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtGui/QAccessible>

#include <vector>

class QWidget;

namespace Ui::Accessibility {

struct Child {
	// A non-null widget exposes that real QWidget child instead of a virtual one.
	QWidget *widget = nullptr;
	quint64 id = 0;
	QAccessible::Role role = QAccessible::StaticText;
	QString name;
	QString description;
	QString value;
	QAccessible::State state;
	QRect rect;
	QStringList actions;
};

// A widget can derive from Provider to opt into the client-side accessible tree.
// Child ids must stay stable while the child keeps describing the same item.
class Provider {
public:
	virtual ~Provider() = default;

	[[nodiscard]] virtual QAccessible::Role a11yRole() const = 0;
	[[nodiscard]] virtual QString a11yName() const;
	[[nodiscard]] virtual QString a11yDescription() const;
	[[nodiscard]] virtual QString a11yValue() const;
	[[nodiscard]] virtual QAccessible::State a11yState() const;

	[[nodiscard]] virtual int a11yChildCount() const = 0;
	[[nodiscard]] virtual Child a11yChild(int index) const = 0;
	[[nodiscard]] virtual int a11yIndexOfChild(quint64 id) const;
	[[nodiscard]] virtual QStringList a11yActions(quint64 id) const;
	virtual void a11yDoAction(quint64 id, const QString &action);
	[[nodiscard]] virtual quint64 a11yFocusedChild() const;

	[[nodiscard]] virtual bool a11ySelectionList() const;
	[[nodiscard]] virtual std::vector<quint64> a11ySelectedChildren()
		const;
	virtual bool a11ySelectChild(quint64 id, bool selected);

	// Changes when the same child id may now describe a different item.
	[[nodiscard]] virtual quint64 a11yRevision() const;
};

void Init();
void InstallProvider(QWidget *widget, Provider *provider);
void UninstallProvider(Provider *provider);
void Announce(QWidget *widget, const QString &text, bool assertive = false);
[[nodiscard]] QString Position(int index, int count);

void NameChanged(QWidget *widget, quint64 childId = 0);
void DescriptionChanged(QWidget *widget, quint64 childId = 0);
void ValueChanged(QWidget *widget, quint64 childId = 0);
void StateChanged(QWidget *widget, quint64 childId = 0);
void SelectionChanged(QWidget *widget, quint64 childId = 0);
void FocusChanged(QWidget *widget, quint64 childId = 0);
void StructureChanged(QWidget *widget);

} // namespace Ui::Accessibility

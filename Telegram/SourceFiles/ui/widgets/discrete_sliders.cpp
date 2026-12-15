/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "ui/widgets/discrete_sliders.h"

#include "ui/effects/ripple_animation.h"
#include "styles/style_widgets.h"

namespace Ui {

DiscreteSlider::DiscreteSlider(QWidget *parent, bool snapToLabel)
: RpWidget(parent)
, _snapToLabel(snapToLabel) {
	setCursor(style::cur_pointer);
	setFocusPolicy(Qt::StrongFocus);
}

DiscreteSlider::~DiscreteSlider() = default;

void DiscreteSlider::setActiveSection(int index) {
	_activeIndex = index;
	activateCallback();
	setSelectedSection(index);
	if (index >= 0 && index < sectionsCount()) {
		const auto id = quint64(index + 1);
		Ui::Accessibility::StateChanged(this, id);
		Ui::Accessibility::SelectionChanged(this, id);
	}
}

void DiscreteSlider::activateCallback() {
	if (_timerId >= 0) {
		killTimer(_timerId);
		_timerId = -1;
	}
	auto ms = crl::now();
	if (ms >= _callbackAfterMs) {
		_sectionActivated.fire_copy(_activeIndex);
	} else {
		_timerId = startTimer(_callbackAfterMs - ms, Qt::PreciseTimer);
	}
}

void DiscreteSlider::timerEvent(QTimerEvent *e) {
	activateCallback();
}

void DiscreteSlider::setActiveSectionFast(int index) {
	setActiveSection(index);
	finishAnimating();
}

void DiscreteSlider::finishAnimating() {
	_a_left.stop();
	_a_width.stop();
	update();
	_callbackAfterMs = 0;
	if (_timerId >= 0) {
		activateCallback();
	}
}

void DiscreteSlider::selectSection(int index) {
	if (index < 0 || index >= _sections.size()) {
		for (auto &other : _sections) {
			if (other.ripple) {
				other.ripple->lastStop();
			}
		}
		return;
	}
	const auto &section = _sections[index];
	if (section.ripple && !section.ripple->empty()) {
		return;
	}
	for (auto &other : _sections) {
		if (other.ripple) {
			other.ripple->lastStop();
		}
	}
	startRipple(index);
}

int DiscreteSlider::sectionsCount() const {
	return int(_sections.size());
}

int DiscreteSlider::lookupSectionLeft(int index) const {
	Expects(index >= 0 && index < _sections.size());

	return _sections[index].left;
}

void DiscreteSlider::setSelectOnPress(bool selectOnPress) {
	_selectOnPress = selectOnPress;
}

bool DiscreteSlider::paused() const {
	return _paused && _paused();
}

std::vector<DiscreteSlider::Section> &DiscreteSlider::sectionsRef() {
	return _sections;
}

void DiscreteSlider::addSection(const QString &label) {
	_sections.push_back(Section(label, getLabelStyle()));
	resizeToWidth(width());
	Ui::Accessibility::StructureChanged(this);
}

void DiscreteSlider::addSection(
		const TextWithEntities &label,
		Text::MarkedContext context) {
	context.repaint = [this] { update(); };
	_sections.push_back(Section(label, getLabelStyle(), context));
	resizeToWidth(width());
	Ui::Accessibility::StructureChanged(this);
}

void DiscreteSlider::setSections(const std::vector<QString> &labels) {
	Assert(!labels.empty());

	_sections.clear();
	for (const auto &label : labels) {
		_sections.push_back(Section(label, getLabelStyle()));
	}
	refresh();
}

void DiscreteSlider::setSections(
		const std::vector<TextWithEntities> &labels,
		Text::MarkedContext context,
		Fn<bool()> paused) {
	Assert(!labels.empty());

	context.repaint = [this] { update(); };

	_sections.clear();
	for (const auto &label : labels) {
		_sections.push_back(Section(label, getLabelStyle(), context));
	}
	_paused = std::move(paused);
	refresh();
}

void DiscreteSlider::refresh() {
	stopAnimation();
	if (_activeIndex >= _sections.size()) {
		_activeIndex = 0;
	}
	if (_selected >= _sections.size()) {
		_selected = 0;
	}
	resizeToWidth(width());
	update();
	Ui::Accessibility::StructureChanged(this);
}

DiscreteSlider::Range DiscreteSlider::getFinalActiveRange() const {
	const auto raw = (_sections.empty() || _selected < 0)
		? nullptr
		: &_sections[_selected];
	if (!raw) {
		return { 0, 0 };
	}
	const auto width = _snapToLabel
		? std::min(raw->width, raw->contentWidth)
		: raw->width;
	return { raw->left + ((raw->width - width) / 2), width };
}

DiscreteSlider::Range DiscreteSlider::getCurrentActiveRange() const {
	const auto to = getFinalActiveRange();
	return {
		int(base::SafeRound(_a_left.value(to.left))),
		int(base::SafeRound(_a_width.value(to.width))),
	};
}

void DiscreteSlider::enumerateSections(Fn<bool(Section&)> callback) {
	for (auto &section : _sections) {
		if (!callback(section)) {
			return;
		}
	}
}

void DiscreteSlider::enumerateSections(
		Fn<bool(const Section&)> callback) const {
	for (const auto &section : _sections) {
		if (!callback(section)) {
			return;
		}
	}
}

// Sections behave as tabs: each label is a PageTab, selection follows
// activeSection(), and keyboard/AT activation goes through the same
// setSelectedSection()/setActiveSection() path as a mouse release.
QAccessible::Role DiscreteSlider::a11yRole() const {
	return QAccessible::PageTabList;
}

QString DiscreteSlider::a11yName() const {
	return {};
}

QAccessible::State DiscreteSlider::a11yState() const {
	auto state = QAccessible::State();
	state.focusable = true;
	state.focused = hasFocus();
	return state;
}

int DiscreteSlider::a11yChildCount() const {
	return sectionsCount();
}

Ui::Accessibility::Child DiscreteSlider::a11yChild(int index) const {
	if (index < 0 || index >= sectionsCount()) {
		return {};
	}
	const auto &section = _sections[index];
	auto result = Ui::Accessibility::Child();
	result.id = quint64(index + 1);
	result.role = QAccessible::PageTab;
	result.name = section.label.toString();
	result.rect = QRect(section.left, 0, section.width, height());
	result.actions = {
		QAccessibleActionInterface::pressAction(),
		QAccessibleActionInterface::setFocusAction(),
	};
	result.state.focusable = true;
	result.state.selectable = true;
	result.state.selected = (index == _activeIndex);
	result.state.focused = hasFocus() && (index == _selected);
	return result;
}

int DiscreteSlider::a11yIndexOfChild(quint64 id) const {
	if (!id) {
		return -1;
	}
	const auto index = int(id) - 1;
	return (index >= 0 && index < sectionsCount()) ? index : -1;
}

QStringList DiscreteSlider::a11yActions(quint64 id) const {
	if (!id || a11yIndexOfChild(id) < 0) {
		return {};
	}
	return {
		QAccessibleActionInterface::pressAction(),
		QAccessibleActionInterface::setFocusAction(),
	};
}

void DiscreteSlider::a11yDoAction(quint64 id, const QString &action) {
	const auto index = a11yIndexOfChild(id);
	if (index < 0) {
		return;
	}
	if (action == QAccessibleActionInterface::setFocusAction()) {
		setSelectedSection(index);
		if (!hasFocus()) {
			setFocus(Qt::OtherFocusReason);
		}
		update();
		Ui::Accessibility::FocusChanged(this, id);
		Ui::Accessibility::StateChanged(this, id);
	} else if (action == QAccessibleActionInterface::pressAction()) {
		setSelectedSection(index);
		setActiveSection(index);
		update();
		Ui::Accessibility::FocusChanged(this, id);
		Ui::Accessibility::StateChanged(this, id);
	}
}

quint64 DiscreteSlider::a11yFocusedChild() const {
	if (!hasFocus()) {
		return 0;
	}
	auto index = _selected;
	if (index < 0 || index >= sectionsCount()) {
		index = _activeIndex;
	}
	return (index >= 0 && index < sectionsCount()) ? quint64(index + 1) : 0;
}

bool DiscreteSlider::a11ySelectionList() const {
	return true;
}

std::vector<quint64> DiscreteSlider::a11ySelectedChildren() const {
	if (_activeIndex < 0 || _activeIndex >= sectionsCount()) {
		return {};
	}
	return { quint64(_activeIndex + 1) };
}

bool DiscreteSlider::a11ySelectChild(quint64 id, bool selected) {
	if (!selected) {
		return false;
	}
	const auto index = a11yIndexOfChild(id);
	if (index < 0) {
		return false;
	}
	setSelectedSection(index);
	setActiveSection(index);
	if (!hasFocus()) {
		setFocus(Qt::OtherFocusReason);
	}
	update();
	Ui::Accessibility::StateChanged(this, id);
	return true;
}

void DiscreteSlider::keyPressEvent(QKeyEvent *e) {
	const auto count = sectionsCount();
	if (!count) {
		RpWidget::keyPressEvent(e);
		return;
	}
	auto target = (_selected >= 0 && _selected < count) ? _selected : _activeIndex;
	target = std::clamp(target, 0, count - 1);
	const auto rtl = (layoutDirection() == Qt::RightToLeft);
	switch (e->key()) {
	case Qt::Key_Left:
	case Qt::Key_Up:
		target = std::clamp(target + (rtl ? 1 : -1), 0, count - 1);
		break;
	case Qt::Key_Right:
	case Qt::Key_Down:
		target = std::clamp(target + (rtl ? -1 : 1), 0, count - 1);
		break;
	case Qt::Key_Home:
		target = 0;
		break;
	case Qt::Key_End:
		target = count - 1;
		break;
	case Qt::Key_Return:
	case Qt::Key_Enter:
	case Qt::Key_Space:
		a11ySelectChild(quint64(target + 1), true);
		e->accept();
		return;
	default:
		RpWidget::keyPressEvent(e);
		return;
	}
	setSelectedSection(target);
	update();
	Ui::Accessibility::FocusChanged(this, quint64(target + 1));
	Ui::Accessibility::StateChanged(this, quint64(target + 1));
	e->accept();
}

void DiscreteSlider::focusInEvent(QFocusEvent *e) {
	RpWidget::focusInEvent(e);
	if (_selected < 0 || _selected >= sectionsCount()) {
		_selected = std::clamp(_activeIndex, 0, std::max(0, sectionsCount() - 1));
	}
	Ui::Accessibility::FocusChanged(this);
	update();
}

void DiscreteSlider::focusOutEvent(QFocusEvent *e) {
	RpWidget::focusOutEvent(e);
	Ui::Accessibility::FocusChanged(this);
	update();
}

void DiscreteSlider::mousePressEvent(QMouseEvent *e) {
	const auto index = getIndexFromPosition(e->pos());
	if (_selectOnPress) {
		setSelectedSection(index);
	}
	startRipple(index);
	_pressed = index;
}

void DiscreteSlider::mouseMoveEvent(QMouseEvent *e) {
	if (_pressed < 0) {
		return;
	}
	if (_selectOnPress) {
		setSelectedSection(getIndexFromPosition(e->pos()));
	}
}

void DiscreteSlider::mouseReleaseEvent(QMouseEvent *e) {
	const auto pressed = std::exchange(_pressed, -1);
	if (pressed < 0) {
		return;
	}

	const auto index = getIndexFromPosition(e->pos());
	if (pressed < _sections.size()) {
		if (_sections[pressed].ripple) {
			_sections[pressed].ripple->lastStop();
		}
	}
	if (_selectOnPress || index == pressed) {
		setActiveSection(index);
	}
}

void DiscreteSlider::setSelectedSection(int index) {
	if (index >= int(_sections.size())) {
		return;
	}

	if (_selected != index) {
		const auto from = getFinalActiveRange();
		_selected = index;
		const auto to = getFinalActiveRange();
		const auto duration = getAnimationDuration();
		const auto updater = [this] { update(); };
		_a_left.start(updater, from.left, to.left, duration);
		_a_width.start(updater, from.width, to.width, duration);
		_callbackAfterMs = crl::now() + duration;
	}
}

int DiscreteSlider::getIndexFromPosition(QPoint pos) {
	const auto count = _sections.size();
	for (auto i = 0; i != count; ++i) {
		if (_sections[i].left + _sections[i].width > pos.x()) {
			return i;
		}
	}
	return count - 1;
}

DiscreteSlider::Section::Section(
	const QString &label,
	const style::TextStyle &st)
: label(st, label)
, contentWidth(Section::label.maxWidth()) {
}

DiscreteSlider::Section::Section(
		const TextWithEntities &label,
		const style::TextStyle &st,
		const Text::MarkedContext &context) {
	this->label.setMarkedText(st, label, kMarkupTextOptions, context);
	contentWidth = Section::label.maxWidth();
}

SettingsSlider::SettingsSlider(
	QWidget *parent,
	const style::SettingsSlider &st)
: DiscreteSlider(parent, st.barSnapToLabel)
, _st(st) {
	if (_st.barRadius > 0) {
		_bar.emplace(_st.barRadius, _st.barFg);
		_barActive.emplace(_st.barRadius, _st.barFgActive);
	}
	setSelectOnPress(_st.ripple.showDuration == 0);
}

const style::SettingsSlider &SettingsSlider::st() const {
	return _st;
}

int SettingsSlider::centerOfSection(int section) const {
	auto result = 0;
	auto index = 0;
	enumerateSections([&](const Section &data) {
		if (index++ == section) {
			result = data.left + (data.width / 2);
			return false;
		}
		return true;
	});
	return result;
}

void SettingsSlider::fitWidthToSections() {
	const auto widths = countSectionsWidths(0);
	resizeToWidth(ranges::accumulate(widths, .0) + _st.padding * 2);
}

void SettingsSlider::setRippleTopRoundRadius(int radius) {
	_rippleTopRoundRadius = radius;
}

const style::TextStyle &SettingsSlider::getLabelStyle() const {
	return _st.labelStyle;
}

int SettingsSlider::getAnimationDuration() const {
	return _st.duration;
}

void SettingsSlider::resizeSections(int newWidth) {
	const auto count = getSectionsCount();
	if (!count) {
		return;
	}

	const auto sectionWidths = countSectionsWidths(newWidth);

	auto skip = 0;
	auto x = _st.padding * 1.;
	auto sectionWidth = sectionWidths.begin();
	enumerateSections([&](Section &section) {
		Expects(sectionWidth != sectionWidths.end());

		section.left = std::floor(x) + skip;
		x += *sectionWidth;
		section.width = int(base::SafeRound(x)) - (section.left - skip);
		skip += _st.barSkip;
		++sectionWidth;
		return true;
	});
	stopAnimation();
}

std::vector<float64> SettingsSlider::countSectionsWidths(int newWidth) const {
	const auto count = getSectionsCount();
	const auto sectionsWidth = newWidth
		- 2 * _st.padding
		- (count - 1) * _st.barSkip;
	const auto sectionWidth = sectionsWidth / float64(count);

	auto result = std::vector<float64>(count, sectionWidth);
	auto labelsWidth = 0;
	auto commonWidth = true;
	enumerateSections([&](const Section &section) {
		labelsWidth += section.contentWidth;
		if (section.contentWidth >= sectionWidth) {
			commonWidth = false;
		}
		return true;
	});
	// If labelsWidth > sectionsWidth we're screwed anyway.
	if (_st.strictSkip || (!commonWidth && labelsWidth <= sectionsWidth)) {
		auto padding = _st.strictSkip
			? (_st.strictSkip / 2.)
			: (sectionsWidth - labelsWidth) / (2. * count);
		auto currentWidth = result.begin();
		enumerateSections([&](const Section &section) {
			Expects(currentWidth != result.end());

			*currentWidth = padding + section.contentWidth + padding;
			++currentWidth;
			return true;
		});
	}
	return result;
}

int SettingsSlider::resizeGetHeight(int newWidth) {
	resizeSections(newWidth);
	return _st.height;
}

void SettingsSlider::startRipple(int sectionIndex) {
	if (!_st.ripple.showDuration) {
		return;
	}
	auto index = 0;
	enumerateSections([this, &index, sectionIndex](Section &section) {
		if (index++ == sectionIndex) {
			if (!section.ripple) {
				auto mask = prepareRippleMask(sectionIndex, section);
				section.ripple = std::make_unique<RippleAnimation>(
					_st.ripple,
					std::move(mask),
					[this] { update(); });
			}
			const auto point = mapFromGlobal(QCursor::pos());
			section.ripple->add(point - QPoint(section.left, 0));
			return false;
		}
		return true;
	});
}

QImage SettingsSlider::prepareRippleMask(
		int sectionIndex,
		const Section &section) {
	const auto size = QSize(section.width, height() - _st.rippleBottomSkip);
	if (!_rippleTopRoundRadius
		|| (sectionIndex > 0 && sectionIndex + 1 < getSectionsCount())) {
		return RippleAnimation::RectMask(size);
	}
	return RippleAnimation::MaskByDrawer(size, false, [&](QPainter &p) {
		const auto plusRadius = _rippleTopRoundRadius + 1;
		p.drawRoundedRect(
			0,
			0,
			section.width,
			height() + plusRadius,
			_rippleTopRoundRadius,
			_rippleTopRoundRadius);
		if (sectionIndex > 0) {
			p.fillRect(0, 0, plusRadius, plusRadius, p.brush());
		}
		if (sectionIndex + 1 < getSectionsCount()) {
			p.fillRect(
				section.width - plusRadius,
				0,
				plusRadius,
				plusRadius, p.brush());
		}
	});
}

void SettingsSlider::paintEvent(QPaintEvent *e) {
	auto p = QPainter(this);

	const auto clip = e->rect();
	const auto range = DiscreteSlider::getCurrentActiveRange();

	const auto drawRect = [&](QRect rect, bool active = false) {
		const auto &bar = active ? _barActive : _bar;
		if (bar) {
			bar->paint(p, rect);
		} else {
			p.fillRect(rect, active ? _st.barFgActive : _st.barFg);
		}
	};
	enumerateSections([&](Section &section) {
		const auto activeWidth = _st.barSnapToLabel
			? section.contentWidth
			: section.width;
		const auto activeLeft = section.left
			+ (section.width - activeWidth) / 2;
		const auto divider = std::max(std::min(activeWidth, range.width), 1);
		const auto active = 1.
			- std::clamp(
				std::abs(range.left - activeLeft) / float64(divider),
				0.,
				1.);
		if (section.ripple) {
			const auto color = anim::color(
				_st.rippleBg,
				_st.rippleBgActive,
				active);
			section.ripple->paint(p, section.left, 0, width(), &color);
			if (section.ripple->empty()) {
				section.ripple.reset();
			}
		}
		if (!_st.barSnapToLabel) {
			auto from = activeLeft;
			auto tofill = activeWidth;
			if (range.left > from) {
				const auto fill = std::min(tofill, range.left - from);
				drawRect(myrtlrect(from, _st.barTop, fill, _st.barStroke));
				from += fill;
				tofill -= fill;
			}
			if (range.left + activeWidth > from) {
				const auto fill = std::min(
					tofill,
					range.left + activeWidth - from);
				if (fill) {
					drawRect(
						myrtlrect(from, _st.barTop, fill, _st.barStroke),
						true);
					from += fill;
					tofill -= fill;
				}
			}
			if (tofill) {
				drawRect(myrtlrect(from, _st.barTop, tofill, _st.barStroke));
			}
		}
		const auto labelLeft = section.left
			+ (section.width - section.contentWidth) / 2;
		const auto rect = myrtlrect(
			labelLeft,
			_st.labelTop,
			section.contentWidth,
			_st.labelStyle.font->height);
		if (rect.intersects(clip)) {
			p.setPen(anim::pen(_st.labelFg, _st.labelFgActive, active));
			section.label.draw(p, {
				.position = QPoint(labelLeft, _st.labelTop),
				.outerWidth = width(),
				.availableWidth = section.label.maxWidth(),
				.paused = paused(),
			});
		}
		return true;
	});
	if (_st.barSnapToLabel) {
		const auto add = _st.barStroke / 2;
		const auto from = std::max(range.left - add, 0);
		const auto till = std::min(range.left + range.width + add, width());
		if (from < till) {
			drawRect(
				myrtlrect(from, _st.barTop, till - from, _st.barStroke),
				true);
		}
	}
}

} // namespace Ui

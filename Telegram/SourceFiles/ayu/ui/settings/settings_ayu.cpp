// This is the source code of AyuGram for Desktop.
//
// We do not and cannot prevent the use of our code,
// but be respectful and credit the original author.
//
// Copyright @Radolyn, 2026
#include "ayu/ui/settings/settings_ayu.h"

#include "lang_auto.h"
#include "ayu/ayu_settings.h"
#include "ayu/ghost_exceptions.h"
#include "ayu/ui/ayu_userpic.h"
#include "ayu/ui/settings/ayu_builder.h"
#include "ayu/ui/settings/settings_ayu_utils.h"
#include "ayu/ui/settings/settings_main.h"
#include "base/flat_set.h"
#include "boxes/peer_list_box.h"
#include "boxes/peer_list_controllers.h"
#include "core/application.h"
#include "data/data_chat_filters.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "history/history.h"
#include "main/main_account.h"
#include "main/main_domain.h"
#include "main/main_session.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "styles/style_ayu_icons.h"
#include "styles/style_ayu_styles.h"
#include "styles/style_chat.h"
#include "styles/style_dialogs.h"
#include "styles/style_chat_helpers.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"
#include "styles/style_window.h"
#include "ui/painter.h"
#include "ui/vertical_list.h"
#include "ui/widgets/chat_filters_tabs_slider.h"
#include "ui/widgets/labels.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/text/text.h"
#include "ui/toast/toast.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/popup_menu.h"
#include "ui/widgets/menu/menu_item_base.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"

namespace Settings {

using namespace Builder;
using namespace AyuBuilder;

namespace {

struct GhostPickerState {
	rpl::variable<uint64> selectedUserId;
	rpl::variable<int> exceptionsRevision = 0;
	base::unique_qptr<Ui::PopupMenu> menu;
	Ui::LinkButton *pickerButton = nullptr;
	Fn<void()> refreshCheckboxes;
};

struct AccountUserpicGeometry {
	QRect outer;
	QRect inner;
};

[[nodiscard]] AccountUserpicGeometry AccountUserpic(int height) {
	const auto line = st::mainMenuAccountLine;
	const auto skip = 2 * line + st::lineWidth;
	const auto full = st::mainMenuAccountSize + 2 * skip;
	const auto outer = QRect(
		st::defaultWhoRead.photoLeft
			+ (st::defaultWhoRead.photoSize - full) / 2,
		(height - full) / 2,
		full,
		full);
	return {
		.outer = outer,
		.inner = QRect(
			outer.x() + skip,
			outer.y() + skip,
			st::mainMenuAccountSize,
			st::mainMenuAccountSize),
	};
}

void PaintAccountOutline(Painter &p, QRect outer) {
	const auto line = st::mainMenuAccountLine;
	const auto shift = st::lineWidth + (line * 0.5);
	const auto rect = QRectF(outer).marginsRemoved(QMarginsF(
		shift,
		shift,
		shift,
		shift));
	auto hq = PainterHighQualityEnabler(p);
	auto pen = st::windowBgActive->p;
	pen.setWidthF(line);
	p.setPen(pen);
	p.setBrush(Qt::NoBrush);
	AyuUserpic::PaintShape(p, rect);
}

class AccountAction final : public Ui::Menu::ItemBase {
public:
	AccountAction(
		not_null<Ui::Menu::Menu*> parent,
		const style::Menu &st,
		UserData *user,
		bool active,
		Fn<void()> callback)
	: ItemBase(parent, st)
	, _dummyAction(Ui::CreateChild<QAction>(parent.get()))
	, _user(user)
	, _active(active)
	, _st(st)
	, _height(st::defaultWhoRead.photoSkip * 2 + st::defaultWhoRead.photoSize) {
		setAcceptBoth(true);
		fitToMenuWidth();

		_text.setText(_st.itemStyle, user->name());
		const auto goodWidth = st::defaultWhoRead.nameLeft
			+ _text.maxWidth()
			+ _st.itemPadding.right();
		setMinWidth(std::clamp(goodWidth, _st.widthMin, _st.widthMax));

		setActionTriggered(std::move(callback));

		paintRequest(
		) | rpl::on_next([=] {
			paint(Painter(this));
		}, lifetime());

		enableMouseSelecting();
	}

	not_null<QAction*> action() const override { return _dummyAction; }
	bool isEnabled() const override { return true; }

protected:
	int contentHeight() const override { return _height; }

private:
	void paint(Painter &&p) {
		const auto selected = isSelected();
		if (selected && _st.itemBgOver->c.alpha() < 255) {
			p.fillRect(0, 0, width(), _height, _st.itemBg);
		}
		const auto bg = selected ? _st.itemBgOver : _st.itemBg;
		p.fillRect(0, 0, width(), _height, bg);
		if (isEnabled()) {
			paintRipple(p, 0, 0);
		}

		const auto userpic = AccountUserpic(_height);
		_user->paintUserpicLeft(
			p,
			_userpicView,
			userpic.inner.x(),
			userpic.inner.y(),
			width(),
			userpic.inner.width());
		if (_active) {
			PaintAccountOutline(p, userpic.outer);
		}

		p.setPen(selected ? _st.itemFgOver : _st.itemFg);
		_text.drawLeftElided(
			p,
			st::defaultWhoRead.nameLeft,
			(_height - _st.itemStyle.font->height) / 2,
			width() - st::defaultWhoRead.nameLeft - _st.itemPadding.right(),
			width());
	}

	const not_null<QAction*> _dummyAction;
	UserData *_user = nullptr;
	mutable Ui::PeerUserpicView _userpicView;
	const bool _active = false;
	const style::Menu &_st;
	Ui::Text::String _text;
	const int _height;
};

class GlobalAction final : public Ui::Menu::ItemBase {
public:
	GlobalAction(
		not_null<Ui::Menu::Menu*> parent,
		const style::Menu &st,
		const QString &text,
		bool active,
		Fn<void()> callback)
	: ItemBase(parent, st)
	, _dummyAction(Ui::CreateChild<QAction>(parent.get()))
	, _active(active)
	, _st(st)
	, _height(st::defaultWhoRead.photoSkip * 2 + st::defaultWhoRead.photoSize) {
		setAcceptBoth(true);
		fitToMenuWidth();

		_text.setText(_st.itemStyle, text);
		const auto goodWidth = st::defaultWhoRead.nameLeft
			+ _text.maxWidth()
			+ _st.itemPadding.right();
		setMinWidth(std::clamp(goodWidth, _st.widthMin, _st.widthMax));

		setActionTriggered(std::move(callback));

		paintRequest(
		) | rpl::on_next([=] {
			paint(Painter(this));
		}, lifetime());

		enableMouseSelecting();
	}

	not_null<QAction*> action() const override { return _dummyAction; }
	bool isEnabled() const override { return true; }

protected:
	int contentHeight() const override { return _height; }

private:
	void paint(Painter &&p) {
		const auto selected = isSelected();
		if (selected && _st.itemBgOver->c.alpha() < 255) {
			p.fillRect(0, 0, width(), _height, _st.itemBg);
		}
		const auto bg = selected ? _st.itemBgOver : _st.itemBg;
		p.fillRect(0, 0, width(), _height, bg);
		if (isEnabled()) {
			paintRipple(p, 0, 0);
		}

		const auto userpic = AccountUserpic(_height);
		{
			auto hq = PainterHighQualityEnabler(p);
			auto rect = QRectF(userpic.inner);
			auto gradient = QLinearGradient(rect.topLeft(), rect.bottomLeft());
			gradient.setStops({
				{ 0., st::historyPeer5UserpicBg->c },
				{ 1., st::historyPeer5UserpicBg2->c },
			});
			p.setPen(Qt::NoPen);
			p.setBrush(gradient);
			AyuUserpic::PaintShape(p, rect);
		}
		{
			auto hq = PainterHighQualityEnabler(p);
			p.drawImage(
				userpic.inner,
				st::ayuGhostModeGlobalIcon.instance(st::historyPeerUserpicFg->c));
		}
		if (_active) {
			PaintAccountOutline(p, userpic.outer);
		}

		p.setPen(selected ? _st.itemFgOver : _st.itemFg);
		_text.drawLeftElided(
			p,
			st::defaultWhoRead.nameLeft,
			(_height - _st.itemStyle.font->height) / 2,
			width() - st::defaultWhoRead.nameLeft - _st.itemPadding.right(),
			width());
	}

	const not_null<QAction*> _dummyAction;
	const bool _active = false;
	const style::Menu &_st;
	Ui::Text::String _text;
	const int _height;
};

QString GetAccountName(uint64 userId) {
	for (const auto &account : Core::App().domain().orderedAccounts()) {
		if (account->sessionExists()
			&& account->session().userId().bare == userId) {
			return account->session().user()->name();
		}
	}
	return QString("Unknown");
}

QString PickerLabel(uint64 userId) {
	return (userId == 0)
		? tr::ayu_GhostModeGlobalSettings(tr::now)
		: GetAccountName(userId);
}

void selectGhostProfile(GhostPickerState *state, uint64 userId) {
	if (state->selectedUserId.current() == userId) {
		return;
	}

	auto wasGlobal = (state->selectedUserId.current() == 0);
	auto nowGlobal = (userId == 0);

	AyuSettings::getInstance().setUseGlobalGhostMode(nowGlobal);

	state->selectedUserId = userId;

	state->pickerButton->setText(PickerLabel(userId));

	state->refreshCheckboxes();

	if (wasGlobal != nowGlobal) {
		Ui::Toast::Show(nowGlobal
			? tr::ayu_GhostModeSwitchedToGlobalSettings(tr::now)
			: tr::ayu_GhostModeSwitchedToIndividualSettings(tr::now));
	}
}

object_ptr<Ui::RpWidget> CreateGhostExceptionsSectionSubtitle(
		not_null<QWidget*> parent,
		rpl::producer<QString> text) {
	auto result = object_ptr<Ui::FixedHeightWidget>(
		parent,
		st::windowFilterChatsSectionSubtitleHeight);
	const auto raw = result.data();
	raw->paintRequest() | rpl::on_next([=](QRect clip) {
		auto p = QPainter(raw);
		p.fillRect(clip, st::searchedBarBg);
	}, raw->lifetime());
	const auto label = Ui::CreateChild<Ui::FlatLabel>(
		raw,
		std::move(text),
		st::windowFilterChatsSectionSubtitle);
	raw->widthValue() | rpl::on_next([=](int width) {
		const auto padding = st::windowFilterChatsSectionSubtitlePadding;
		const auto available = width - padding.left() - padding.right();
		label->resizeToNaturalWidth(available);
		label->moveToLeft(padding.left(), padding.top(), width);
	}, label->lifetime());
	return result;
}

[[nodiscard]] PeerListRowId GhostFolderRowId(FilterId id) {
	return quint64(id);
}

constexpr auto kGhostFolderChipFlag = quint64(1) << 63;

[[nodiscard]] PeerListRowId GhostFolderChipRowId(FilterId id) {
	return kGhostFolderChipFlag | quint64(id);
}

[[nodiscard]] bool IsGhostFolderChipRowId(PeerListRowId id) {
	return (id & kGhostFolderChipFlag) != 0;
}

class GhostFolderRow final : public PeerListRow {
public:
	GhostFolderRow(PeerListRowId rowId, FilterId folderId, QString name)
	: PeerListRow(rowId)
	, _folderId(folderId)
	, _name(std::move(name)) {
	}
	[[nodiscard]] FilterId folderId() const { return _folderId; }
	QString generateName() override { return _name; }
	QString generateShortName() override { return _name; }
	PaintRoundImageCallback generatePaintUserpicCallback(bool) override {
		return [name = _name](Painter &p, int x, int y, int, int size) {
			auto hq = PainterHighQualityEnabler(p);
			auto gradient = QLinearGradient(x, y, x, y + size);
			gradient.setStops({
				{ 0., st::historyPeer2UserpicBg->c },
				{ 1., st::historyPeer2UserpicBg2->c },
			});
			p.setPen(Qt::NoPen);
			p.setBrush(gradient);
			p.drawEllipse(x, y, size, size);
			if (!name.isEmpty()) {
				p.setPen(st::windowFgActive);
				p.setFont(st::semiboldFont);
				p.drawText(
					QRect(x, y, size, size),
					Qt::AlignCenter,
					name.left(1).toUpper());
			}
		};
	}
private:
	const FilterId _folderId;
	const QString _name;
};

struct GhostPickerSelection {
	base::flat_set<PeerId> peers;
	base::flat_set<FilterId> folders;
};

class GhostFolderPickerController final : public PeerListController {
public:
	GhostFolderPickerController(
		not_null<Main::Session*> session,
		std::shared_ptr<GhostPickerSelection> selection,
		Fn<void(FilterId, bool)> onToggled)
	: _session(session)
	, _selection(std::move(selection))
	, _onToggled(std::move(onToggled)) {
	}
	Main::Session &session() const override { return *_session; }
	void prepare() override {
		for (const auto &filter : _session->data().chatsFilters().list()) {
			const auto id = filter.id();
			if (id <= 0 || Data::IsLocalFilterId(id)) {
				continue;
			}
			auto name = filter.titleText().text;
			if (name.isEmpty()) {
				name = tr::ayu_GhostExceptionsUnnamedFolder(tr::now);
			}
			delegate()->peerListAppendRow(std::make_unique<GhostFolderRow>(
				GhostFolderRowId(id),
				id,
				std::move(name)));
		}
		delegate()->peerListRefreshRows();
		for (const auto folderId : _selection->folders) {
			if (const auto row = delegate()->peerListFindRow(
					GhostFolderRowId(folderId))) {
				delegate()->peerListSetRowChecked(row, true);
			}
		}
	}
	void rowClicked(not_null<PeerListRow*> row) override {
		const auto folderId = static_cast<GhostFolderRow*>(row.get())->folderId();
		const auto checked = !row->checked();
		if (checked) {
			_selection->folders.emplace(folderId);
		} else {
			_selection->folders.remove(folderId);
		}
		delegate()->peerListSetRowChecked(row, checked);
		if (_onToggled) {
			_onToggled(folderId, checked);
		}
	}
	void setFolderChecked(FilterId folderId, bool checked) {
		if (const auto row = delegate()->peerListFindRow(
				GhostFolderRowId(folderId))) {
			if (row->checked() != checked) {
				delegate()->peerListSetRowChecked(row, checked);
			}
		}
	}
private:
	const not_null<Main::Session*> _session;
	const std::shared_ptr<GhostPickerSelection> _selection;
	const Fn<void(FilterId, bool)> _onToggled;
};

class GhostExceptionsController final : public ChatsListBoxController {
public:
	GhostExceptionsController(
		not_null<Main::Session*> session,
		std::shared_ptr<GhostPickerSelection> selection)
	: ChatsListBoxController(session)
	, _session(session)
	, _selection(std::move(selection)) {
	}
	Main::Session &session() const override { return *_session; }
	void attachBox(not_null<PeerListBox*> box) {
		_box = box;
	}
	bool isForeignRow(PeerListRowId itemId) override {
		return IsGhostFolderChipRowId(itemId);
	}
	bool handleDeselectForeignRow(PeerListRowId itemId) override {
		if (!IsGhostFolderChipRowId(itemId)) {
			_selection->peers.remove(PeerId(itemId));
			return false;
		}
		const auto folderId = FilterId(itemId & ~kGhostFolderChipFlag);
		if (folderId <= 0) {
			return true;
		}
		_selection->folders.remove(folderId);
		if (_folderController) {
			_folderController->setFolderChecked(folderId, false);
		}
		return true;
	}
	void itemDeselectedHook(not_null<PeerData*> peer) override {
		_selection->peers.remove(peer->id);
	}
	void rowClicked(not_null<PeerListRow*> row) override {
		const auto peerId = row->peer()->id;
		const auto checked = !row->checked();
		if (checked) {
			_selection->peers.emplace(peerId);
		} else {
			_selection->peers.remove(peerId);
		}
		delegate()->peerListSetRowChecked(row, checked);
	}
protected:
	void prepareViewHook() override {
		delegate()->peerListSetTitle(tr::ayu_GhostExceptions());
		auto peers = std::vector<not_null<PeerData*>>();
		peers.reserve(_selection->peers.size());
		for (const auto &peerId : _selection->peers) {
			peers.push_back(_session->data().peer(peerId));
		}
		if (!peers.empty()) {
			delegate()->peerListAddSelectedPeers(peers);
		}
		delegate()->peerListSetAboveWidget(BuildAboveWidget());
		for (const auto folderId : _selection->folders) {
			AddFolderChip(folderId, true, anim::type::normal);
		}
	}
	QString emptyBoxText() const override {
		return (_browseFolderId > 0)
			? tr::ayu_GhostExceptionsNoChats(tr::now)
			: tr::lng_contacts_not_found(tr::now);
	}
	std::unique_ptr<Row> createRow(not_null<History*> history) override {
		const auto peer = history->peer;
		if (peer->isSelf()
			|| peer->isRepliesChat()
			|| peer->isVerifyCodes()) {
			return nullptr;
		}
		if (_browseFolderId > 0) {
			const auto &filters = _session->data().chatsFilters().list();
			const auto i = ranges::find(
				filters,
				_browseFolderId,
				&Data::ChatFilter::id);
			if (i == end(filters) || !i->contains(history, true)) {
				return nullptr;
			}
		}
		return std::make_unique<Row>(history);
	}
private:
	[[nodiscard]] QString FolderTitle(FilterId folderId) const {
		const auto &filters = _session->data().chatsFilters().list();
		const auto i = ranges::find(filters, folderId, &Data::ChatFilter::id);
		if (i == end(filters)) {
			return QString();
		}
		auto name = i->titleText().text;
		if (name.isEmpty()) {
			name = tr::ayu_GhostExceptionsUnnamedFolder(tr::now);
		}
		return name;
	}
	void setBrowseFolder(FilterId folderId) {
		if (_browseFolderId == folderId) {
			return;
		}
		_browseFolderId = folderId;
		if (_box) {
			_box->clearSearchQuery();
		}
		reloadChatsRows();
	}
	void AddFolderChip(
			FilterId folderId,
			bool checked,
			anim::type animated) {
		const auto name = FolderTitle(folderId);
		if (name.isEmpty()) {
			return;
		}
		GhostFolderRow row(
			GhostFolderChipRowId(folderId),
			folderId,
			name);
		delegate()->peerListSetForeignRowChecked(&row, checked, animated);
	}
	object_ptr<Ui::RpWidget> BuildAboveWidget() {
		auto result = object_ptr<Ui::VerticalLayout>((QWidget*)nullptr);
		const auto container = result.data();
		container->add(
			object_ptr<Ui::FlatLabel>(
				container,
				tr::ayu_GhostExceptionsDescription(),
				st::boxLabel),
			st::boxPadding);
		auto folderIds = std::vector<FilterId>();
		auto folderLabels = std::vector<QString>();
		for (const auto &filter : _session->data().chatsFilters().list()) {
			const auto id = filter.id();
			if (id <= 0 || Data::IsLocalFilterId(id)) {
				continue;
			}
			folderIds.push_back(id);
			auto name = filter.titleText().text;
			if (name.isEmpty()) {
				name = tr::ayu_GhostExceptionsUnnamedFolder(tr::now);
			}
			folderLabels.push_back(std::move(name));
		}
		if (!folderIds.empty()) {
			container->add(CreateGhostExceptionsSectionSubtitle(
				container,
				tr::ayu_GhostExceptionsFoldersSection()));
			auto &lifetime = container->lifetime();
			const auto folderDelegate = lifetime.make_state<
				PeerListContentDelegateSimple
			>();
			const auto folderController = lifetime.make_state<
				GhostFolderPickerController
			>(
				_session,
				_selection,
				[this](FilterId id, bool checked) {
					AddFolderChip(
						id,
						checked,
						checked
							? anim::type::normal
							: anim::type::instant);
				});
			_folderController = folderController;
			folderController->setStyleOverrides(&st::windowFilterSmallList);
			const auto content = container->add(
				object_ptr<PeerListContent>(container, folderController));
			folderDelegate->setContent(content);
			folderController->setDelegate(folderDelegate);
		}
		container->add(CreateGhostExceptionsSectionSubtitle(
			container,
			tr::ayu_GhostExceptionsChatsSection()));
		if (!folderIds.empty()) {
			auto labels = std::vector<QString>{
				tr::lng_filters_all(tr::now),
			};
			auto ids = std::vector<FilterId>{ 0 };
			labels.insert(labels.end(), folderLabels.begin(), folderLabels.end());
			ids.insert(ids.end(), folderIds.begin(), folderIds.end());
			auto tabs = object_ptr<Ui::ChatsFiltersTabs>(
				container,
				st::chatsFiltersTabs);
			const auto rawTabs = tabs.data();
			rawTabs->setSections(labels);
			rawTabs->fitWidthToSections();
			rawTabs->setActiveSectionFast(0);
			rawTabs->sectionActivated() | rpl::on_next(
				[=](int index) {
					if (index >= 0 && index < int(ids.size())) {
						setBrowseFolder(ids[index]);
					}
				},
				rawTabs->lifetime());
			container->add(std::move(tabs), st::boxPadding);
		}
		return result;
	}
	const not_null<Main::Session*> _session;
	const std::shared_ptr<GhostPickerSelection> _selection;
	PeerListBox *_box = nullptr;
	GhostFolderPickerController *_folderController = nullptr;
	FilterId _browseFolderId = 0;
};

[[nodiscard]] QString GhostExceptionsSummary(uint64 userId) {
	const auto &ghost = AyuSettings::ghost(userId);
	const auto chats = int(ghost.exceptionPeerIds().size());
	const auto folders = int(ghost.exceptionFolderIds().size());
	if (!chats && !folders) {
		return tr::ayu_GhostExceptionsChoose(tr::now);
	}
	const auto chatsText = chats
		? tr::ayu_GhostExceptionsChats(tr::now, lt_count, chats)
		: QString();
	const auto foldersText = folders
		? tr::ayu_GhostExceptionsFolders(tr::now, lt_count, folders)
		: QString();
	if (chats && folders) {
		return tr::ayu_GhostExceptionsSummary(
			tr::now,
			lt_index,
			chatsText,
			lt_total,
			foldersText);
	}
	return chats ? chatsText : foldersText;
}

[[nodiscard]] object_ptr<Ui::BoxContent> MakeGhostExceptionsBox(
		not_null<Main::Session*> session,
		uint64 ghostUserId,
		Fn<void()> onSaved) {
	const auto &source = AyuSettings::ghost(ghostUserId);
	auto selection = std::make_shared<GhostPickerSelection>();
	for (const auto peerId : source.exceptionPeerIds()) {
		if (Ayu::GhostExceptions::IsValidExceptionPeerId(peerId)) {
			selection->peers.emplace(PeerId(peerId));
		}
	}
	for (const auto folderId : source.exceptionFolderIds()) {
		selection->folders.emplace(folderId);
	}
	auto controller = std::make_unique<GhostExceptionsController>(
		session,
		selection);
	const auto rawController = controller.get();
	auto init = [=](not_null<PeerListBox*> box) {
		rawController->attachBox(box);
		box->addButton(tr::lng_box_done(), [=] {
			auto peers = std::vector<uint64>();
			peers.reserve(selection->peers.size());
			for (const auto &peerId : selection->peers) {
				peers.push_back(peerId.value);
			}
			auto folders = std::vector<FilterId>(
				selection->folders.begin(),
				selection->folders.end());
			auto &target = AyuSettings::ghost(ghostUserId);
			target.setExceptionPeerIds(std::move(peers));
			target.setExceptionFolderIds(std::move(folders));
			if (onSaved) {
				onSaved();
			}
			box->closeBox();
		});
		box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
	};
	return Box<PeerListBox>(std::move(controller), std::move(init));
}

void BuildGhostEssentials(SectionBuilder &builder) {
	builder.add([](const BuildContext &ctx) {
		v::match(ctx, [&](const WidgetContext &wctx) {
			const auto container = wctx.container;
			const auto controller = wctx.controller;

			auto activeCount = 0;
			for (const auto &account : Core::App().domain().orderedAccounts()) {
				if (account->sessionExists()) {
					++activeCount;
				}
			}

			if (activeCount <= 1 && !AyuSettings::getInstance().useGlobalGhostMode()) {
				auto userId = controller->session().userId().bare;
				auto &src = AyuSettings::ghost(userId);
				auto &dst = AyuSettings::ghost(0);
				dst.setSendReadMessages(src.sendReadMessages());
				dst.setSendReadStories(src.sendReadStories());
				dst.setSendOnlinePackets(src.sendOnlinePackets());
				dst.setSendUploadProgress(src.sendUploadProgress());
				dst.setSendOfflinePacketAfterOnline(src.sendOfflinePacketAfterOnline());
				dst.setMarkReadAfterAction(src.markReadAfterAction());
				dst.setUseScheduledMessages(src.useScheduledMessages());
				dst.setSendWithoutSound(src.sendWithoutSound());
				dst.setSuggestGhostModeBeforeViewingStory(src.suggestGhostModeBeforeViewingStory());
				dst.setSendReadMessagesLocked(src.sendReadMessagesLocked());
				dst.setSendReadStoriesLocked(src.sendReadStoriesLocked());
				dst.setSendOnlinePacketsLocked(src.sendOnlinePacketsLocked());
				dst.setSendUploadProgressLocked(src.sendUploadProgressLocked());
				dst.setSendOfflinePacketAfterOnlineLocked(src.sendOfflinePacketAfterOnlineLocked());
				dst.setExceptionPeerIds(src.exceptionPeerIds());
				dst.setExceptionFolderIds(src.exceptionFolderIds());
				AyuSettings::getInstance().setUseGlobalGhostMode(true);
			}

			const auto isGlobal = AyuSettings::getInstance().useGlobalGhostMode();
			auto initialUserId = isGlobal
				? uint64(0)
				: controller->session().userId().bare;

			const auto state = container->lifetime().make_state<GhostPickerState>();
			state->selectedUserId = initialUserId;

			const auto title = AddSubsectionTitle(container, tr::ayu_GhostEssentialsHeader());

			const auto pickerButton = Ui::CreateChild<Ui::LinkButton>(
				container.get(),
				PickerLabel(initialUserId),
				st::ghostPickerButton);
			state->pickerButton = pickerButton;

			const auto arrow = Ui::CreateChild<Ui::AbstractButton>(container.get());
			{
				const auto &icon = st::ghostPickerArrow;
				arrow->resize(icon.size());
				arrow->paintRequest(
				) | rpl::on_next([=, &icon] {
					auto p = QPainter(arrow);
					icon.paint(p, 0, 0, arrow->width());
				}, arrow->lifetime());
			}
			arrow->setCursor(style::cur_pointer);

			const auto showPicker = activeCount > 1;
			pickerButton->setVisible(showPicker);
			arrow->setVisible(showPicker);

			rpl::combine(
				title->geometryValue(),
				container->widthValue(),
				pickerButton->naturalWidthValue()
			) | rpl::on_next([=](QRect r, int width, int natural) {
				pickerButton->resizeToNaturalWidth(width / 2);
				pickerButton->moveToRight(
					st::defaultSubsectionTitlePadding.right() + arrow->width() + st::normalFont->spacew / 2,
					r.y() + (r.height() - pickerButton->height()) / 2,
					width);
				arrow->moveToLeft(
					pickerButton->x() + pickerButton->width() + st::normalFont->spacew / 2,
					r.y() + (r.height() - arrow->height()) / 2);
			}, pickerButton->lifetime());

			std::vector checkboxes{
				NestedEntry{
					tr::ayu_DontReadMessages(tr::now),
					[state] { return !AyuSettings::ghost(state->selectedUserId.current()).sendReadMessages(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendReadMessages(!v); },
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).sendReadMessagesLocked(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendReadMessagesLocked(v); }
				},
				NestedEntry{
					tr::ayu_DontReadStories(tr::now),
					[state] { return !AyuSettings::ghost(state->selectedUserId.current()).sendReadStories(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendReadStories(!v); },
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).sendReadStoriesLocked(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendReadStoriesLocked(v); }
				},
				NestedEntry{
					tr::ayu_DontSendOnlinePackets(tr::now),
					[state] { return !AyuSettings::ghost(state->selectedUserId.current()).sendOnlinePackets(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendOnlinePackets(!v); },
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).sendOnlinePacketsLocked(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendOnlinePacketsLocked(v); }
				},
				NestedEntry{
					tr::ayu_DontSendUploadProgress(tr::now),
					[state] { return !AyuSettings::ghost(state->selectedUserId.current()).sendUploadProgress(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendUploadProgress(!v); },
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).sendUploadProgressLocked(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendUploadProgressLocked(v); }
				},
				NestedEntry{
					tr::ayu_SendOfflinePacketAfterOnline(tr::now),
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).sendOfflinePacketAfterOnline(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendOfflinePacketAfterOnline(v); },
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).sendOfflinePacketAfterOnlineLocked(); },
					[state](bool v) { AyuSettings::ghost(state->selectedUserId.current()).setSendOfflinePacketAfterOnlineLocked(v); }
				},
				NestedEntry{
					tr::ayu_RememberGhostRead(tr::now),
					[state] { return AyuSettings::ghost(state->selectedUserId.current()).rememberGhostRead(); },
					[state](bool v) {
						if (!v) {
							AyuSettings::clearGhostReadForPreference(state->selectedUserId.current());
						}
						AyuSettings::ghost(state->selectedUserId.current()).setRememberGhostRead(v);
						AyuSettings::refreshGhostReadPresentation(state->selectedUserId.current());
					},
					[] { return false; },
					[](bool) { }
				},
			};

			auto collapsible = AddCollapsibleToggle(
				container,
				tr::ayu_GhostModeToggle(),
				std::move(checkboxes),
				true,
				tr::ayu_GhostModeOptionShiftDescription(tr::now));
			state->refreshCheckboxes = std::move(collapsible.refresh);
			if (wctx.highlights && collapsible.widget) {
				wctx.highlights->push_back(std::make_pair(
					u"ayu/ghostModeToggle"_q,
					HighlightEntry{ collapsible.widget, {} }));
			}

			const auto markReadButton = AddButtonWithIcon(
				container,
				tr::ayu_MarkReadAfterAction(),
				st::settingsButtonNoIcon
			);
			if (wctx.highlights) {
				wctx.highlights->push_back(std::make_pair(
					u"ayu/markReadAfterAction"_q,
					HighlightEntry{ markReadButton.get(), {} }));
			}
			markReadButton->toggleOn(
				state->selectedUserId.value()
				| rpl::map([](uint64 id) {
					return AyuSettings::ghost(id).markReadAfterActionValue();
				}) | rpl::flatten_latest()
			)->toggledValue(
			) | rpl::filter(
				[=](bool enabled) {
					return enabled != AyuSettings::ghost(state->selectedUserId.current()).markReadAfterAction();
				}
			) | on_next(
				[=](bool enabled) {
					auto &ghost = AyuSettings::ghost(state->selectedUserId.current());
					ghost.setMarkReadAfterAction(enabled);
					if (enabled) {
						ghost.setUseScheduledMessages(false);
					}
				},
				container->lifetime());
			AddSkip(container);
			AddDividerText(container, tr::ayu_MarkReadAfterActionDescription());

			AddSkip(container);
			const auto scheduleButton = AddButtonWithIcon(
				container,
				tr::ayu_UseScheduledMessages(),
				st::settingsButtonNoIcon
			);
			if (wctx.highlights) {
				wctx.highlights->push_back(std::make_pair(
					u"ayu/useScheduledMessages"_q,
					HighlightEntry{ scheduleButton.get(), {} }));
			}
			scheduleButton->toggleOn(
				state->selectedUserId.value()
				| rpl::map([](uint64 id) {
					return AyuSettings::ghost(id).useScheduledMessagesValue();
				}) | rpl::flatten_latest()
			)->toggledValue(
			) | rpl::filter(
				[=](bool enabled) {
					return enabled != AyuSettings::ghost(state->selectedUserId.current()).useScheduledMessages();
				}
			) | on_next(
				[=](bool enabled) {
					auto &ghost = AyuSettings::ghost(state->selectedUserId.current());
					ghost.setUseScheduledMessages(enabled);
					if (enabled) {
						ghost.setMarkReadAfterAction(false);
					}
				},
				container->lifetime());
			AddSkip(container);
			AddDividerText(container, tr::ayu_UseScheduledMessagesDescription());

			AddSkip(container);
			const auto silentOptions = std::vector<QString>{
				tr::ayu_SendWithoutSoundByDefaultNever(tr::now),
				tr::ayu_SendWithoutSoundByDefaultInGhostMode(tr::now),
				tr::ayu_SendWithoutSoundByDefaultAlways(tr::now),
			};
			const auto silentOptionText = state->selectedUserId.value(
			) | rpl::map([=](uint64 id) {
				return AyuSettings::ghost(id).sendWithoutSoundValue(
				) | rpl::map([=](SendWithoutSoundOption value) {
					return silentOptions[static_cast<int>(value)];
				});
			}) | rpl::flatten_latest();
			const auto silentButton = AddButtonWithLabel(
				container,
				tr::ayu_SendWithoutSoundByDefault(),
				std::move(silentOptionText),
				st::settingsButtonNoIcon);
			if (wctx.highlights) {
				wctx.highlights->push_back(std::make_pair(
					u"ayu/sendWithoutSound"_q,
					HighlightEntry{ silentButton.get(), {} }));
			}
			silentButton->addClickHandler([=] {
				controller->show(Box([=](not_null<Ui::GenericBox*> box) {
					const auto save = [=](int index) {
						AyuSettings::ghost(state->selectedUserId.current()
						).setSendWithoutSound(
							static_cast<SendWithoutSoundOption>(index));
					};
					SingleChoiceBox(box, {
						.title = tr::ayu_SendWithoutSoundByDefault(),
						.options = silentOptions,
						.initialSelection = static_cast<int>(
							AyuSettings::ghost(state->selectedUserId.current()
							).sendWithoutSound()),
						.callback = save,
					});
				}));
			});
			AddSkip(container);
			AddDividerText(container, tr::ayu_SendWithoutSoundByDefaultDescription());

			AddSkip(container);
			const auto suggestGhostModeButton = AddButtonWithIcon(
				container,
				tr::ayu_SuggestGhostModeBeforeViewingStory(),
				st::settingsButtonNoIcon);
			if (wctx.highlights) {
				wctx.highlights->push_back(std::make_pair(
					u"ayu/suggestGhostModeBeforeViewingStory"_q,
					HighlightEntry{ suggestGhostModeButton.get(), {} }));
			}
			suggestGhostModeButton->toggleOn(
				state->selectedUserId.value()
				| rpl::map([](uint64 id) {
					return AyuSettings::ghost(id).suggestGhostModeBeforeViewingStoryValue();
				}) | rpl::flatten_latest()
			)->toggledValue(
			) | rpl::filter(
				[=](bool enabled) {
					return enabled != AyuSettings::ghost(state->selectedUserId.current()).suggestGhostModeBeforeViewingStory();
				}
			) | on_next(
				[=](bool enabled) {
					AyuSettings::ghost(state->selectedUserId.current()).setSuggestGhostModeBeforeViewingStory(enabled);
				},
				container->lifetime());
			AddSkip(container);
			AddDividerText(container, tr::ayu_SuggestGhostModeBeforeViewingStoryDescription());

			AddSkip(container);
			const auto exceptionsLabel = rpl::combine(
				state->selectedUserId.value(),
				state->exceptionsRevision.value()
			) | rpl::map([=](uint64 id, int) {
				return GhostExceptionsSummary(id);
			});
			const auto exceptionsButton = AddButtonWithLabel(
				container,
				tr::ayu_GhostExceptions(),
				std::move(exceptionsLabel),
				st::settingsButtonNoIcon);
			if (wctx.highlights) {
				wctx.highlights->push_back(std::make_pair(
					u"ayu/ghostExceptions"_q,
					HighlightEntry{ exceptionsButton.get(), {} }));
			}
			exceptionsButton->addClickHandler([=] {
				const auto ghostUserId = state->selectedUserId.current();
				controller->show(MakeGhostExceptionsBox(
					&controller->session(),
					ghostUserId,
					crl::guard(container, [=] {
						state->exceptionsRevision
							= state->exceptionsRevision.current() + 1;
					})));
			});
			AddSkip(container);
			AddDividerText(container, tr::ayu_GhostExceptionsDescription());

			auto showMenu = [=] {
				state->menu = base::make_unique_q<Ui::PopupMenu>(
					pickerButton,
					st::defaultPopupMenu);

				state->menu->addAction(
					base::make_unique_q<GlobalAction>(
						state->menu->menu(),
						st::defaultPopupMenu.menu,
						tr::ayu_GhostModeGlobalSettings(tr::now),
						state->selectedUserId.current() == 0,
						[=] { selectGhostProfile(state, 0); }));

				for (const auto &account : Core::App().domain().orderedAccounts()) {
					if (!account->sessionExists()) {
						continue;
					}
					auto user = account->session().user();
					auto id = account->session().userId().bare;
					state->menu->addAction(
						base::make_unique_q<AccountAction>(
							state->menu->menu(),
							st::defaultPopupMenu.menu,
							user,
							state->selectedUserId.current() == id,
							[=] { selectGhostProfile(state, id); }));
				}

				state->menu->popup(
					pickerButton->mapToGlobal(
						QPoint(pickerButton->width(), pickerButton->height())));
			};
			pickerButton->setClickedCallback(showMenu);
			arrow->setClickedCallback(showMenu);
		}, [&](const SearchContext &sctx) {
			sctx.entries->push_back({
				.id = u"ayu/ghostModeToggle"_q,
				.title = tr::ayu_GhostModeToggle(tr::now),
				.section = sctx.sectionId,
			});
			sctx.entries->push_back({
				.id = u"ayu/markReadAfterAction"_q,
				.title = tr::ayu_MarkReadAfterAction(tr::now),
				.section = sctx.sectionId,
			});
			sctx.entries->push_back({
				.id = u"ayu/useScheduledMessages"_q,
				.title = tr::ayu_UseScheduledMessages(tr::now),
				.section = sctx.sectionId,
			});
			sctx.entries->push_back({
				.id = u"ayu/sendWithoutSound"_q,
				.title = tr::ayu_SendWithoutSoundByDefault(tr::now),
				.section = sctx.sectionId,
			});
			sctx.entries->push_back({
				.id = u"ayu/suggestGhostModeBeforeViewingStory"_q,
				.title = tr::ayu_SuggestGhostModeBeforeViewingStory(tr::now),
				.section = sctx.sectionId,
			});
			sctx.entries->push_back({
				.id = u"ayu/ghostExceptions"_q,
				.title = tr::ayu_GhostExceptions(tr::now),
				.section = sctx.sectionId,
			});
		});
	});
}

void BuildSpyEssentials(SectionBuilder &builder, AyuSectionBuilder &ayu) {
	builder.addSubsectionTitle(tr::ayu_SpyEssentialsHeader());

	ayu.addSettingToggle({
		.id = u"ayu/saveDeletedMessages"_q,
		.title = tr::ayu_SaveDeletedMessages(),
		.getter = &AyuSettings::saveDeletedMessages,
		.setter = &AyuSettings::setSaveDeletedMessages,
	});
	ayu.addSettingToggle({
		.id = u"ayu/saveMessagesHistory"_q,
		.title = tr::ayu_SaveMessagesHistory(),
		.getter = &AyuSettings::saveMessagesHistory,
		.setter = &AyuSettings::setSaveMessagesHistory,
	});

	ayu.addSectionDivider();

	ayu.addSettingToggle({
		.id = u"ayu/saveForBots"_q,
		.title = tr::ayu_MessageSavingSaveForBots(),
		.getter = &AyuSettings::saveForBots,
		.setter = &AyuSettings::setSaveForBots,
	});
}

void BuildOther(SectionBuilder &builder, AyuSectionBuilder &ayu) {
	builder.addSubsectionTitle(tr::ayu_MessageSavingOtherHeader());

	ayu.addSettingToggle({
		.id = u"ayu/disableAds"_q,
		.title = tr::ayu_DisableAds(),
		.getter = &AyuSettings::disableAds,
		.setter = &AyuSettings::setDisableAds,
	});
}

const auto kMeta = BuildHelper({
	.id = AyuGhost::Id(),
	.parentId = AyuMain::Id(),
	.title = &tr::ayu_GhostModeToggle,
	.icon = &st::menuIconGroupReactions,
}, [](SectionBuilder &builder) {
	auto ayu = AyuSectionBuilder(builder);

	builder.addSkip();
	BuildGhostEssentials(builder);

	builder.addSkip();
	BuildSpyEssentials(builder, ayu);

	ayu.addSectionDivider();
	BuildOther(builder, ayu);
	builder.addSkip();
});

} // namespace

rpl::producer<QString> AyuGhost::title() {
	return tr::ayu_GhostModeToggle();
}

AyuGhost::AyuGhost(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller)
, _controller(controller) {
	setupContent();
}

void AyuGhost::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

Type AyuGhostId() {
	return AyuGhost::Id();
}

} // namespace Settings

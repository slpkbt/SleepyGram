/*
This file is part of SleepyGram Desktop,
an unofficial client based on AyuGram Desktop and Telegram Desktop.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtCore/QString>
#include <rpl/rpl.h>

namespace Main::AccountName {

inline constexpr auto kLimit = 64;

[[nodiscard]] inline QString Normalize(QString name) {
	name = name.simplified();
	if (name.size() > kLimit) {
		const auto split = name.at(kLimit - 1).isHighSurrogate();
		name.truncate(kLimit - (split ? 1 : 0));
		name = name.trimmed();
	}
	return name;
}

[[nodiscard]] inline QString Display(
		const QString &local,
		const QString &original) {
	return local.isEmpty() ? original : local;
}

[[nodiscard]] inline rpl::producer<QString> DisplayValue(
		rpl::producer<QString> local,
		rpl::producer<QString> original) {
	return rpl::combine(
		std::move(local),
		std::move(original)
	) | rpl::map(Display) | rpl::distinct_until_changed();
}

} // namespace Main::AccountName

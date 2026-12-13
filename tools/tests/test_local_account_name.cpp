#include "main/main_account_name.h"

#include <cassert>
#include <vector>

namespace base::assertion {

void log(const char*, const char*, int) {
}

} // namespace base::assertion

int main() {
	using namespace Main::AccountName;
	using namespace Qt::StringLiterals;

	assert(Normalize(u"  "_s).isEmpty());
	assert(Normalize(u" \tРабота & проекты\n  🌙  "_s)
		== u"Работа & проекты 🌙"_s);

	const auto prefix = QString(kLimit - 2, u'x');
	assert(Normalize(prefix + u"🌙!"_s) == prefix + u"🌙"_s);
	const auto splitsEmoji = QString(kLimit - 1, u'x');
	assert(Normalize(splitsEmoji + u"🌙!"_s) == splitsEmoji);

	auto first = rpl::variable<QString>();
	auto second = rpl::variable<QString>();
	auto telegram = rpl::variable<QString>(u"Real name"_s);
	auto firstSeen = std::vector<QString>();
	auto secondSeen = std::vector<QString>();
	auto lifetime = rpl::lifetime();
	DisplayValue(first.value(), telegram.value()
	) | rpl::on_next([&](QString name) {
		firstSeen.push_back(std::move(name));
	}, lifetime);
	DisplayValue(second.value(), rpl::single(u"Other account"_s)
	) | rpl::on_next([&](QString name) {
		secondSeen.push_back(std::move(name));
	}, lifetime);

	first = Normalize(u" Work "_s);
	telegram = u"Updated Telegram name"_s;
	assert(telegram.current() == u"Updated Telegram name"_s);
	first = Normalize(u"   "_s);

	assert((firstSeen == std::vector<QString>{
		u"Real name"_s,
		u"Work"_s,
		u"Updated Telegram name"_s,
	}));
	assert((secondSeen == std::vector<QString>{ u"Other account"_s }));
}

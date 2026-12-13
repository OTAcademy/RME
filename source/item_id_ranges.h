#ifndef RME_ITEM_ID_RANGES_H
#define RME_ITEM_ID_RANGES_H

#include <cstddef>
#include <cstdint>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

struct ItemIdRange {
	uint16_t first;
	uint16_t last;
};

inline bool parseItemId(const std::string& value, uint16_t& id) {
	auto first = value.begin();
	auto last = value.end();
	while (first != last && std::isspace(static_cast<unsigned char>(*first))) {
		++first;
	}
	while (first != last && std::isspace(static_cast<unsigned char>(*(last - 1)))) {
		--last;
	}
	if (first == last) {
		return false;
	}
	uint32_t number = 0;
	for (auto it = first; it != last; ++it) {
		char ch = *it;
		if (ch < '0' || ch > '9') {
			return false;
		}
		number = number * 10 + static_cast<unsigned>(ch - '0');
		if (number > 65535) {
			return false;
		}
	}
	if (number == 0) {
		return false;
	}
	id = static_cast<uint16_t>(number);
	return true;
}

inline bool parseItemIdList(const std::string& value, bool allowRanges, std::vector<ItemIdRange>& ranges) {
	std::vector<ItemIdRange> parsed;
	std::string::size_type start = 0;
	while (start < value.size()) {
		const auto end = value.find(';', start);
		const std::string entry = value.substr(start, end == std::string::npos ? end : end - start);
		const auto dash = entry.find('-');
		ItemIdRange range;
		if ((dash != std::string::npos && !allowRanges) ||
			!parseItemId(entry.substr(0, dash), range.first)) {
			return false;
		}
		range.last = range.first;
		if (dash != std::string::npos && !parseItemId(entry.substr(dash + 1), range.last)) {
			return false;
		}
		parsed.push_back(range);
		if (end == std::string::npos) {
			break;
		}
		start = end + 1;
		if (start == value.size()) {
			return false;
		}
	}
	if (parsed.empty()) {
		return false;
	}
	ranges = std::move(parsed);
	return true;
}

inline bool parseItemIdRanges(const std::string& ids, const std::string& fromIds,
	const std::string& toIds, std::vector<ItemIdRange>& ranges) {
	if (!ids.empty()) {
		return parseItemIdList(ids, true, ranges);
	}
	std::vector<ItemIdRange> starts, ends;
	if (!parseItemIdList(fromIds, false, starts) || !parseItemIdList(toIds, false, ends) ||
		starts.size() != ends.size()) {
		return false;
	}
	for (std::size_t i = 0; i < starts.size(); ++i) {
		starts[i].last = ends[i].first;
	}
	ranges = std::move(starts);
	return true;
}

#endif

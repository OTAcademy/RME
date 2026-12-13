#include "../source/item_id_ranges.h"
#include "../source/ext/pugixml.hpp"

#include <iostream>
#include <map>
#include <string>
#include <vector>

static int failures = 0;

static void check(bool result, const std::string& message) {
	if (!result) {
		std::cerr << "FAIL: " << message << '\n';
		++failures;
	}
}

int main() {
	std::vector<ItemIdRange> ranges;
	check(parseItemIdRanges("6436-6437;6440;65535", "", "", ranges) && ranges.size() == 3 &&
		ranges[0].first == 6436 && ranges[0].last == 6437 && ranges[2].last == 65535,
		"mixed IDs, ranges and maximum ID");
	check(parseItemIdRanges("", "100;200", "102;201", ranges) && ranges.size() == 2 &&
		ranges[0].last == 102 && ranges[1].first == 200 && ranges[1].last == 201,
		"paired fromid/toid lists");
	check(parseItemIdRanges(" 100 ; \t101 - 102 \r\n", "", "", ranges) && ranges.size() == 2 &&
		ranges[0].first == 100 && ranges[1].first == 101 && ranges[1].last == 102,
		"whitespace around IDs and range endpoints");
	check(parseItemIdRanges("", " 10 ; 20 ", " 11 ; 21 ", ranges) && ranges.size() == 2 &&
		ranges[0].first == 10 && ranges[0].last == 11 && ranges[1].first == 20 && ranges[1].last == 21,
		"whitespace around paired range endpoints");
	for (const std::string& invalid : {"", "  ", "0", " 0 ", "65536", " -1 ", "1-", "1;", "1;;2", "1x", "1 2", "1-2-3"}) {
		check(!parseItemIdRanges(invalid, "", "", ranges), "reject invalid IDs: " + invalid);
	}
	check(!parseItemIdRanges("", "1;2", "3", ranges), "reject mismatched fromid/toid lists");
	check(parseItemIdRanges("", "2", "1", ranges) && ranges[0].first > ranges[0].last,
		"retain reversed fromid/toid range for the loader to skip");
	check(parseItemIdRanges("2-1", "", "", ranges) && ranges[0].first > ranges[0].last,
		"retain reversed ID range for the loader to skip");

	pugi::xml_document doc;
	check(static_cast<bool>(doc.load("<items><item id='6436-6437'><attribute key='type' value='door'/></item></items>")),
		"parse sample item XML");
	const auto item = doc.child("items").child("item");
	check(parseItemIdRanges(item.attribute("id").as_string(), "", "", ranges), "parse sample range");
	std::map<unsigned, std::string> types;
	for (const auto& range : ranges) {
		for (uint32_t id = range.first; id <= range.last; ++id) {
			types[id] = item.child("attribute").attribute("value").as_string();
		}
	}
	check(types[6436] == "door" && types[6437] == "door", "apply window type to both IDs");
	std::cout << "Item ID range tests: " << failures << " failures\n";
	return failures ? 1 : 0;
}

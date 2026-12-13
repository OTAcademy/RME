#include "../source/house_door_id_plan.h"

#include <iostream>
#include <vector>

int main() {
	std::vector<uint8_t> result;
	const std::vector<HouseDoorIDEntry> entries = {
		{1, 1, false}, {1, 1, false}, {1, 2, false}, {1, 0, true},
		{1, 0, false}, {2, 1, false}, {2, 1, false}, {2, 0, true}
	};
	const std::vector<uint8_t> expected = {1, 3, 2, 4, 0, 1, 2, 3};
	if (!planHouseDoorIDs(entries, result) || result != expected) {
		std::cerr << "FAIL: duplicate, reserved, missing and per-house IDs\n";
		return 1;
	}

	std::vector<HouseDoorIDEntry> full;
	for (unsigned id = 1; id <= 255; ++id) {
		full.push_back({3, static_cast<uint8_t>(id), false});
	}
	if (!planHouseDoorIDs(full, result) || result.size() != 255 || result.back() != 255) {
		std::cerr << "FAIL: full house with valid IDs\n";
		return 1;
	}
	full.push_back({3, 1, false});
	if (planHouseDoorIDs(full, result) || !result.empty()) {
		std::cerr << "FAIL: exhausted IDs must fail without a partial plan\n";
		return 1;
	}
	full.back() = {3, 0, true};
	if (planHouseDoorIDs(full, result) || !result.empty()) {
		std::cerr << "FAIL: exhausted IDs for an unnumbered window\n";
		return 1;
	}
	std::cout << "PASS: house Door ID allocation and duplicate planning\n";
	return 0;
}

#ifndef RME_HOUSE_DOOR_ID_PLAN_H
#define RME_HOUSE_DOOR_ID_PLAN_H

#include <array>
#include <cstdint>
#include <map>
#include <vector>

struct HouseDoorIDEntry {
	uint32_t houseId;
	uint8_t doorId;
	bool assignMissing;
};

inline bool planHouseDoorIDs(const std::vector<HouseDoorIDEntry>& entries, std::vector<uint8_t>& planned) {
	std::map<uint32_t, std::array<bool, 256>> reserved;
	std::map<uint32_t, std::array<bool, 256>> seen;
	planned.clear();
	planned.reserve(entries.size());

	for (const HouseDoorIDEntry& entry : entries) {
		if (entry.doorId != 0) {
			reserved[entry.houseId][entry.doorId] = true;
		}
	}

	for (const HouseDoorIDEntry& entry : entries) {
		uint8_t id = entry.doorId;
		if ((id == 0 && entry.assignMissing) || (id != 0 && seen[entry.houseId][id])) {
			id = 0;
			for (int candidate = 1; candidate <= 255; ++candidate) {
				if (!reserved[entry.houseId][candidate]) {
					id = static_cast<uint8_t>(candidate);
					reserved[entry.houseId][id] = true;
					break;
				}
			}
			if (id == 0) {
				planned.clear();
				return false;
			}
		}
		if (id != 0) {
			seen[entry.houseId][id] = true;
		}
		planned.push_back(id);
	}
	return true;
}

#endif

#ifndef RME_DOOR_CLOSE_H
#define RME_DOOR_CLOSE_H

#include <cstdint>

template <typename DoorList, typename DoorType, typename IsOpen>
uint16_t selectDoorCloseTarget(const DoorList& doors, DoorType type, uint16_t transformUseTo, IsOpen isOpen) {
	if (transformUseTo != 0) {
		for (const auto& door : doors) {
			if (door.id == transformUseTo && door.type == type && !isOpen(door.id)) {
				return door.id;
			}
		}
	}
	for (const auto& door : doors) {
		if (door.type == type && !isOpen(door.id)) {
			return door.id;
		}
	}
	return 0;
}

#endif

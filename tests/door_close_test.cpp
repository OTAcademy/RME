#include "../source/door_close.h"
#include "../source/item_transform.h"
#include "../source/ext/pugixml.hpp"

#include <cassert>
#include <cstdint>
#include <vector>

struct Door {
	uint16_t id;
	int type;
};

int main() {
	const std::vector<Door> doors{{1212, 1}, {1213, 1}, {1214, 1}, {1225, 2}};
	auto isOpen = [](uint16_t id) { return id == 1214; };
	assert(selectDoorCloseTarget(doors, 1, 1213, isOpen) == 1213);
	assert(selectDoorCloseTarget(doors, 1, 0, isOpen) == 1212);
	assert(selectDoorCloseTarget(doors, 1, 1225, isOpen) == 1212);
	assert(selectDoorCloseTarget(doors, 1, 1214, isOpen) == 1212);
	assert(selectDoorCloseTarget(doors, 1, 65535, isOpen) == 1212);
	assert(selectDoorCloseTarget(doors, 3, 0, isOpen) == 0);

	pugi::xml_document document;
	assert(document.load("<items><attribute value='1213'/><attribute/><attribute value='70000'/></items>"));
	auto attribute = document.child("items").first_child();
	uint16_t value = 0;
	readItemTransformUseTo(attribute.attribute("value"), value);
	assert(value == 1213);
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	assert(value == 1213);
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	assert(value == 0);
}

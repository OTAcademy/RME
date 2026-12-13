#include "../source/door_close.h"
#include "../source/item_transform.h"
#include "../source/ext/pugixml.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

struct Door {
	uint16_t id;
	int type;
};

static int failures = 0;

static void check(bool result, const char* message) {
	if (!result) {
		std::cerr << "FAIL: " << message << '\n';
		++failures;
	}
}

int main() {
	const std::vector<Door> doors{{1212, 1}, {1213, 1}, {1214, 1}, {1225, 2}};
	auto isOpen = [](uint16_t id) { return id == 1214; };
	check(selectDoorCloseTarget(doors, 1, 1213, isOpen) == 1213, "prefer configured target");
	check(selectDoorCloseTarget(doors, 1, 0, isOpen) == 1212, "fallback without target");
	check(selectDoorCloseTarget(doors, 1, 1225, isOpen) == 1212, "fallback for different type");
	check(selectDoorCloseTarget(doors, 1, 1214, isOpen) == 1212, "fallback for open target");
	check(selectDoorCloseTarget(doors, 1, 65535, isOpen) == 1212, "fallback for absent target");
	check(selectDoorCloseTarget(doors, 3, 0, isOpen) == 0, "no compatible closed variant");

	pugi::xml_document document;
	check(static_cast<bool>(document.load("<items><attribute value='1213'/><attribute/><attribute value='70000'/>"
		"<attribute value='4294968509'/><attribute value='-4294966083'/><attribute value='1213junk'/>"
		"<attribute value='  +65535  '/><attribute value='0'/></items>")), "parse test XML");
	auto attribute = document.child("items").first_child();
	uint16_t value = 0;
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 1213, "valid transform");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 1213, "missing attribute retains the previous value");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 0, "reject out-of-range value");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 0, "reject positive overflow");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 0, "reject negative overflow");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 0, "reject trailing text");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 65535, "accept the maximum value with whitespace and a plus sign");
	attribute = attribute.next_sibling();
	readItemTransformUseTo(attribute.attribute("value"), value);
	check(value == 0, "accept zero");
	std::cout << "Door close tests: " << failures << " failures\n";
	return failures ? 1 : 0;
}

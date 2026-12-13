#ifndef RME_ITEM_TRANSFORM_H
#define RME_ITEM_TRANSFORM_H

#include <cstdint>

template <typename Attribute>
void readItemTransformUseTo(const Attribute& attribute, uint16_t& transformUseTo) {
	if (attribute) {
		const unsigned value = attribute.as_uint();
		transformUseTo = value <= 65535 ? static_cast<uint16_t>(value) : 0;
	}
}

#endif

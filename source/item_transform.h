#ifndef RME_ITEM_TRANSFORM_H
#define RME_ITEM_TRANSFORM_H

#include <cerrno>
#include <cctype>
#include <cstdint>
#include <cstdlib>

template <typename Attribute>
void readItemTransformUseTo(const Attribute& attribute, uint16_t& transformUseTo) {
	if (attribute) {
		const char* text = attribute.value();
		while (std::isspace(static_cast<unsigned char>(*text))) {
			++text;
		}
		if (*text == '-') {
			transformUseTo = 0;
			return;
		}
		errno = 0;
		char* end = nullptr;
		const unsigned long value = std::strtoul(text, &end, 10);
		if (end == text || errno == ERANGE || value > 65535) {
			transformUseTo = 0;
			return;
		}
		while (std::isspace(static_cast<unsigned char>(*end))) {
			++end;
		}
		transformUseTo = *end == '\0' ? static_cast<uint16_t>(value) : 0;
	}
}

#endif

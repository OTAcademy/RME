#ifndef RME_SWIMMING_BORDER_H
#define RME_SWIMMING_BORDER_H

#include <cstdint>
#include <array>

inline uint16_t swimmingBorder(uint8_t land, const std::array<uint16_t, 12>& edges)
{
	const uint8_t cardinal = land & 0x5A;
	switch (cardinal) {
	case 0x02: return edges[0];
	case 0x10: return edges[1];
	case 0x40: return edges[2];
	case 0x08: return edges[3];
	case 0x0A: return edges[8];
	case 0x12: return edges[9];
	case 0x48: return edges[10];
	case 0x50: return edges[11];
	case 0:
		switch (land & 0xA5) {
		case 0x01: return edges[4];
		case 0x04: return edges[5];
		case 0x20: return edges[6];
		case 0x80: return edges[7];
		default: return 0;
		}
	default: return 0;
	}
}

#endif

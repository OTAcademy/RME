#include "../source/swimming_border.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

int main()
{
	const std::array<uint16_t, 12> edges = { 7945, 7944, 7943, 7946, 7947, 7948, 7949, 7950, 7951, 7952, 7953, 7954 };
	assert(swimmingBorder(0x02, edges) == 7945);
	assert(swimmingBorder(0x10, edges) == 7944);
	assert(swimmingBorder(0x40, edges) == 7943);
	assert(swimmingBorder(0x08, edges) == 7946);
	assert(swimmingBorder(0x12, edges) == 7952);
	assert(swimmingBorder(0x0A, edges) == 7951);
	assert(swimmingBorder(0x50, edges) == 7954);
	assert(swimmingBorder(0x48, edges) == 7953);
	assert(swimmingBorder(0x01, edges) == 7947);
	assert(swimmingBorder(0x04, edges) == 7948);
	assert(swimmingBorder(0x20, edges) == 7949);
	assert(swimmingBorder(0x80, edges) == 7950);
	assert(swimmingBorder(0, edges) == 0);
	assert(swimmingBorder(0x42, edges) == 0);
	assert(swimmingBorder(0x81, edges) == 0);
	assert(swimmingBorder(0x07, edges) == 7945);
	return 0;
}

#include "data_structure/range_affine_point_get.hpp"
#include "data_structure/range_affine_range_sum.hpp"
#include <cassert>
#include <cstdint>

struct Restricted {
	int value = 0;
	static constexpr unsigned mod() { return 17; }
	unsigned val() const { return unsigned(value); }
	Restricted() = default;
	Restricted(int x) : value((x % 17 + 17) % 17) {}
	Restricted(unsigned) = delete;
	friend Restricted operator+(Restricted a, Restricted b) { return Restricted(a.value + b.value); }
	friend Restricted operator*(Restricted a, Restricted b) { return Restricted(a.value * b.value); }
};

int main() {
	RangeAffinePointGet<Restricted> point(3, Restricted(1));
	RangeAffineRangeSum<Restricted> range(3, Restricted(1));
	point.apply(0, 2, Restricted(3), Restricted(2));
	range.apply(0, 2, Restricted(3), Restricted(2));
	point.apply(1, 3, Restricted(2), Restricted(1));
	range.apply(1, 3, Restricted(2), Restricted(1));
	assert(point[0].value == 5 && point[1].value == 11 && point[2].value == 3);
	for (int i = 0; i < 3; ++i) assert(point[i].value == range[i].value);
	assert(range.all_sum().value == 2 && range.sum(0, 2).value == 16);
	RangeAffinePointGet<std::int16_t> small(3, 2);
	RangeAffineRangeSum<std::int16_t> sums(3, 2);
	small.apply(0, 2, 3, -1);
	sums.apply(0, 2, 3, -1);
	small.apply(1, 3, 2, 1);
	sums.apply(1, 3, 2, 1);
	assert(small[1] == 11 && sums[1] == 11 && sums.all_sum() == 21);
	RangeAffinePointGet<std::uint16_t> points(4, 65535);
	RangeAffineRangeSum<std::uint16_t> total(4, 65535);
	for (int i = 0; i < 2; ++i) {
		points.apply(0, 4, 65535, 1);
		total.apply(0, 4, 65535, 1);
		assert(points[0] == (i ? 65535 : 2));
		assert(total[0] == points[0] && total.all_sum() == (i ? 65532 : 8));
	}
}

#ifndef CP_MATH_PARTITION_NUMBER_HPP
#define CP_MATH_PARTITION_NUMBER_HPP

#include "../fps/fps.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline std::vector<mint> partition_number(int n) {
	assert(0 <= n && n < (1 << 22));
	fps f(n + 1);
	f[0] = 1;
	for (int i = 1; ; ++i) {
		const int j = i * (3 * i - 1) / 2;
		if (j > n) break;
		f[j] = i % 2 ? -1 : 1;
		if (j + i <= n) f[j + i] = f[j];
	}
	return f.inv();
}

#endif

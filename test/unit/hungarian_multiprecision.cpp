#include "graph/hungarian.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cassert>
#include <limits>
#include <vector>

int main() {
	using boost::multiprecision::cpp_int;
	using T = boost::multiprecision::int256_t;
	T x = T(1) << 150;
	std::vector<std::vector<T>> a{{x, 1}, {0, 0}};
	assert(Hungarian<T>(a).cost == 1);
	assert(Hungarian<T>(a, true).cost == x);
	T top = std::numeric_limits<T>::max();
	for (T t : {top, T(-top)}) {
		T d = t < 0 ? 1 : -1;
		a = {{t, t + d}, {t + d, t + d}};
		cpp_int low = cpp_int(t) * 2 + (d < 0 ? -2 : 1);
		assert(Hungarian<cpp_int>(a).cost == low);
		assert(Hungarian<cpp_int>(a, true).cost == low + 1);
	}
	cpp_int b = cpp_int(1) << 300;
	std::vector<std::vector<cpp_int>> square{{0, b, 3 * b}, {0, 2 * b, b}, {0, 2 * b, 4 * b}};
	assert(Hungarian<cpp_int>(square).cost == 2 * b);
	assert(Hungarian<cpp_int>(square, true).cost == 6 * b);
	for (auto &row : square) row.push_back(5 * b);
	assert(Hungarian<cpp_int>(square).cost == 2 * b);
	assert(Hungarian<cpp_int>(square, true).cost == 11 * b);
}

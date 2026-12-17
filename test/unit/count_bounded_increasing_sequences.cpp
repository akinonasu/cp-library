#include "math/count_bounded_increasing_sequences.hpp"
#include <cassert>
#include <climits>
#include <random>

mint naive(const std::vector<int> &lo, const std::vector<int> &hi) {
	if (lo.empty()) return 1;
	const int base = *std::min_element(lo.begin(), lo.end());
	const int width = *std::max_element(hi.begin(), hi.end()) - base;
	if (width <= 0) return 0;
	std::vector<mint> dp(width, 1);
	for (std::size_t i = 0; i < lo.size(); ++i) {
		mint sum = 0;
		for (int j = 0; j < width; ++j) {
			if (lo[i] <= base + j && base + j < hi[i]) sum += dp[j];
			dp[j] = sum;
		}
	}
	return dp.back();
}

int main() {
	assert(count_bounded_increasing_sequences({}, {}) == 1);
	assert(count_bounded_increasing_sequences({1, 4}, {3, 4}) == 0);
	assert(count_bounded_increasing_sequences({3, 0}, {4, 3}) == 0);
	assert(count_bounded_increasing_sequences({0, 1}, {3, 3}) == 5);
	assert(count_bounded_increasing_sequences({INT_MIN, INT_MIN}, {INT_MIN + 2, INT_MIN + 2}) == 3);
	bool caught = false;
	try { (void)count_bounded_increasing_sequences({0}, {}); } catch (const std::invalid_argument &) { caught = true; }
	assert(caught);
	caught = false;
	try { (void)count_bounded_increasing_sequences({INT_MIN}, {INT_MAX}); } catch (const std::length_error &) { caught = true; }
	assert(caught);

	std::mt19937 rng(19334);
	for (int t = 0; t < 1200; ++t) {
		const int n = 1 + rng() % 320, m = 1 + rng() % 360;
		std::vector<int> lo(n), hi(n);
		for (int i = 0; i < n; ++i) {
			const int x = i * m / n;
			lo[i] = int(rng() % (x + 1)) - 70;
			hi[i] = x + 1 + int(rng() % (m - x)) - 70;
		}
		if (t % 3 == 0) {
			std::sort(lo.begin(), lo.end());
			std::sort(hi.begin(), hi.end());
		}
		if (t % 3 == 1) {
			std::fill(lo.begin(), lo.end(), 0);
			std::fill(hi.begin(), hi.end(), m);
		}
		assert(count_bounded_increasing_sequences(lo, hi) == naive(lo, hi));
	}
	for (int n : {1, 2, 31, 32, 33, 63, 64, 65, 1024, 32145}) {
		std::vector<int> lo(n), hi(n);
		mint catalan = 1;
		for (int i = 0; i < n; ++i) {
			hi[i] = i + 1;
			catalan *= mint(4 * i + 2) / (i + 2);
		}
		assert(count_bounded_increasing_sequences(lo, hi) == catalan);
	}
}

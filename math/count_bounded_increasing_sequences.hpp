#ifndef CP_MATH_COUNT_BOUNDED_INCREASING_SEQUENCES_HPP
#define CP_MATH_COUNT_BOUNDED_INCREASING_SEQUENCES_HPP

#include "../components/mint_factorials.hpp"
#include "../components/ntt.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace bounded_increasing_sequences_detail {
class Counter {
	using NTT = fps_detail::NTT;
	using U = NTT::U;
	using Values = NTT::V;
	std::vector<int> lower, upper;
	Values dp, work, kernels[24][2];

	void advance_free(int l, int r, int steps, U *result) {
		const int count = r - l + 1;
		const int length = int(std::bit_ceil(unsigned(count + steps)));
		auto &plan = fps_detail::ntt_plan(length / 2);
		auto &kernel = kernels[std::countr_zero(unsigned(steps))][length > 2 * steps];
		if (int(kernel.size()) != length) {
			kernel.assign(length, 0);
			Values inv(steps + 1);
			mint_detail::factorials(kernel.data(), inv.data(), steps + 1);
			const U factor = NTT::mul(kernel[steps], mint(length).inv().v);
			for (int i = 0; i <= steps; ++i)
				kernel[i] = NTT::mul(factor, NTT::mul(inv[i], inv[steps - i]));
			plan.fft<false>(kernel.data(), length);
		}
		work.assign(dp.begin() + l, dp.begin() + r + 1);
		work.resize(length);
		plan.fft<false>(work.data(), length);
		NTT::product(work.data(), work.data(), kernel.data(), length);
		plan.fft<true>(work.data(), length);
		std::copy_n(work.data(), count + steps, result);
	}
	void advance(int t, int steps, int l, int r) {
		const int end = t + steps;
		if (steps <= 32) {
			for (int i = t + 1; i <= end; ++i) {
				const int last = r;
				if (r < upper[i]) dp[r + 1] = dp[r], ++r;
				for (int j = last; j > l; --j) dp[j] = NTT::add(dp[j], dp[j - 1]);
				l = std::max(l, lower[i]);
			}
			return;
		}
		const int half = steps / 2;
		auto split = [&](int a, int b) {
			advance(t, half, a, b);
			advance(t + half, half, std::max(a, lower[t + half]), std::min(b + half, upper[t + half]));
		};
		const int a = std::max(l, lower[end]), b = std::min(r, upper[end] - steps);
		if (a > b) {
			split(l, r);
			return;
		}
		const int last = std::min(r + steps, upper[end]);
		Values result(last - a + 1);
		advance_free(a, b, steps, result.data());
		if (b < r) {
			split(b + 1, r);
			for (int i = b + 1; i <= last; ++i) result[i - a] = NTT::add(result[i - a], dp[i]);
		}
		if (l < a) {
			split(l, a - 1);
			for (int i = a; i < a + steps; ++i) result[i - a] = NTT::add(result[i - a], dp[i]);
		}
		std::copy(result.begin(), result.end(), dp.begin() + a);
	}
public:
	mint count(const std::vector<int> &lo, const std::vector<int> &hi, int width) {
		const int n = int(lo.size()), end = n + width - 1;
		const int steps = int(std::bit_ceil(unsigned(end)));
		lower.assign(steps + 1, 0);
		upper.assign(steps + 1, 0);
		for (int i = 0; i < n; ++i) {
			lower[i + (lo[i] - lo.front()) + 1] = 1;
			upper[i + (hi[i] - lo.front())] = 1;
		}
		for (int i = 1; i <= end; ++i) {
			lower[i] = lower[i - 1] + 1 - lower[i];
			upper[i] = upper[i - 1] + 1 - upper[i];
		}
		std::fill(lower.begin() + end + 1, lower.end(), width - 1);
		std::fill(upper.begin() + end + 1, upper.end(), width - 1);
		dp.resize(width);
		dp[0] = NTT::one;
		advance(0, steps, 0, 0);
		return mint::word(dp.back());
	}
};
}

[[nodiscard]] inline mint count_bounded_increasing_sequences(std::vector<int> lower, std::vector<int> upper) {
	if (lower.size() != upper.size()) throw std::invalid_argument("bounds size");
	if (lower.empty()) return 1;
	for (std::size_t i = 1; i < lower.size(); ++i) lower[i] = std::max(lower[i], lower[i - 1]);
	for (std::size_t i = upper.size() - 1; i; --i) upper[i - 1] = std::min(upper[i], upper[i - 1]);
	for (std::size_t i = 0; i < lower.size(); ++i) if (lower[i] >= upper[i]) return 0;
	const auto width = std::int64_t(upper.back()) - lower.front();
	if (lower.size() + width - 1 > (1 << 23)) throw std::length_error("bounded increasing sequences");
	return bounded_increasing_sequences_detail::Counter().count(lower, upper, int(width));
}

#endif

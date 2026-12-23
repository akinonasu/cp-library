#ifndef MAX_MIN_CONVOLUTION_LIGHT_HPP
#define MAX_MIN_CONVOLUTION_LIGHT_HPP

#include <algorithm>
#include "../components/assert.hpp"
#include <cmath>
#include <cstdint>
#include <functional>
#include <numeric>
#include <utility>
#include <vector>

#include "../fps/fps_light.hpp"

namespace light_convolution {
namespace max_min_convolution_detail {
template <class T, class Compare>
std::vector<T> multiply(const std::vector<T> &a, const std::vector<T> &b, Compare compare) {
	if (a.empty() || b.empty()) return {};
	assert(a.size() + b.size() - 1 <= std::size_t(1) << 23);
	int n = a.size(), m = b.size(), length = n + m - 1;
	std::vector<T> result(length, a[0]);
	std::vector<std::uint8_t> done(length);
	if (std::min(n, m) <= 32) {
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < m; ++j) {
				T value = compare(a[i], b[j]) ? b[j] : a[i];
				if (!done[i + j] || compare(value, result[i + j])) result[i + j] = value;
				done[i + j] = 1;
			}
		return result;
	}
	auto different = [&](const T &x) { return compare(x, a[0]) || compare(a[0], x); };
	if (std::none_of(a.begin(), a.end(), different) && std::none_of(b.begin(), b.end(), different)) return result;
	std::vector<int> order(n + m), rank(n + m);
	std::iota(order.begin(), order.end(), 0);
	auto value = [&](int i) -> decltype(auto) { return i < n ? a[i] : b[i - n]; };
	std::sort(order.begin(), order.end(), [&](int i, int j) { return compare(value(i), value(j)); });
	for (int k = 0; k < n + m; ++k) rank[order[k]] = k;
	int block = std::max(1, int(std::sqrt(double(n + m) * std::log2(n + m))));
	light_fps active_a(n), active_b(m);
	bool have_a = false, have_b = false;
	int remaining = length;
	for (int first = 0, last; first < n + m && remaining; first = last) {
		last = std::min(n + m, first + block);
		bool tied = !compare(value(order[first]), value(order[last - 1]));
		if (tied)
			while (last < n + m && !compare(value(order[first]), value(order[last]))) ++last;
		for (int k = first; k < last; ++k) {
			int i = order[k];
			if (i < n) active_a[i] = 1, have_a = true;
			else active_b[i - n] = 1, have_b = true;
		}
		if (!have_a || !have_b) continue;
		auto counts = active_a * active_b;
		for (int pos = 0; pos < length; ++pos) if (!done[pos] && counts[pos] != mint(0)) {
			int k = first;
			if (!tied) for (; k < last; ++k) {
				int i = order[k];
				int j = pos - (i < n ? i : i - n);
				if (i < n ? 0 <= j && j < m && rank[n + j] < k : 0 <= j && j < n && rank[j] < k) break;
			}
			result[pos] = value(order[k]);
			done[pos] = 1;
			--remaining;
		}
	}
	return result;
}
}

template <class T>
std::vector<T> max_min_convolution(const std::vector<T> &a, const std::vector<T> &b) {
	return max_min_convolution_detail::multiply(a, b, std::greater<T>{});
}
template <class T>
std::vector<T> min_max_convolution(const std::vector<T> &a, const std::vector<T> &b) {
	return max_min_convolution_detail::multiply(a, b, std::less<T>{});
}

template <class T, class Compare>
std::vector<T> max_min_convolution(const std::vector<T> &a, const std::vector<T> &b, Compare compare) {
	return max_min_convolution_detail::multiply(a, b, [&](const T &x, const T &y) { return compare(y, x); });
}
template <class T, class Compare>
std::vector<T> min_max_convolution(const std::vector<T> &a, const std::vector<T> &b, Compare compare) {
	return max_min_convolution_detail::multiply(a, b, std::move(compare));
}

}

#ifndef CP_MAX_MIN_CONVOLUTION_API
#define CP_MAX_MIN_CONVOLUTION_API 1
using light_convolution::max_min_convolution;
using light_convolution::min_max_convolution;
#endif

#endif

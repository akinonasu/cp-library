#ifndef INVERSION_MERGE_HPP
#define INVERSION_MERGE_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace inversion_detail {
template<class Less, class Equal>
std::pair<std::size_t, bool> scan_monotone(std::size_t n, Less less, Equal equal) {
	if (n == 0) return {0, false};
	std::size_t prefix = 1;
	while (prefix < n && !less(prefix, prefix - 1)) ++prefix;
	if (prefix == n || (prefix > 1 && less(0, prefix - 1))) return {prefix, false};
	for (std::size_t i = 1; i < prefix; ++i) equal(i, i);
	std::size_t start = prefix;
	for (std::size_t i = prefix + 1; i < n; ++i) {
		if (less(i, i - 1)) start = i;
		else if (less(i - 1, i)) return {prefix, false};
		else equal(i, i - start);
	}
	return {prefix, true};
}

template<bool Count, bool CheapCompare, class T, class Less>
std::int64_t merge_sort(std::vector<T> &current, std::vector<T> &buffer, std::size_t prefix, Less less) {
	const auto n = current.size();
	std::int64_t result = 0;
	constexpr std::size_t block = 8;
	for (std::size_t l = prefix / block * block; l < n; l += block) {
		const auto end = std::min(l + block, n);
		for (std::size_t i = std::max(l + 1, prefix); i < end; ++i) {
			T x = current[i];
			std::size_t j = i;
			if constexpr (CheapCompare) {
				while (j > l && less(x, current[j - 1])) current[j] = current[j - 1], --j;
			} else if (i == prefix || less(x, current[i - 1])) {
				j = std::upper_bound(current.begin() + l, current.begin() + i - 1, x, less) - current.begin();
				for (std::size_t k = i; k > j; --k) current[k] = current[k - 1];
			}
			current[j] = x;
			if constexpr (Count) result += static_cast<std::int64_t>(i - j);
		}
	}
	for (std::size_t width = block; width < n; width *= 2) {
		for (std::size_t l = 0; l < n; l += 2 * width) {
			const auto mid = std::min(l + width, n), r = std::min(l + 2 * width, n);
			if (mid == r || r <= prefix || !less(current[mid], current[mid - 1])) {
				std::copy(current.begin() + l, current.begin() + r, buffer.begin() + l);
				continue;
			}
			if ((CheapCompare || width >= 32) && less(current[r - 1], current[l])) {
				if constexpr (Count) result += static_cast<std::int64_t>(mid - l) * (r - mid);
				std::copy(current.begin() + mid, current.begin() + r, buffer.begin() + l);
				std::copy(current.begin() + l, current.begin() + mid, buffer.begin() + (l + r - mid));
				continue;
			}
			std::size_t i = l, j = mid, k = l;
			while (i < mid && j < r) {
				if (less(current[j], current[i])) {
					buffer[k++] = current[j++];
					if constexpr (Count) result += static_cast<std::int64_t>(mid - i);
				} else buffer[k++] = current[i++];
			}
			std::copy(current.begin() + i, current.begin() + mid, buffer.begin() + k);
			std::copy(current.begin() + j, current.begin() + r, buffer.begin() + (k + mid - i));
		}
		current.swap(buffer);
	}
	return result;
}
}

#endif

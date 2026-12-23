#ifndef CP_MATH_SUBSET_SUM_HPP
#define CP_MATH_SUBSET_SUM_HPP

#include <algorithm>
#include <climits>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

class SubsetSum {
	std::vector<int> values_, first_;

public:
	explicit SubsetSum(std::vector<int> values) : values_(std::move(values)) {
		if (values_.size() > INT_MAX) throw std::length_error("too many elements");
		int sum = 0;
		for (int v : values_) {
			if (v < 0) throw std::invalid_argument("negative subset sum element");
			if (v > INT_MAX - sum) throw std::length_error("subset sum too large");
			sum += v;
		}
		first_.assign(std::size_t(sum) + 1, -1);
		first_[0] = 0;
		std::vector<int> previous, current;
		int total = 0, step = 0;
		for (int i = 0; i < int(values_.size()); ++i) {
			const int v = values_[i];
			if (!v) continue;
			total += v;
			if (!step) {
				first_[v] = i + 1;
				previous.push_back(v);
			} else {
				current.clear();
				auto extend = [&](long long x) {
					while (v <= x && x <= total && first_[x] == -1) {
						const int prefix = first_[x - v];
						if (prefix < 0 || prefix > i) break;
						first_[x] = i + 1;
						current.push_back(int(x));
						x += step;
					}
				};
				for (int p : previous) {
					extend(1LL * p + step);
					extend(total - p);
				}
				previous.swap(current);
			}
			step = v;
		}
	}

	[[nodiscard]] int total() const { return int(first_.size() - 1); }
	[[nodiscard]] int first_prefix(int sum) const {
		return 0 <= sum && sum <= total() ? first_[sum] : -1;
	}
	[[nodiscard]] bool contains(int sum) const { return first_prefix(sum) >= 0; }

	[[nodiscard]] std::optional<std::vector<int>> restore(int sum) const {
		if (!contains(sum)) return std::nullopt;
		std::vector<int> indices;
		while (sum) {
			const int i = first_[sum] - 1;
			indices.push_back(i);
			sum -= values_[i];
		}
		std::reverse(indices.begin(), indices.end());
		return indices;
	}
};

#endif

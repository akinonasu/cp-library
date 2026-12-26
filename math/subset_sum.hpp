#ifndef CP_MATH_SUBSET_SUM_HPP
#define CP_MATH_SUBSET_SUM_HPP

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

class SubsetSum {
	struct Prefix24 {
		std::uint8_t lo, mid, hi;
		Prefix24(int x = 0) : lo(x), mid(x >> 8), hi(x >> 16) {}
		operator int() const { return lo | (mid << 8) | (hi << 16); }
	};

	std::vector<int> values_;
	std::variant<std::vector<std::uint8_t>, std::vector<std::uint16_t>,
				 std::vector<Prefix24>, std::vector<int>> first_;
	int positive_ = 0, total_ = 0, stride_ = 1;

	template<class T> void build(int sum) {
		auto &table = first_.emplace<std::vector<T>>(std::size_t(sum) + 1);
		if (!sum) return;
		std::vector<int> previous, current;
		int total = 0, step = 0, missing = 0;
		T *const first = table.data();
		for (int i = 0; i < int(values_.size()); ++i) {
			const int v = values_[i];
			if (!v) continue;
			const int base = total;
			total += v;
			if (!missing) {
				if (v - 1 <= base) {
					if (v == 1) {
						first[total] = i + 1;
					} else {
						std::fill_n(first + base + 1, v, T(i + 1));
					}
					continue;
				}
				previous.clear();
				for (int j = 0; j <= base; ++j) {
					first[v + j] = i + 1;
					previous.push_back(v + j);
				}
				missing = v - base - 1;
			} else {
				current.clear();
				auto extend = [&](unsigned x) {
					do {
						const int prefix = first[x - v];
						if ((!prefix && x != unsigned(v)) || prefix > i) break;
						first[x] = i + 1;
						current.push_back(int(x));
						x += step;
					} while (x <= unsigned(total) && !first[x]);
				};
				for (int p : previous) {
					const unsigned x = unsigned(p) + step;
					const int y = total - p;
					if (x >= unsigned(v) && x <= unsigned(total) && !first[x]) extend(x);
					if (!first[y]) extend(y);
				}
				missing += v - int(current.size());
				previous.swap(current);
			}
			step = v;
		}
	}

public:
	explicit SubsetSum(std::vector<int> values) : values_(std::move(values)) {
		if (values_.size() > INT_MAX) throw std::length_error("too many elements");
		int sum = 0, stride = 0;
		for (int v : values_) {
			if (!v) continue;
			if (v < 0) throw std::invalid_argument("negative subset sum element");
			if (v > INT_MAX - sum) throw std::length_error("subset sum too large");
			sum += v;
			++positive_;
			if (stride != 1 && stride != v) stride = std::gcd(stride, v);
		}
		total_ = sum;
		if (stride > 1) {
			stride_ = stride;
			sum /= stride;
			for (int &v : values_) v /= stride;
		}
		if (values_.size() <= UINT8_MAX) build<std::uint8_t>(sum);
		else if (values_.size() <= UINT16_MAX) build<std::uint16_t>(sum);
		else if (values_.size() <= 0xffffff) build<Prefix24>(sum);
		else build<int>(sum);
	}

	[[nodiscard]] int total() const { return total_; }
	[[nodiscard]] int first_prefix(int sum) const {
		if (sum < 0 || sum > total_) return -1;
		if (!sum) return 0;
		if (stride_ > 1) {
			if (sum % stride_) return -1;
			sum /= stride_;
		}
		const int prefix = std::visit([sum](const auto &table) { return int(table[sum]); }, first_);
		return prefix ? prefix : -1;
	}
	[[nodiscard]] bool contains(int sum) const { return first_prefix(sum) >= 0; }

	[[nodiscard]] std::optional<std::vector<int>> restore(int sum) const {
		if (!contains(sum)) return std::nullopt;
		std::vector<int> indices;
		if (sum == total() && positive_ >= int(values_.size()) - positive_) {
			indices.resize(positive_);
			if (positive_ == int(values_.size())) {
				std::iota(indices.begin(), indices.end(), 0);
			} else {
				for (int i = 0, j = 0; i < int(values_.size()); ++i)
					if (values_[i]) indices[j++] = i;
			}
			return indices;
		}
		if (stride_ > 1) sum /= stride_;
		std::visit([&](const auto &table) {
			while (sum) {
				const int i = int(table[sum]) - 1;
				indices.push_back(i);
				sum -= values_[i];
			}
		}, first_);
		std::reverse(indices.begin(), indices.end());
		return indices;
	}
};

#endif

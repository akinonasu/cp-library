#ifndef SPARSE_MATRIX_HPP
#define SPARSE_MATRIX_HPP

#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

template <class T>
class [[nodiscard, gnu::warn_unused]] SparseMatrix {
	using Entry = std::pair<int, T>;
	int h = 0, w = 0;
	std::vector<int> offset{0};
	std::vector<Entry> entries;

  public:
	using value_type = T;
	using Triplet = std::tuple<int, int, T>;

	SparseMatrix() = default;
	explicit SparseMatrix(int n) : SparseMatrix(n, n) {}
	SparseMatrix(int rows, int cols, const std::vector<Triplet> &values = {}) : h(rows), w(cols) {
		assert(h >= 0 && w >= 0 && values.size() <= std::size_t(std::numeric_limits<int>::max()));
		offset.resize(std::size_t(h) + 1);
		if (values.empty()) return;
		std::vector<int> count(w), by_col(values.size()), order(values.size());
		for (const auto &[i, j, x] : values) {
			assert(0 <= i && i < h && 0 <= j && j < w);
			++offset[i + 1];
			++count[j];
		}
		std::partial_sum(count.begin(), count.end(), count.begin());
		std::partial_sum(offset.begin(), offset.end(), offset.begin());
		for (int k = int(values.size()); k-- > 0;) by_col[--count[std::get<1>(values[k])]] = k;
		auto cursor = offset;
		for (int k : by_col) order[cursor[std::get<0>(values[k])]++] = k;
		for (int i = 0; i < h; ++i) {
			int k = offset[i];
			offset[i] = int(entries.size());
			while (k < offset[i + 1]) {
				int j = std::get<1>(values[order[k]]);
				T v = std::get<2>(values[order[k++]]);
				while (k < offset[i + 1] && std::get<1>(values[order[k]]) == j) v += std::get<2>(values[order[k++]]);
				if (v != T(0)) entries.emplace_back(j, v);
			}
		}
		offset[h] = int(entries.size());
	}
	int rows() const { return h; }
	int cols() const { return w; }
	bool empty() const { return !h || !w; }
	int nnz() const { return int(entries.size()); }
	std::span<const Entry> operator[](int i) const {
		assert(0 <= i && i < h);
		return std::span<const Entry>(entries).subspan(offset[i], offset[i + 1] - offset[i]);
	}
	[[nodiscard]] T operator()(int i, int j) const {
		assert(0 <= j && j < w);
		auto row = (*this)[i];
		auto it = std::lower_bound(row.begin(), row.end(), j, [](const Entry &e, int col) { return e.first < col; });
		return it != row.end() && it->first == j ? it->second : T(0);
	}
	[[nodiscard]] SparseMatrix transpose() const {
		SparseMatrix result(w, h);
		for (const auto &[j, x] : entries) ++result.offset[j + 1];
		std::partial_sum(result.offset.begin(), result.offset.end(), result.offset.begin());
		auto cursor = result.offset;
		result.entries.resize(entries.size());
		for (int i = 0; i < h; ++i) for (const auto &[j, x] : (*this)[i])
			result.entries[cursor[j]++] = {i, x};
		return result;
	}
	[[nodiscard]] std::vector<T> operator*(const std::vector<T> &x) const {
		assert(x.size() == std::size_t(w));
		std::vector<T> y(h, T(0));
		for (int i = 0; i < h; ++i) for (const auto &[j, v] : (*this)[i]) y[i] += v * x[j];
		return y;
	}
	[[nodiscard]] std::vector<T> multiply_transpose(const std::vector<T> &x) const {
		assert(x.size() == std::size_t(h));
		std::vector<T> y(w, T(0));
		for (int i = 0; i < h; ++i) for (const auto &[j, v] : (*this)[i]) y[j] += v * x[i];
		return y;
	}
};

#endif

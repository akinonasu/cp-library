#ifndef MATRIX_TREE_HPP
#define MATRIX_TREE_HPP

#include "../math/mint.hpp"
#include "../components/matrix_block_inverse.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

template <class T = mint>
class MatrixTree {
	using Arithmetic = matrix_detail::GaussianMatrixArithmetic<T>;
	using Ops = std::conditional_t<Arithmetic::modular, matrix_detail::ModularField<T>, matrix_detail::Field<T>>;
	using V = typename Ops::V;

	int n_, stride_;
	std::vector<V> adjacency_;

	static V negative(T w) {
		if constexpr (Arithmetic::modular) return Ops::neg(w.val());
		else return Ops::neg(w);
	}

	void add(int u, int v, V x) {
		auto &a = adjacency_[std::size_t(v) * stride_ + u];
		a = Ops::add(a, x);
	}

	V diagonal(int i, bool toward_root) const {
		const auto *a = adjacency_.data() + (toward_root ? i : std::size_t(i) * stride_);
		const std::size_t step = toward_root ? stride_ : 1;
		if constexpr (Arithmetic::modular) {
			std::uint64_t sum = 0;
			for (int j = 0; j < n_; ++j) sum += a[step * j];
			return Ops::neg(sum % Ops::mod);
		} else {
			V sum = 0;
			for (int j = 0; j < n_; ++j) sum += a[step * j];
			return -sum;
		}
	}

	T cofactor(int root, bool toward_root) {
		assert(0 <= root && root < n_);
		const int d = n_ - 1;
		if (!d) return T(1);
		auto row = [&](int i) { return adjacency_.data() + std::size_t(i) * stride_; };
		for (int i = 0; i < n_; ++i) if (i != root) row(i)[i] = diagonal(i, toward_root);
		if (root != d) {
			std::copy_n(row(d), n_, row(root));
			for (int i = 0; i < d; ++i) row(i)[root] = row(i)[d];
		}
		if constexpr (matrix_detail::integer<T>) {
			for (int i = 1; i < d; ++i) std::copy(row(i), row(i) + d, adjacency_.data() + std::size_t(i) * d);
			adjacency_.resize(std::size_t(d) * d);
			return matrix_detail::integer_determinant(adjacency_, d);
		} else {
			auto result = Arithmetic::template eliminate<Ops>(adjacency_, d, stride_, d, false, 0);
			return int(result.pivots.size()) == d ? T(result.determinant) : T(0);
		}
	}

public:
	explicit MatrixTree(int n) : n_(n) {
		assert(n >= 1);
		stride_ = Arithmetic::modular && n <= std::numeric_limits<int>::max() - 7 ? (n + 7) / 8 * 8 : n;
		adjacency_.assign(std::size_t(n) * stride_, V(0));
	}

	void add_directed_edge(int u, int v, T weight = T(1)) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_);
		if (u != v) add(u, v, negative(weight));
	}

	void add_edge(int u, int v, T weight = T(1)) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_);
		if (u == v) return;
		const V x = negative(weight);
		add(u, v, x);
		add(v, u, x);
	}

	[[nodiscard]] T count(int root = 0, bool toward_root = false) const & {
		return MatrixTree(*this).cofactor(root, toward_root);
	}

	[[nodiscard]] T count(int root = 0, bool toward_root = false) && {
		MatrixTree work(std::move(*this));
		n_ = stride_ = 1;
		return work.cofactor(root, toward_root);
	}
};

#endif

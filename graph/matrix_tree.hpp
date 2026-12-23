#ifndef MATRIX_TREE_HPP
#define MATRIX_TREE_HPP

#include "../math/mint.hpp"
#include "../components/matrix_block_inverse.hpp"
#include "block_cut_tree.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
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
	struct Edge { int u, v; T weight = T(1); };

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

	[[nodiscard]] std::vector<T> count_all(bool toward_root = false) const requires (!matrix_detail::integer<T>) {
		const int d = n_ - 1;
		if (!d) return {T(1)};
		std::vector<V> a(std::size_t(d) * stride_);
		for (int i = 0; i < d; ++i) {
			V *row = a.data() + std::size_t(i) * stride_;
			if (toward_root) std::copy_n(adjacency_.data() + std::size_t(i) * stride_, n_, row);
			else for (int j = 0; j < n_; ++j) row[j] = adjacency_[std::size_t(j) * stride_ + i];
			row[i] = diagonal(i, toward_root);
		}
		auto result = Arithmetic::template eliminate<Ops>(a, d, stride_, n_, false, 0);
		if (int(result.pivots.size()) < d) return std::vector<T>(n_, T(0));
		int free_col = 0;
		while (free_col < d && result.pivots[free_col] == free_col) ++free_col;
		std::vector<V> x(n_, V(0));
		x[free_col] = (d - free_col) % 2 ? Ops::neg(result.determinant) : result.determinant;
		for (int i = free_col - 1; i >= 0; --i) {
			const V *row = a.data() + std::size_t(i) * stride_;
			x[i] = Ops::neg(Ops::dot(row + i + 1, x.data() + i + 1, free_col - i));
		}
		if constexpr (Arithmetic::modular) return std::vector<T>(x.begin(), x.end());
		else return x;
	}

	[[nodiscard]] static T count_undirected(int n, std::span<const Edge> edges) {
		assert(n >= 1 && edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
		if (n == 1) return T(1);
		if (edges.size() < std::size_t(n - 1)) return T(0);
		BlockCutTree blocks(n);
		blocks.edges.reserve(edges.size());
		for (const auto &e : edges) if (e.u != e.v) blocks.add_edge(e.u, e.v);
		blocks.build();
		const int k = blocks.block_count();
		std::vector<int> order{0}, owner(n, -1);
		order.reserve(k);
		for (int i = 0; i < int(order.size()); ++i) {
			int b = order[i];
			for (int v : blocks.group(b)) if (owner[v] == -1) {
				owner[v] = i;
				if (blocks.is_articulation(v))
					for (int c : blocks.tree[blocks.node_id[v]]) if (c != b) order.push_back(c);
			}
		}
		if (int(order.size()) != k) return T(0);
		std::vector<int> head(k, -1), next(edges.size());
		for (int i = int(edges.size()) - 1; i >= 0; --i) {
			const auto &e = edges[i];
			if (e.u == e.v) continue;
			int b = std::max(owner[e.u], owner[e.v]);
			next[i] = head[b];
			head[b] = i;
		}
		T result = 1;
		for (int i = 0; i < k; ++i) {
			auto group = blocks.group(order[i]);
			if (group.size() == 2) {
				T sum = 0;
				for (int j = head[i]; j != -1; j = next[j]) sum += edges[j].weight;
				result *= sum;
				continue;
			}
			int size = int(group.size());
			for (int j = 0; j < size; ++j) owner[group[j]] = j;
			MatrixTree part(size);
			for (int j = head[i]; j != -1; j = next[j]) {
				const auto &e = edges[j];
				part.add_edge(owner[e.u], owner[e.v], e.weight);
			}
			result *= std::move(part).count();
		}
		return result;
	}
};

#endif

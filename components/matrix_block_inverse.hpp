#ifndef MATRIX_BLOCK_INVERSE_HPP
#define MATRIX_BLOCK_INVERSE_HPP

#include "matrix_arithmetic.hpp"
#include "matrix_elimination_modular.hpp"
#include "matrix_core.hpp"

namespace matrix_detail {
template <class T>
struct GaussianMatrixArithmetic {
	static constexpr bool modular = small_modint<T>;
	template <class Ops, bool det_only = false>
	static auto eliminate(vector<typename Ops::V> &a, int h, int stride, int columns, bool reduced, long double eps) {
		if constexpr (modular) if (h >= 32 && columns >= 32) return ModularElimination<Ops>::template run<det_only>(a, h, stride, columns, reduced);
		return matrix_detail::eliminate<Ops, modular>(a, h, stride, columns, reduced, eps);
	}
	template <class F>
	static auto field(vector<T> &a, F &&f) { return matrix_detail::field(a, std::forward<F>(f)); }
};

template <class T>
optional<std::pair<T, vector<T>>> block_inverse(const vector<T> &a, int n, bool adjugate) {
	if (n < 112) return nullopt;
	int h = n / 2, k = n - h;
	for (int i = 0; i < h; ++i) {
		bool row = false, column = false;
		for (int j = 0; j < h; ++j) {
			row |= a[size_t(i) * n + j] != T(0);
			column |= a[size_t(j) * n + i] != T(0);
		}
		if (!row || !column) return nullopt;
	}
	auto extract = [&](int r, int c, int rows, int cols) {
		vector<T> block(size_t(rows) * cols);
		for (int i = 0; i < rows; ++i) std::copy_n(a.data() + size_t(r + i) * n + c, cols, block.data() + size_t(i) * cols);
		return block;
	};
	auto solve = [](vector<T> block, int size, bool adj) {
		if (auto fast = block_inverse(block, size, adj)) return std::move(*fast);
		Matrix<T, GaussianMatrixArithmetic<T>> m;
		m.h = m.w = size;
		m.a = std::move(block);
		auto [det, res] = adj ? m.template gaussian<true>(0) : m.template gaussian<false>(0);
		return std::pair{det, std::move(res.a)};
	};
	auto [da, ai] = solve(extract(0, 0, h, h), h, false);
	if (ai.empty()) return nullopt;
	auto b = extract(0, h, h, k), c = extract(h, 0, k, h), d = extract(h, h, k, k);
	auto v = multiply(c, ai, k, h, h), vb = multiply(v, b, k, h, k);
	for (size_t i = 0; i < d.size(); ++i) d[i] -= vb[i];
	auto [ds, si] = solve(std::move(d), k, adjugate);
	if (si.empty()) return std::pair{T(0), vector<T>{}};
	auto u = multiply(ai, b, h, h, k);
	auto r = multiply(u, si, h, k, k), t = multiply(si, v, k, k, h);
	auto rv = multiply(r, v, h, k, h);
	for (size_t i = 0; i < ai.size(); ++i) ai[i] = (adjugate ? ai[i] * ds : ai[i]) + rv[i];
	vector<T> result(a.size());
	for (int i = 0; i < h; ++i) {
		std::copy_n(ai.data() + size_t(i) * h, h, result.data() + size_t(i) * n);
		for (int j = 0; j < k; ++j) result[size_t(i) * n + h + j] = -r[size_t(i) * k + j];
	}
	for (int i = 0; i < k; ++i) {
		for (int j = 0; j < h; ++j) result[size_t(h + i) * n + j] = -t[size_t(i) * h + j];
		std::copy_n(si.data() + size_t(i) * k, k, result.data() + size_t(h + i) * n + h);
	}
	if (adjugate) for (auto &x : result) x *= da;
	return std::pair{da * ds, std::move(result)};
}

}

#endif

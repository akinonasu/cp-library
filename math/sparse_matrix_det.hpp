#ifndef SPARSE_MATRIX_DET_HPP
#define SPARSE_MATRIX_DET_HPP

#include "sparse_matrix.hpp"
#include "../components/matrix_base_arithmetic.hpp"
#include "../fps/berlekamp_massey.hpp"
#include <cstdint>
#include <optional>
#include <random>

namespace sparse_det_detail {
template <class T>
T peel(const SparseMatrix<T> &a, SparseMatrix<T> &rest) {
	const int n = a.rows();
	if (a.nnz() < n) return T(0);
	const auto b = a.transpose();
	std::vector<int> degree(2 * n), order(2 * n, -1), queue;
	auto edges = [&](int i) { return i < n ? a[i] : b[i - n]; };
	auto opposite = [&](int i, int j) { return i < n ? j + n : j; };
	for (int i = 0; i < 2 * n; ++i) {
		degree[i] = int(edges(i).size());
		if (!degree[i]) return T(0);
		if (degree[i] == 1) queue.push_back(i);
	}
	int used = 0;
	T factor(1);
	while (!queue.empty()) {
		int i = queue.back();
		queue.pop_back();
		if (order[i] >= 0) continue;
		if (!degree[i]) return T(0);
		for (const auto &[col, value] : edges(i)) {
			int j = opposite(i, col);
			if (order[j] >= 0) continue;
			factor *= value;
			order[std::min(i, j)] = used;
			order[std::max(i, j)] = n + used;
			++used;
			for (const auto &[k, x] : edges(j)) {
				int v = opposite(j, k);
				if (order[v] == -1 && --degree[v] == 1) queue.push_back(v);
			}
			break;
		}
	}
	for (int start : {0, n}) {
		int next = start + used;
		for (int i = start; i < start + n; ++i) if (order[i] < 0) order[i] = next++;
	}
	std::vector<typename SparseMatrix<T>::Triplet> values;
	for (int i = 0; i < n; ++i) if (order[i] >= used) {
		for (const auto &[j, x] : a[i]) if (order[n + j] >= n + used)
			values.emplace_back(order[i] - used, order[n + j] - n - used, x);
	}
	for (int i = 0; i < 2 * n; ++i) while (order[i] != i) {
		std::swap(order[i], order[order[i]]);
		factor = -factor;
	}
	rest = SparseMatrix<T>(n - used, n - used, values);
	return factor;
}

template <class T, class Ops>
std::optional<T> wiedemann(const SparseMatrix<T> &a, std::mt19937_64 &rng) {
	using V = typename Ops::V;
	const int n = a.rows();
	const std::uint32_t p = T::mod();
	std::vector<V> x(n), y(n), projection(n), sequence(2 * n);
	std::vector<std::pair<int, V>> nonzero;
	nonzero.reserve(a.nnz());
	std::vector<int> end(n);
	T scale(1);
	auto convert = [](T v) {
		if constexpr (field_detail::small_modint<T>) return V(v.val());
		else return v;
	};
	for (int i = 0; i < n; ++i) {
		T d = T(1 + rng() % (p - 1));
		scale *= d;
		x[i] = V(rng() % p);
		projection[i] = V(rng() % p);
		for (const auto &[j, v] : a[i]) nonzero.emplace_back(j, convert(d * v));
		end[i] = int(nonzero.size());
	}
	for (int step = 0; step < 2 * n; ++step) {
		sequence[step] = Ops::dot(x.data(), projection.data(), n);
		int k = 0;
		for (int i = 0; i < n; ++i) {
			if constexpr (field_detail::small_modint<T>) {
				constexpr int chunk = T::mod() <= (1u << 30) ? 16 : 4;
				std::uint64_t sum = 0;
				while (end[i] - k > chunk) {
					for (int j = 0; j < chunk; ++j, ++k) sum += std::uint64_t(nonzero[k].second) * x[nonzero[k].first];
					sum %= T::mod();
				}
				for (; k < end[i]; ++k) sum += std::uint64_t(nonzero[k].second) * x[nonzero[k].first];
				y[i] = sum % T::mod();
			} else {
				V sum(0);
				for (; k < end[i]; ++k) sum += nonzero[k].second * x[nonzero[k].first];
				y[i] = sum;
			}
		}
		x.swap(y);
	}
	auto recurrence = berlekamp_massey_detail::restore<Ops>(sequence);
	if (!recurrence->empty() && recurrence->back() == V(0)) return T(0);
	if (int(recurrence->size()) < n) return std::nullopt;
	T value = T(recurrence->back()) / scale;
	return n & 1 ? value : -value;
}

template <bool Fallback, class T>
std::optional<T> solve(const SparseMatrix<T> &a, std::uint64_t seed) {
	assert(a.rows() == a.cols() && a.rows() < std::numeric_limits<int>::max() / 2);
	assert(T::mod() > 1);
	SparseMatrix<T> rest;
	T factor = peel(a, rest);
	const int n = rest.rows();
	if (!n) return factor;
	std::mt19937_64 rng(seed);
	using Ops = std::conditional_t<field_detail::small_modint<T>, field_detail::ModularField<T>, field_detail::Field<T>>;
	for (int i = 0; i < (Fallback ? 3 : 1); ++i)
		if (auto v = wiedemann<T, Ops>(rest, rng)) return factor * *v;
	if constexpr (Fallback) {
		std::vector<T> dense(std::size_t(n) * n, T(0));
		for (int i = 0; i < n; ++i)
			for (const auto &[j, x] : rest[i]) dense[std::size_t(i) * n + j] = x;
		auto result = matrix_detail::eliminate<field_detail::Field<T>>(dense, n, n, n, false, 0);
		return int(result.pivots.size()) == n ? factor * result.determinant : T(0);
	}
	return std::nullopt;
}
}

template <class T>
[[nodiscard]] std::optional<T> try_sparse_matrix_det(const SparseMatrix<T> &a, std::uint64_t seed = 0) {
	return sparse_det_detail::solve<false>(a, seed);
}

template <class T>
[[nodiscard]] T sparse_matrix_det(const SparseMatrix<T> &a, std::uint64_t seed = 0) {
	return *sparse_det_detail::solve<true>(a, seed);
}

#endif

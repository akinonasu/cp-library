#ifndef BERLEKAMP_MASSEY_HPP
#define BERLEKAMP_MASSEY_HPP

#include "../components/convolution_mod_backend.hpp"
#include "../components/field_arithmetic.hpp"
#include <algorithm>
#include <array>
#include "../components/assert.hpp"
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <vector>

namespace berlekamp_massey_detail {
template <class Ops, bool Bounded = false>
std::optional<std::vector<typename Ops::V>> restore(const std::vector<typename Ops::V> &sequence,
	std::size_t budget = 0) {
	using V = typename Ops::V;
	const int n = int(sequence.size());
	std::vector<V> reversed(sequence.rbegin(), sequence.rend()), current{V(1)}, previous{V(1)}, saved;
	current.reserve(sequence.size() + 1);
	previous.reserve(sequence.size() + 1);
	saved.reserve(sequence.size() + 1);
	int order = 0, shift = 1;
	V inverse = 1;
	for (int i = 0; i < n; ++i) {
		if constexpr (Bounded) {
			if (current.size() > budget) return std::nullopt;
			budget -= current.size();
		}
		V discrepancy = Ops::dot(current.data(), reversed.data() + n - 1 - i, int(current.size()));
		if (Ops::zero(discrepancy, 0)) {
			++shift;
			continue;
		}
		bool grow = order <= i / 2;
		if (grow) saved.assign(current.begin(), current.end());
		V factor = Ops::neg(Ops::mul(discrepancy, inverse));
		if (current.size() < previous.size() + shift) current.resize(previous.size() + shift);
		Ops::axpy(current.data() + shift, previous.data(), int(previous.size()), factor);
		if (grow) {
			order = i + 1 - order;
			previous.swap(saved);
			inverse = Ops::inv(discrepancy);
			shift = 1;
		} else ++shift;
	}
	current.resize(std::size_t(order) + 1);
	current.erase(current.begin());
	for (auto &x : current) x = Ops::neg(x);
	return current;
}

template<class Ops>
struct DivideAndConquer {
	using V = typename Ops::V;
	using Poly = std::vector<V>;
	using Matrix = std::array<Poly, 4>;
	using Samples = std::array<std::span<const V>, 2>;
	static constexpr int direct_limit = 64;
	int order = 0;

	static void trim(Poly &a) {
		while (!a.empty() && !a.back()) a.pop_back();
	}
	static Poly product(const Poly &a, const Poly &b) {
		if (a.empty() || b.empty()) return {};
		if (std::min(a.size(), b.size()) <= 32) return convolution_mod_detail::naive<Ops::mod>(a, b);
		return convolution_mod<V, convolution_mod_detail::FullBackend>(a, b, Ops::mod);
	}
	static Poly product_sum(const Poly &a, const Poly &b, const Poly &c, const Poly &d) {
		auto x = product(a, b), y = product(c, d);
		if (x.size() < y.size()) x.swap(y);
		for (std::size_t i = 0; i < y.size(); ++i) x[i] = Ops::add(x[i], y[i]);
		return x;
	}
	Matrix direct(const Samples &a, int start, int length) {
		std::array<std::array<V, 2 * direct_limit>, 2> reversed;
		for (int j = 0; j < 2; ++j) std::reverse_copy(a[j].begin(), a[j].end(), reversed[j].begin());
		std::array<std::array<V, direct_limit + 1>, 4> m{};
		m[0][0] = m[3][0] = 1;
		std::array<int, 4> count{1, 0, 0, 1};
		std::array<V, direct_limit + 1> saved;
		for (int i = 0; i < length; ++i) {
			const int offset = length - i - 1;
			V d = Ops::add(Ops::dot(m[0].data(), reversed[0].data() + offset, count[0]),
				Ops::dot(m[1].data(), reversed[1].data() + offset, count[1]));
			const bool grow = d && order <= (start + i) / 2;
			const V neg = Ops::neg(d), inv = grow ? Ops::inv(d) : V(0);
			for (int j = 0; j < 2; ++j) {
				auto &b = m[j + 2];
				int &size = count[j], &b_size = count[j + 2];
				const int old_size = size;
				if (grow) std::copy_n(m[j].begin(), old_size, saved.begin());
				if (d) {
					Ops::axpy(m[j].data(), b.data(), b_size, neg);
					size = std::max(size, b_size);
				}
				if (grow) {
					std::copy_n(saved.begin(), old_size, b.begin() + 1);
					Ops::scale(b.data() + 1, old_size, inv);
					b_size = old_size;
				} else std::move_backward(b.begin(), b.begin() + b_size, b.begin() + b_size + 1);
				if (b_size) ++b_size;
				b[0] = 0;
			}
			if (grow) order = start + i + 1 - order;
		}
		Matrix result;
		for (int j = 0; j < 4; ++j) {
			result[j].assign(m[j].begin(), m[j].begin() + count[j]);
			trim(result[j]);
		}
		return result;
	}
	Matrix block(const Samples &a, int start, int length, bool first_only = false) {
		if (length <= direct_limit) return direct(a, start, length);
		const int left = length / 2, right = length - left;
		auto left_basis = block({a[0].subspan(right, 2 * left), a[1].subspan(right, 2 * left)}, start, left);
		Poly x(a[0].begin() + left, a[0].end()), y(a[1].begin() + left, a[1].end());
		trim(x), trim(y);
		std::array<Poly, 2> a_next;
		for (int row = 0; row < 2; ++row) {
			auto values = product_sum(left_basis[2 * row], x, left_basis[2 * row + 1], y);
			values.resize(left + 2 * right);
			values.erase(values.begin(), values.begin() + left);
			a_next[row] = std::move(values);
		}
		auto right_basis = block({a_next[0], a_next[1]}, start + left, right, first_only);
		Matrix result;
		for (int i = 0; i < (first_only ? 2 : 4); ++i) {
			int row = i / 2, col = i % 2;
			result[i] = product_sum(right_basis[2 * row], left_basis[col], right_basis[2 * row + 1], left_basis[col + 2]);
			trim(result[i]);
		}
		return result;
	}
	Poly run(const Poly &a) {
		const int n = int(a.size());
		Poly x(2 * n), y(2 * n);
		std::copy(a.begin(), a.end(), x.begin() + n);
		std::copy(a.begin(), a.end() - 1, y.begin() + n + 1);
		auto result = block({x, y}, 0, n, true);
		auto &coefficients = result[0];
		coefficients.resize(std::size_t(order) + 1);
		const auto &auxiliary = result[1];
		for (std::size_t i = 0; i < std::min(auxiliary.size(), std::size_t(order)); ++i)
			coefficients[i + 1] = Ops::add(coefficients[i + 1], auxiliary[i]);
		coefficients.erase(coefficients.begin());
		for (auto &v : coefficients) v = Ops::neg(v);
		return std::move(coefficients);
	}
};
}

template <class T>
std::vector<T> berlekamp_massey(const std::vector<T> &sequence) {
	static_assert(!std::is_integral_v<T> && !std::is_same_v<T, __int128_t> && !std::is_same_v<T, __uint128_t>);
	assert(sequence.size() < std::size_t(std::numeric_limits<int>::max()));
	if constexpr (field_detail::small_modint<T>) {
		using Ops = field_detail::ModularField<T>;
		std::vector<std::uint32_t> values(sequence.size());
		for (std::size_t i = 0; i < sequence.size(); ++i) values[i] = sequence[i].val();
		auto coefficients = (1u << 14) < values.size() && values.size() <= (1u << 23)
			? berlekamp_massey_detail::restore<Ops, true>(values, 64 * values.size())
			: berlekamp_massey_detail::restore<Ops>(values);
		if (!coefficients) coefficients = berlekamp_massey_detail::DivideAndConquer<Ops>{}.run(values);
		std::vector<T> result;
		result.reserve(coefficients->size());
		for (auto x : *coefficients) result.push_back(T::raw(x));
		return result;
	} else return *berlekamp_massey_detail::restore<field_detail::Field<T>>(sequence);
}

#endif

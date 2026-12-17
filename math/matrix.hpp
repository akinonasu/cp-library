#ifndef MATRIX_HPP
#define MATRIX_HPP

#include "../components/matrix_block_inverse.hpp"
#include "../components/matrix_power.hpp"

namespace matrix_detail {
template <class T>
struct FastMatrixArithmetic : GaussianMatrixArithmetic<T> {
	using GaussianMatrixArithmetic<T>::modular;
	template <bool det_only = false>
	static auto summary(const vector<T> &a, int h, int w) requires modular {
		auto b = residues(a);
		auto r = GaussianMatrixArithmetic<T>::template eliminate<ModularField<T>, det_only>(b, h, w, w, false, 0);
		return std::pair{T::raw(r.determinant), int(r.pivots.size())};
	}
	template <class Ops>
	static bool hessenberg(vector<typename Ops::V> &a, int n, int k, typename Ops::V inverse, vector<typename Ops::V> &factors) {
		if constexpr (modular) if (n >= 16) {
			factors.resize(n);
			ModularElimination<Ops>::hessenberg(a, n, k, inverse, factors);
			return true;
		}
		return false;
	}

	static vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
		return matrix_detail::multiply(a, b, n, inner, m);
	}
	static optional<std::pair<T, vector<T>>> inverse(const vector<T> &a, int n, bool adjugate) {
		if constexpr (modular) return block_inverse(a, n, adjugate);
		return nullopt;
	}
	static optional<vector<T>> characteristic(const vector<T> &a, int n) {
		if constexpr (small_modint<T>) if constexpr (prime_modulus(T::mod())) {
			if (n >= 32) return FrobeniusPower<T>(a, n).characteristic();
		}
		return nullopt;
	}
	static optional<vector<T>> power(const vector<T> &a, int n, uint64_t k, bool sum = false) {
		if constexpr (small_modint<T>) if (n >= 16) {
			using F = FrobeniusPower<T>;
			if (!sum) if (auto p = F::functional(a, n, k)) return p;
			if constexpr (prime_modulus(T::mod())) if (k >= (sum ? (n < 64 ? 1024 : 64) : 256)) {
				F f(a, n);
				if (sum) return f.template run<F::power_sum>(k, true);
				return f.run(k, true);
			}
		}
		return nullopt;
	}
};
}

#endif

#line 1 "test/hafnian_of_matrix.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/hafnian_of_matrix"
#line 1 "math/hafnian.hpp"



#line 1 "components/square_matrix_view.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "components/square_matrix_view.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace mint_detail { struct Mint; }

namespace matrix_detail {
template <class T>
struct LinearCombination {
	T x, y;
	LinearCombination(T a, T b) : x(a), y(b) {
		if constexpr (std::is_same_v<T, mint_detail::Mint>) {
			if (x.v >= T::mod()) x.v -= T::mod();
			if (y.v >= T::mod()) y.v -= T::mod();
		}
	}
	T operator()(T a, T b) const {
		if constexpr (std::is_same_v<T, mint_detail::Mint>)
			return T::word(T::reduce(std::uint64_t(x.v) * a.v + std::uint64_t(y.v) * b.v));
		else return x * a + y * b;
	}
};

template <class M>
using entry_type = std::remove_cvref_t<decltype(std::declval<const M &>()[0][0])>;

template <class M>
int square_order(const M &a) {
	if constexpr (requires { a.rows(); a.cols(); }) {
		assert(a.rows() == a.cols());
		return a.rows();
	} else {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
#ifndef NDEBUG
		for (const auto &row : a) assert(row.size() == a.size());
#endif
		return int(a.size());
	}
}
}


#line 5 "math/hafnian.hpp"
#include <bit>
#line 7 "math/hafnian.hpp"
#include <vector>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace matrix_detail {
template <int Width, class M>
auto hafnian_dp(const M &a, int n) {
	using T = entry_type<M>;
	using Mask = std::size_t;
	using U = std::uint32_t;
	using W = std::uint64_t;
	const Mask size = Mask(1) << (n / 2);
	std::vector<T> f(size / 2, T(0)), path(size * 2, T(0));
	auto word = [](auto x) { return x.v < x.mod() ? x.v : x.v - x.mod(); };
	alignas(64) U matrix[Width][Width]{};
	if constexpr (Width > 1) {
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < n; ++j) matrix[i][j] = word(a[i][j ^ 1]);
	}
	for (Mask mask = 0; mask + 1 < size; ++mask) {
		const Mask rest = size - 1 - mask, bit = rest & -rest;
		const int k = 2 * std::countr_zero(bit);
		const Mask from = mask & -bit;
		const T c = mask & 1 ? f[mask / 2] : T(mask == 0 ? 1 : 0);
		auto row = [&](Mask b) { return path.data() + 2 * (b + (mask & (b - 1))); };
		if constexpr (Width > 1) {
			constexpr U p = T::mod(), radix = (W(1) << 32) % p;
			constexpr W product = W(p - 1) * (p - 1), folded = UINT32_MAX * (W(radix) + 1);
			static_assert(13 * product <= UINT64_MAX - folded);
			static_assert(11 * product + folded < (W(p) << 34) - W(UINT32_MAX) * p);
			alignas(64) W sums[Width];
			const W v = word(c);
			for (int j = 0; j < Width; ++j) sums[j] = v * matrix[k][j];
			int count = 0;
			for (Mask m = from; m; m &= m - 1) {
				const int i = 2 * std::countr_zero(m);
				const T *dp = row(m & -m);
				const W x = dp[0].v, y = dp[1].v;
				for (int j = 0; j < Width; ++j) sums[j] += x * matrix[i][j] + y * matrix[i + 1][j];
				if (++count == 6) {
					for (auto &z : sums) z = U(z) + (z >> 32) * radix;
					count = 0;
				}
			}
			auto reduce = [](W x) {
				U r = T::reduce(x);
				if (r >= 2 * p) r -= 2 * p;
				return T::word(r < p ? r : r - p);
			};
			f[(mask | bit) / 2] += reduce(sums[k]);
			for (Mask to = rest ^ bit; to; to &= to - 1) {
				const int j = 2 * std::countr_zero(to);
				T *next = row(to & -to);
				next[0] = reduce(sums[j]);
				next[1] = reduce(sums[j + 1]);
			}
		} else {
			f[(mask | bit) / 2] += c * a[k][k + 1];
			for (Mask to = rest ^ bit; to; to &= to - 1) {
				const int j = 2 * std::countr_zero(to);
				T *next = row(to & -to);
				next[0] = c * a[k][j + 1];
				next[1] = c * a[k][j];
			}
			for (Mask m = from; m; m &= m - 1) {
				const int i = 2 * std::countr_zero(m);
				const T *dp = row(m & -m);
				const LinearCombination<T> add(dp[0], dp[1]);
				const T *u = a[i].data(), *v = a[i + 1].data();
				f[(mask | bit) / 2] += add(u[k + 1], v[k + 1]);
				for (Mask to = rest ^ bit; to; to &= to - 1) {
					const int j = 2 * std::countr_zero(to);
					T *next = row(to & -to);
					next[0] += add(u[j + 1], v[j + 1]);
					next[1] += add(u[j], v[j]);
				}
			}
		}
	}
	return f.back();
}
}

template <class M>
[[nodiscard]] auto hafnian(const M &a) {
	using T = matrix_detail::entry_type<M>;
	using Mask = std::size_t;
	const int n = matrix_detail::square_order(a);
	if (n & 1) return T(0);
	if (!n) return T(1);
	if (n == 2) return T(a[0][1]);
	if (n == 4) return T(a[0][1] * a[2][3] + a[0][2] * a[1][3] + a[0][3] * a[1][2]);
	assert(n / 2 < std::numeric_limits<Mask>::digits);
	assert((Mask(1) << (n / 2)) <= std::vector<T>().max_size() / 2);
	if constexpr (std::is_same_v<T, mint_detail::Mint>) {
		if (n <= 16) return matrix_detail::hafnian_dp<1>(a, n);
		if (n <= 32) return matrix_detail::hafnian_dp<32>(a, n);
		if (n <= 40) return matrix_detail::hafnian_dp<40>(a, n);
		if (n <= 64) return matrix_detail::hafnian_dp<64>(a, n);
	}
	return matrix_detail::hafnian_dp<1>(a, n);
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 1 "math/matrix_light.hpp"



#define CP_MATRIX_LIGHT_API 1
#line 1 "components/matrix_core.hpp"



#line 1 "components/matrix_base_arithmetic.hpp"



#line 1 "components/field_base.hpp"



#include <cmath>
#line 6 "components/field_base.hpp"

namespace field_detail {
template <class T>
struct Field {
	using V = T;
	static T add(T a, T b) { return a + b; }
	static T mul(T a, T b) { return a * b; }
	static T neg(T a) { return -a; }
	static T inv(T a) { return T(1) / a; }
	static bool zero(T a, long double eps) {
		if constexpr (std::is_floating_point_v<T>) return std::abs(a) <= eps;
		else { (void)eps; return a == T(0); }
	}
	static bool better(T a, T b) {
		if constexpr (std::is_floating_point_v<T>) return std::abs(a) > std::abs(b);
		else { (void)a; (void)b; return false; }
	}
	static T dot(const T *a, const T *b, int n) {
		T result = 0;
		for (int i = 0; i < n; ++i) result += a[i] * b[i];
		return result;
	}
	static void scale(T *a, int n, T x) { for (int i = 0; i < n; ++i) a[i] *= x; }
	static void axpy(T *a, const T *b, int n, T x) { for (int i = 0; i < n; ++i) a[i] += x * b[i]; }
};

}


#line 5 "components/matrix_base_arithmetic.hpp"
#include <algorithm>
#line 13 "components/matrix_base_arithmetic.hpp"

namespace mint_detail { struct Mint; }
namespace matrix_detail {
using std::min, std::int64_t, std::size_t, std::vector, std::int32_t, std::uint32_t, std::uint64_t;

template <class T>
inline constexpr bool integer = std::is_integral_v<T> || std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;

using field_detail::Field;

template <class Ops>
struct Elimination {
	vector<int> pivots;
	typename Ops::V determinant = 1;
};

template <class Ops, bool exact = false>
Elimination<Ops> eliminate(vector<typename Ops::V> &a, int h, int stride, int columns, bool reduced, long double eps) {
	using V = typename Ops::V;
	Elimination<Ops> result;
	result.pivots.reserve(min(h, columns));
	int rank = 0;
	for (int col = 0; col < columns && rank < h; ++col) {
		int p = -1;
		for (int i = rank; i < h; ++i) {
			V x = a[size_t(i) * stride + col];
			if (!Ops::zero(x, eps) && (p < 0 || Ops::better(x, a[size_t(p) * stride + col]))) {
				p = i;
				if constexpr (!std::is_floating_point_v<V>) break;
			}
		}
		if (p < 0) continue;
		V *row = a.data() + size_t(rank) * stride;
		if (p != rank) {
			std::swap_ranges(row, row + stride, a.data() + size_t(p) * stride);
			result.determinant = Ops::neg(result.determinant);
		}
		result.determinant = Ops::mul(result.determinant, row[col]);
		Ops::scale(row + col + 1, stride - col - 1, Ops::inv(row[col]));
		row[col] = V(1);
		for (int i = rank + 1; i < h; ++i) {
			V *dst = a.data() + size_t(i) * stride;
			V x = dst[col];
			if (!Ops::zero(x, eps)) Ops::axpy(dst + col + 1, row + col + 1, stride - col - 1, Ops::neg(x));
			dst[col] = V(0);
		}
		result.pivots.push_back(col);
		++rank;
	}
	bool full = exact && rank == columns;
	if (reduced) for (int k = rank - 1; k >= 0; --k) {
		int col = result.pivots[k], start = full ? columns : col + 1;
		const V *row = a.data() + size_t(k) * stride;
		for (int i = 0; i < k; ++i) {
			V *dst = a.data() + size_t(i) * stride;
			V x = dst[col];
			if (!Ops::zero(x, eps) && (!full || start < stride)) Ops::axpy(dst + start, row + start, stride - start, Ops::neg(x));
			dst[col] = V(0);
		}
	}
	return result;
}

template <class T>
[[gnu::noinline]] T integer_determinant(const vector<T> &a, int n) {
	static_assert(std::numeric_limits<T>::is_signed);
	using W = __int128_t;
	vector<W> work(a.begin(), a.end());
	W previous = 1, sign = 1;
	if (!n) return T(1);
	for (int k = 0; k + 1 < n; ++k) {
		auto row = [&](int i) { return work.data() + size_t(i) * n; };
		int pivot = k;
		while (pivot < n && !row(pivot)[k]) ++pivot;
		if (pivot == n) return T(0);
		auto *top = row(k);
		if (pivot != k) {
			std::swap_ranges(top + k, top + n, row(pivot) + k);
			sign = -sign;
		}
		for (int i = k + 1; i < n; ++i) {
			auto *dst = row(i);
			for (int j = k + 1; j < n; ++j) {
				W value = dst[j] * top[k] - dst[k] * top[j];
				assert(value % previous == 0);
				dst[j] = value / previous;
			}
		}
		previous = top[k];
	}
	W result = sign * work.back();
	assert(result >= std::numeric_limits<T>::lowest() && result <= std::numeric_limits<T>::max());
	return T(result);
}

template <class T>
vector<T> basic_multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
	vector<T> c(size_t(n) * m, T(0));
	if (!m || !inner) return c;
	if constexpr (std::is_same_v<T, mint_detail::Mint>) if (m == 1) {
		for (int i = 0; i < n; ++i) {
			__uint128_t sum = 0;
			for (int k = 0; k < inner; ++k) sum += uint64_t(a[size_t(i) * inner + k].v) * b[k].v;
			c[i] = T::word(T::reduce(sum % T::mod()));
		}
		return c;
	}
	for (int i = 0; i < n; ++i) for (int k = 0; k < inner; ++k) {
		const T &x = a[size_t(i) * inner + k];
		for (int j = 0; j < m; ++j) c[size_t(i) * m + j] += x * b[size_t(k) * m + j];
	}
	return c;
}
}


#line 1 "components/matrix_series.hpp"



#line 6 "components/matrix_series.hpp"

namespace matrix_detail {
template <class M>
M binary_sum(const M &a, std::uint64_t k) {
	if (!k) return M(a.rows());
	M sum = M::identity(a.rows());
	if (k == 1) return sum;
	sum += a;
	if (k == 2) return sum;
	M power = a * a;
	auto bit = std::bit_floor(k) >> 1;
	if (k & bit) {
		sum += power;
		if (bit == 1) return sum;
		power *= a;
	}
	for (bit >>= 1; bit > 1; bit >>= 1) {
		sum += power * sum;
		power *= power;
		if (k & bit) {
			sum += power;
			power *= a;
		}
	}
	if (k & 1) sum += power * (sum + power);
	else sum += power * sum;
	return sum;
}
}


#line 10 "components/matrix_core.hpp"
#include <initializer_list>
#line 12 "components/matrix_core.hpp"
#include <optional>
#include <span>
#line 17 "components/matrix_core.hpp"

template <class T>
struct LinearSolution {
	std::vector<T> particular;
	std::vector<std::vector<T>> basis;
};

namespace matrix_detail {
template <class T>
std::optional<std::pair<T, std::vector<T>>> block_inverse(const std::vector<T> &a, int n, bool adjugate);

template <class T> struct FastMatrixArithmetic;
template <class T> struct PlainMatrixArithmetic;
#ifdef CP_MATRIX_LIGHT_API
template <class T> using DefaultMatrixArithmetic = PlainMatrixArithmetic<T>;
#else
template <class T> using DefaultMatrixArithmetic = FastMatrixArithmetic<T>;
#endif
}

template <class T, class Arithmetic = matrix_detail::DefaultMatrixArithmetic<T>>
class [[nodiscard, gnu::warn_unused]] Matrix {
	static_assert(!std::is_same_v<T, bool>);
	using Eps = long double;
	using Vec = std::vector<T>;
	using Echelon = std::pair<Matrix, std::vector<int>>;
	friend std::optional<std::pair<T, Vec>> matrix_detail::block_inverse<T>(const Vec &, int, bool);
	int h = 0, w = 0;
	Vec a;
	Matrix(Vec &&values, int rows, int cols) : h(rows), w(cols), a(std::move(values)) {}
	std::pair<T, std::vector<int>> reduce(int columns, bool reduced, Eps eps) {
		assert(eps >= 0);
		return Arithmetic::field(a, [&]<class Ops>(auto &work) {
			auto res = [&] {
				if constexpr (requires { Arithmetic::template eliminate<Ops>(work, h, w, columns, reduced, eps); })
					return Arithmetic::template eliminate<Ops>(work, h, w, columns, reduced, eps);
				else return matrix_detail::eliminate<Ops, Arithmetic::modular>(work, h, w, columns, reduced, eps);
			}();
			return std::pair{T(res.determinant), std::move(res.pivots)};
		});
	}
	static std::vector<Vec> nullspace(const Matrix &r, const std::vector<int> &piv, int vars) {
		std::vector<bool> pivot(vars);
		for (int p : piv) pivot[p] = true;
		std::vector<Vec> basis;
		basis.reserve(vars - piv.size());
		for (int col = 0; col < vars; ++col) if (!pivot[col]) {
			Vec v(vars, T(0));
			v[col] = T{1};
			for (int i = 0; i < int(piv.size()); ++i) v[piv[i]] = -r(i, col);
			basis.push_back(std::move(v));
		}
		return basis;
	}
	Matrix augment() const {
		static_assert(!matrix_detail::integer<T>);
		assert(h == w && w <= std::numeric_limits<int>::max() / 2);
		Matrix work(h, w * 2);
		for (int i = 0; i < h; ++i) {
			std::ranges::copy((*this)[i], work[i].begin());
			work(i, w + i) = T{1};
		}
		return work;
	}

	template <bool det_only = false>
	std::pair<T, int> summary(Eps eps) const {
		assert(eps >= 0);
		if constexpr (requires { Arithmetic::template summary<det_only>(a, h, w); })
			return Arithmetic::template summary<det_only>(a, h, w);
		else if constexpr (requires { Arithmetic::summary(a, h, w); }) return Arithmetic::summary(a, h, w);
		else {
			auto [d, piv] = Matrix(*this).reduce(w, false, eps);
			return {d, int(piv.size())};
		}
	}
	Echelon echelon(bool reduced, Eps eps) const {
		Matrix work = *this;
		auto piv = work.reduce(w, reduced, eps).second;
		return {std::move(work), std::move(piv)};
	}

  public:
	using value_type = T;
	using Solution = LinearSolution<T>;
	static constexpr Eps default_epsilon = std::is_floating_point_v<T> ? 1e-12L : 0;
	Matrix() = default;
	explicit Matrix(int n) : Matrix(n, n) {}
	Matrix(int rows, int columns, T value = T(0)) : h(rows), w(columns) {
		assert(rows >= 0 && columns >= 0);
		a.assign(std::size_t(h) * w, value);
	}
	Matrix(std::initializer_list<std::initializer_list<T>> values) : Matrix(int(values.size()), values.size() ? int(values.begin()->size()) : 0) {
		int i = 0;
		for (const auto &row : values) {
			assert(int(row.size()) == w);
			std::ranges::copy(row, (*this)[i++].begin());
		}
	}
	[[nodiscard]] explicit Matrix(const std::vector<Vec> &values) : Matrix(int(values.size()), values.empty() ? 0 : int(values[0].size())) {
		for (int i = 0; i < h; ++i) {
			assert(int(values[i].size()) == w);
			std::ranges::copy(values[i], (*this)[i].begin());
		}
	}
	Matrix(const Matrix &) = default;
	Matrix &operator=(const Matrix &) = default;
	Matrix(Matrix &&other) noexcept { swap(other); }
	Matrix &operator=(Matrix &&other) noexcept {
		if (this != &other) { Matrix next(std::move(other)); swap(next); }
		return *this;
	}
	void swap(Matrix &other) noexcept { std::swap(h, other.h); std::swap(w, other.w); a.swap(other.a); }
	[[nodiscard]] int rows() const { return h; }
	[[nodiscard]] int cols() const { return w; }
	[[nodiscard]] bool empty() const { return !h || !w; }
	[[nodiscard]] T *data() { return a.data(); }
	[[nodiscard]] const T *data() const { return a.data(); }
	[[nodiscard]] std::span<T> operator[](int i) { assert(0 <= i && i < h); return std::span(a).subspan(std::size_t(i) * w, w); }
	[[nodiscard]] std::span<const T> operator[](int i) const { assert(0 <= i && i < h); return std::span(a).subspan(std::size_t(i) * w, w); }
	[[nodiscard]] T &operator()(int i, int j) { assert(0 <= j && j < w); return (*this)[i][j]; }
	[[nodiscard]] const T &operator()(int i, int j) const { assert(0 <= j && j < w); return (*this)[i][j]; }
	[[nodiscard]] bool operator==(const Matrix &) const = default;
	static Matrix identity(int n) {
		Matrix res(n);
		for (int i = 0; i < n; ++i) res(i, i) = T{1};
		return res;
	}
	void fill(T value) { std::fill(a.begin(), a.end(), value); }
	Matrix transpose() const {
		Matrix res(w, h);
		for (int i = 0; i < h; i += 32) for (int j = 0; j < w; j += 32)
			for (int x = i; x < std::min(h, i + 32); ++x) for (int y = j; y < std::min(w, j + 32); ++y) res(y, x) = (*this)(x, y);
		return res;
	}
	Matrix submatrix(int row_l, int row_r, int col_l, int col_r) const {
		assert(0 <= row_l && row_l <= row_r && row_r <= h && 0 <= col_l && col_l <= col_r && col_r <= w);
		Matrix res(row_r - row_l, col_r - col_l);
		for (int i = row_l; i < row_r; ++i) std::copy((*this)[i].begin() + col_l, (*this)[i].begin() + col_r, res[i - row_l].begin());
		return res;
	}
	Matrix operator-() const { Matrix res = *this; for (auto &x : res.a) x = -x; return res; }
	Matrix &operator+=(const Matrix &b) { assert(h == b.h && w == b.w); for (std::size_t i = 0; i < a.size(); ++i) a[i] += b.a[i]; return *this; }
	Matrix &operator-=(const Matrix &b) { assert(h == b.h && w == b.w); for (std::size_t i = 0; i < a.size(); ++i) a[i] -= b.a[i]; return *this; }
	Matrix &operator*=(const Matrix &b) { return *this = *this * b; }
	Matrix &operator*=(T x) { for (auto &v : a) v *= x; return *this; }
	Matrix &operator/=(T x) { static_assert(!matrix_detail::integer<T>); assert(x != T(0)); return *this *= T{1} / x; }
	friend Matrix operator+(Matrix a, const Matrix &b) { a += b; return a; }
	friend Matrix operator-(Matrix a, const Matrix &b) { a -= b; return a; }
	friend Matrix operator*(const Matrix &a, const Matrix &b) {
		assert(a.w == b.h);
		return Matrix(Arithmetic::multiply(a.a, b.a, a.h, a.w, b.w), a.h, b.w);
	}
	friend Matrix operator*(Matrix a, T x) { a *= x; return a; }
	friend Matrix operator*(T x, Matrix a) { a *= x; return a; }
	friend Matrix operator/(Matrix a, T x) { a /= x; return a; }
	[[nodiscard]] Vec operator*(const Vec &v) const {
		assert(int(v.size()) == w);
		return Arithmetic::multiply(a, v, h, w, 1);
	}
	Matrix pow(std::uint64_t k) const {
		assert(h == w);
		if (!k) return identity(h);
		if (k == 1) return *this;
		if (auto power = Arithmetic::power(a, h, k)) return Matrix(std::move(*power), h, h);
		Matrix x = *this;
		for (; !(k & 1); k >>= 1) x *= x;
		if (k == 1) return x;
		Matrix res = x;
		for (k >>= 1; k; k >>= 1) {
			x *= x;
			if (k & 1) res *= x;
		}
		return res;
	}
	Matrix pow_sum(std::uint64_t k) const {
		assert(h == w);
		if (auto sum = Arithmetic::power(a, h, k, true)) return Matrix(std::move(*sum), h, h);
		return matrix_detail::binary_sum(*this, k);
	}
	template <class Normalize>
	Matrix pow(std::uint64_t exponent, Normalize normalize) const {
		assert(h == w);
		Matrix res = identity(h), x = *this;
		normalize(res);
		normalize(x);
		while (exponent) {
			if (exponent & 1) {
				res *= x;
				normalize(res);
			}
			exponent >>= 1;
			if (exponent) {
				x *= x;
				normalize(x);
			}
		}
		return res;
	}
	[[nodiscard]] T trace() const { assert(h == w); T res = T(0); for (int i = 0; i < h; ++i) res += (*this)(i, i); return res; }
	[[nodiscard]] T det(Eps eps = default_epsilon) const {
		assert(h == w);
		if constexpr (matrix_detail::integer<T>) {
			return matrix_detail::integer_determinant(a, h);
		} else {
			auto [value, r] = summary<true>(eps);
			return r == h ? value : T(0);
		}
	}
	[[nodiscard]] int rank(Eps eps = default_epsilon) const { return summary(eps).second; }
	[[nodiscard]] Echelon row_echelon(Eps eps = default_epsilon) const { return echelon(false, eps); }
	[[nodiscard]] Echelon rref(Eps eps = default_epsilon) const { return echelon(true, eps); }

	[[nodiscard]] std::optional<Matrix> inverse(Eps eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::inverse(a, h, false); }) if (auto fast = Arithmetic::inverse(a, h, false)) {
			if (fast->second.empty()) return std::nullopt;
			return Matrix(std::move(fast->second), h, h);
		}
		auto res = gaussian<false>(eps).second;
		if (res.h != h) return std::nullopt;
		return res;
	}
	[[nodiscard]] std::vector<Vec> kernel(Eps eps = default_epsilon) const {
		auto [work, piv] = rref(eps);
		return nullspace(work, piv, w);
	}
	[[nodiscard]] std::optional<Solution> solve(const Vec &b, Eps eps = default_epsilon) const {
		assert(int(b.size()) == h && w < std::numeric_limits<int>::max());
		Matrix work(h, w + 1);
		for (int i = 0; i < h; ++i) {
			std::ranges::copy((*this)[i], work[i].begin());
			work(i, w) = b[i];
		}
		auto piv = work.reduce(w, true, eps).second;
		for (int i = int(piv.size()); i < h; ++i) if (!matrix_detail::Field<T>::zero(work(i, w), eps)) return std::nullopt;
		Solution res{Vec(w, T(0)), nullspace(work, piv, w)};
		for (int i = 0; i < int(piv.size()); ++i) res.particular[piv[i]] = work(i, w);
		return res;
	}
	[[nodiscard]] Vec characteristic_polynomial(Eps eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::characteristic(a, h); })
			if (auto res = Arithmetic::characteristic(a, h)) return std::move(*res);
		auto work = a;
		return Arithmetic::field(work, [&]<class Ops>(auto &b) {
			using V = typename Ops::V;
			auto at = [&](int i, int j) -> V& { return b[std::size_t(i) * w + j]; };
			std::vector<V> factors(Arithmetic::modular ? h : 0);
			for (int k = 1; k < h; ++k) {
				int pivot = -1;
				for (int i = k; i < h; ++i) if (!Ops::zero(at(i, k - 1), eps)
					&& (pivot < 0 || Ops::better(at(i, k - 1), at(pivot, k - 1)))) pivot = i;
				if (pivot < 0) continue;
				if (pivot != k) {
					for (int j = 0; j < w; ++j) std::swap(at(k, j), at(pivot, j));
					for (int i = 0; i < h; ++i) std::swap(at(i, k), at(i, pivot));
				}
				V inverse = Ops::inv(at(k, k - 1));
				[[maybe_unused]] bool any = false;
				for (int i = k + 1; i < h; ++i) {
					V factor = Ops::mul(at(i, k - 1), inverse);
					if constexpr (Arithmetic::modular) factors[i] = factor;
					if (Ops::zero(factor, eps)) continue;
					any = true;
					Ops::axpy(b.data() + std::size_t(i) * w + k, b.data() + std::size_t(k) * w + k, w - k, Ops::neg(factor));
					at(i, k - 1) = V(0);
					if constexpr (!Arithmetic::modular)
						for (int j = 0; j < h; ++j) at(j, k) = Ops::add(at(j, k), Ops::mul(factor, at(j, i)));
				}
				if constexpr (Arithmetic::modular) if (any)
					for (int j = 0; j < h; ++j)
						at(j, k) = Ops::add(at(j, k), Ops::dot(&at(j, k) + 1, factors.data() + k + 1, h - k - 1));
			}
			std::vector<std::vector<V>> p(h + 1);
			p[0] = {V(1)};
			for (int n = 1; n <= h; ++n) {
				p[n].assign(n + 1, V(0));
				std::ranges::copy(p[n - 1], p[n].begin() + 1);
				Ops::axpy(p[n].data(), p[n - 1].data(), n, Ops::neg(at(n - 1, n - 1)));
				V product = 1;
				for (int i = n - 2; i >= 0; --i) {
					product = Ops::mul(product, at(i + 1, i));
					V factor = Ops::mul(product, at(i, n - 1));
					Ops::axpy(p[n].data(), p[i].data(), i + 1, Ops::neg(factor));
				}
			}
			Vec res(h + 1);
			for (int i = 0; i <= h; ++i) res[i] = T(p[h][i]);
			return res;
		});
	}
	Matrix adjugate(Eps eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::inverse(a, h, true); }) if (auto fast = Arithmetic::inverse(a, h, true)) {
			return Matrix(std::move(fast->second), h, h);
		}
		return gaussian<true>(eps).second;
	}
  private:
	template <bool Adj>
	std::pair<T, Matrix> gaussian(Eps eps) const {
		auto work = augment();
		auto [det, piv] = work.reduce(w, true, eps);
		if (int(piv.size()) == h) {
			auto res = work.submatrix(0, h, w, w * 2);
			if constexpr (Adj) res *= det;
			return {det, std::move(res)};
		}
		if constexpr (!Adj) return {T(0), Matrix()};
		else {
			Matrix res(h);
			if (int(piv.size()) + 1 == h) {
				int col = 0;
				while (col < h - 1 && piv[col] == col) ++col;
				if ((h - 1 - col) & 1) det = -det;
				for (int i = 0; i < h; ++i) {
					T x = i == col ? det : -work(i - (i > col), col) * det;
					for (int j = 0; j < w; ++j) res(i, j) = x * work(h - 1, w + j);
				}
			}
			return {T(0), std::move(res)};
		}
	}
};


#line 6 "math/matrix_light.hpp"

namespace matrix_detail {
template <class T>
struct PlainMatrixArithmetic {
	static constexpr bool modular = false;
	template <class F>
	static auto field(vector<T> &a, F &&f) {
		static_assert(!integer<T>);
		return f.template operator()<Field<T>>(a);
	}
	static vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
		if constexpr (std::is_same_v<T, mint_detail::Mint>) if (m >= 8 && inner >= 4) {
			constexpr uint64_t residue = (uint64_t(1) << 32) % T::mod();
			constexpr uint64_t limit = 2 * T::mod() - 1;
			static_assert(4 * limit * limit <= UINT64_MAX - UINT32_MAX * (residue + 1));
			static_assert(residue + 1 < T::mod());
			vector<T> c(size_t(n) * m);
			for (int i = 0; i < n; ++i) for (int j = 0; j < m;) {
				int width = std::min(32, m - j);
				uint64_t sums[32]{};
				for (int k = 0; k < inner;) {
					int end = k + std::min(4, inner - k);
					for (; k < end; ++k) {
						uint64_t x = a[size_t(i) * inner + k].v;
						const T *row = b.data() + size_t(k) * m + j;
						for (int t = 0; t < width; ++t) sums[t] += x * row[t].v;
					}
					for (int t = 0; t < width; ++t) sums[t] = (sums[t] >> 32) * residue + uint32_t(sums[t]);
				}
				for (int t = 0; t < width; ++t) c[size_t(i) * m + j + t] = T::word(T::reduce(sums[t]));
				j += width;
			}
			return c;
		}
		return basic_multiply(a, b, n, inner, m);
	}
	static std::optional<vector<T>> power(const vector<T> &, int, uint64_t, bool = false) { return std::nullopt; }
};
}

template <class T>
using LightMatrix = Matrix<T, matrix_detail::PlainMatrixArithmetic<T>>;


#line 1 "math/mint.hpp"


#line 5 "math/mint.hpp"
#include <istream>
#include <ostream>
#line 8 "math/mint.hpp"

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace mint_detail {
template <class I>
constexpr bool mint_integral = std::is_integral_v<I>
#if defined(__SIZEOF_INT128__)
							   || std::is_same_v<I, __int128> || std::is_same_v<I, unsigned __int128>
#endif
	;
struct [[gnu::warn_unused]] Mint {
	using mint = Mint;
	unsigned v = 0;
	[[nodiscard]] static constexpr unsigned mod() { return 998244353; }
	[[nodiscard, gnu::always_inline]] static unsigned reduce(unsigned long long x) {
		return (x + (unsigned long long)(unsigned(x) * 998244351u) * mod()) >> 32;
	}
	[[gnu::always_inline]] Mint() = default;
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	Mint(I x) {
		long long r = x % (long long)mod();
		if (r < 0) r += mod();
		v = reduce((unsigned long long)r * 932051910);
	}
	[[nodiscard, gnu::always_inline]] static Mint raw(unsigned x) {
		return word(reduce((unsigned long long)x * 932051910));
	}
	[[nodiscard, gnu::always_inline]] static Mint word(unsigned x) {
		Mint a;
		a.v = x;
		return a;
	}
	[[nodiscard, gnu::always_inline]] unsigned val() const {
		unsigned r = reduce(v);
		return r < mod() ? r : r - mod();
	}
	friend std::istream &operator>>(std::istream &is, Mint &x) {
		long long value;
		if (is >> value) x = Mint(value);
		return is;
	}
	friend std::ostream &operator<<(std::ostream &os, const Mint &x) {
		return os << x.val();
	}
	[[gnu::always_inline]] Mint &operator+=(Mint b) {
		v += b.v;
		if (v >= 2 * mod()) v -= 2 * mod();
		return *this;
	}
	[[gnu::always_inline]] Mint &operator-=(Mint b) {
		v -= b.v;
		if (v >> 31) v += 2 * mod();
		return *this;
	}
	[[gnu::always_inline]] Mint &operator*=(Mint b) {
		v = reduce((unsigned long long)v * b.v);
		return *this;
	}
	Mint &operator/=(Mint b) { return *this *= b.inv(); }
	Mint &operator++() { return *this += 1; }
	Mint &operator--() { return *this -= 1; }
	Mint operator++(int) {
		Mint a = *this;
		++*this;
		return a;
	}
	Mint operator--(int) {
		Mint a = *this;
		--*this;
		return a;
	}
	[[nodiscard, gnu::always_inline]] Mint operator+() const { return *this; }
	[[nodiscard, gnu::always_inline]] Mint operator-() const { return word(v ? 2 * mod() - v : 0); }
	[[nodiscard, gnu::always_inline]] Mint operator+(Mint b) const { return Mint(*this) += b; }
	[[nodiscard, gnu::always_inline]] Mint operator-(Mint b) const { return Mint(*this) -= b; }
	[[nodiscard, gnu::always_inline]] Mint operator*(Mint b) const { return Mint(*this) *= b; }
	[[nodiscard]] Mint operator/(Mint b) const { return Mint(*this) /= b; }
	[[nodiscard, gnu::always_inline]] bool operator==(Mint b) const { return (v < mod() ? v : v - mod()) == (b.v < mod() ? b.v : b.v - mod()); }
	[[nodiscard, gnu::always_inline]] bool operator!=(Mint b) const { return !(*this == b); }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator+(I a, Mint b) { return Mint(a) + b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator-(I a, Mint b) { return Mint(a) - b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator*(I a, Mint b) { return Mint(a) * b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator/(I a, Mint b) { return Mint(a) / b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator==(I a, Mint b) { return Mint(a) == b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator!=(I a, Mint b) { return Mint(a) != b; }
	[[nodiscard]] Mint pow(long long n) const {
		if (!n) return 1;
		unsigned long long k = n;
		Mint r(1), a = *this;
		if (n < 0) a = inv(), k = -k;
		for (; k > 1; k >>= 1, a *= a)
			if (k & 1) r *= a;
		return r * a;
	}
	[[nodiscard, gnu::noinline]] Mint inv() const {
		assert(*this != Mint(0));
		Mint a2 = *this * *this, a3 = a2 * *this;
		Mint a7 = a3 * a3 * *this;
		Mint a31 = a7;
		for (int i = 0; i < 2; ++i) a31 *= a31;
		a31 *= a3;
		Mint r = a7;
		for (int i = 0; i < 3; ++i) r *= r;
		r *= a3;
		r *= r;
		for (int j = 0; j < 4; ++j) {
			for (int i = 0; i < 5; ++i) r *= r;
			r *= a31;
		}
		for (int i = 0; i < 3; ++i) r *= r;
		return r * a7;
	}
};
} // namespace mint_detail

using mint = mint_detail::Mint;
using fps_mint = mint;

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 5 "test/hafnian_of_matrix.test.cpp"
#include <cstdio>

int main() {
	int n;
	if (std::scanf("%d", &n) != 1) return 0;
	Matrix<mint> a(n);
	for (int i = 0; i < n * n; ++i) {
		unsigned x;
		if (std::scanf("%u", &x) != 1) return 0;
		a.data()[i] = mint::raw(x);
	}
	std::printf("%u\n", hafnian(a).val());
}

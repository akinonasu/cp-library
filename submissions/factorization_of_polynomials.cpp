#line 1 "test/factorization_of_polynomials.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/factorization_of_polynomials"
#line 1 "fps/polynomial_factorization.hpp"



#line 1 "components/finite_field_polynomial.hpp"



#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 6 "components/finite_field_polynomial.hpp"
#include <cstdint>
#include <utility>
#include <vector>

namespace polynomial_detail {
template<class T>
struct FiniteFieldPolynomial {
	using P = std::vector<T>;

	static void trim(P &f) {
		while (!f.empty() && f.back() == T(0)) f.pop_back();
	}

	static void normalize(P &f) {
		trim(f);
		if (f.empty() || f.back() == T(1)) return;
		const T scale = f.back().inv();
		for (auto &x : f) x *= scale;
	}

	template<bool quotient = false>
	static P divide(P a, const P &f) {
		assert(!f.empty() && f.back() == T(1));
		if (a.size() < f.size()) {
			if constexpr (quotient) return {};
			trim(a);
			return a;
		}
		const std::size_t d = f.size() - 1;
		for (std::size_t i = a.size(); i-- > d;) {
			const T c = a[i];
			if (c == T(0)) continue;
			for (std::size_t j = 0; j < d; ++j) a[i - d + j] -= c * f[j];
		}
		if constexpr (quotient) a.erase(a.begin(), a.begin() + d);
		else a.resize(d);
		trim(a);
		return a;
	}

	static P gcd(P a, P b) {
		normalize(b);
		while (!b.empty()) {
			auto r = divide(std::move(a), b);
			normalize(r);
			a = std::move(b), b = std::move(r);
		}
		normalize(a);
		return a;
	}

	static P multiply_mod(const P &a, const P &b, const P &f) {
		if (a.empty() || b.empty()) return {};
		P c(a.size() + b.size() - 1);
		if (&a == &b) {
			for (std::size_t i = 0; i < a.size(); ++i) {
				c[2 * i] += a[i] * a[i];
				const T twice = a[i] + a[i];
				if (twice != T(0)) for (std::size_t j = 0; j < i; ++j) c[i + j] += twice * a[j];
			}
		} else {
			for (std::size_t i = 0; i < a.size(); ++i) if (a[i] != T(0))
				for (std::size_t j = 0; j < b.size(); ++j) c[i + j] += a[i] * b[j];
		}
		return divide(std::move(c), f);
	}

	static P power_mod(P a, std::uint32_t k, const P &f) {
		if (!k) return divide({T(1)}, f);
		a = divide(std::move(a), f);
		P result = a;
		for (auto bit = std::bit_floor(k) >> 1; bit; bit >>= 1) {
			result = multiply_mod(result, result, f);
			if (k & bit) result = multiply_mod(result, a, f);
		}
		return result;
	}
};
}


#line 1 "components/matrix_base_arithmetic.hpp"



#line 1 "components/field_base.hpp"



#include <cmath>
#include <type_traits>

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
#line 7 "components/matrix_base_arithmetic.hpp"
#include <cstddef>
#line 9 "components/matrix_base_arithmetic.hpp"
#include <limits>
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


#line 1 "components/splitmix64.hpp"



#line 5 "components/splitmix64.hpp"

inline std::uint64_t splitmix64(std::uint64_t x) {
	x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
	x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
	return x ^ (x >> 31);
}
class SplitMix64 {
	std::uint64_t state;

  public:
	explicit SplitMix64(std::uint64_t seed = 0) : state(seed) {}
	std::uint64_t operator()() { return splitmix64(state += 0x9e3779b97f4a7c15ULL); }
};


#line 8 "fps/polynomial_factorization.hpp"
#include <chrono>
#line 10 "fps/polynomial_factorization.hpp"

namespace polynomial_detail {
template<class T>
std::vector<std::vector<T>> berlekamp(const std::vector<T> &f) {
	using A = FiniteFieldPolynomial<T>;
	using P = std::vector<T>;
	const int n = int(f.size()) - 1;
	const std::uint32_t p = T::mod();
	P matrix(std::size_t(n) * n);
	const P frobenius = A::power_mod({0, 1}, p, f);
	P column{1};
	for (int j = 0; j < n; ++j) {
		for (std::size_t i = 0; i < column.size(); ++i) matrix[i * n + j] = column[i];
		matrix[std::size_t(j) * n + j] -= T(1);
		if (j + 1 < n) column = A::multiply_mod(column, frobenius, f);
	}
	using Field = matrix_detail::Field<T>;
	const auto pivots = matrix_detail::eliminate<Field>(matrix, n, n, n, true, 0).pivots;
	const auto count = n - pivots.size();
	std::vector<P> parts{f};
	SplitMix64 random(std::chrono::steady_clock::now().time_since_epoch().count());
	while (parts.size() < count) {
		P sample(n);
		for (auto &x : sample) x = T::raw(random() % p);
		for (int j : pivots) sample[j] = 0;
		for (std::size_t i = 0; i < pivots.size(); ++i)
			sample[pivots[i]] = -Field::dot(matrix.data() + i * n, sample.data(), n);
		const auto end = parts.size();
		for (std::size_t i = 0; i < end; ++i) {
			auto &g = parts[i];
			if (g.size() <= 2) continue;
			P h = A::divide(sample, g);
			if (p != 2) {
				h = A::power_mod(std::move(h), (p - 1) / 2, g);
				if (h.empty()) continue;
				h[0] -= T(1);
			}
			auto factor = A::gcd(g, std::move(h));
			if (factor.size() == 1 || factor.size() == g.size()) continue;
			g = A::template divide<true>(std::move(g), factor);
			parts.push_back(std::move(factor));
		}
	}
	return parts;
}
}

template<class T>
std::vector<std::pair<std::vector<T>, int>> polynomial_factorization(std::vector<T> f) {
	using A = polynomial_detail::FiniteFieldPolynomial<T>;
	using P = std::vector<T>;
	A::normalize(f);
	assert(!f.empty() && f.size() <= std::numeric_limits<int>::max());
	if (f.size() == 1) return {};
	std::vector<std::pair<P, int>> result;
	for (P &g : polynomial_detail::berlekamp(f)) {
		const int degree = int(g.size()) - 1;
		while (g.size() > 2) {
			P derivative(g.size() - 1);
			for (std::size_t i = 1; i < g.size(); ++i) derivative[i - 1] = T(i) * g[i];
			A::trim(derivative);
			if (!derivative.empty()) {
				auto repeated = A::gcd(g, std::move(derivative));
				if (repeated.size() > 1) g = A::template divide<true>(std::move(g), repeated);
				break;
			}
			const std::size_t d = (g.size() - 1) / T::mod();
			for (std::size_t i = 1; i <= d; ++i) g[i] = g[i * T::mod()];
			g.resize(d + 1);
		}
		const int multiplicity = degree / (int(g.size()) - 1);
		result.emplace_back(std::move(g), multiplicity);
	}
	std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) {
		if (a.first.size() != b.first.size()) return a.first.size() < b.first.size();
		return std::lexicographical_compare(a.first.begin(), a.first.end(), b.first.begin(), b.first.end(),
			[](T x, T y) { return x.val() < y.val(); });
	});
	return result;
}


#line 1 "math/modint.hpp"



#line 1 "math/modular_arithmetic.hpp"



#line 1 "math/linear_congruence.hpp"



#line 5 "math/linear_congruence.hpp"
#include <optional>
#include <stdexcept>
#line 8 "math/linear_congruence.hpp"

struct LinearCongruenceSolution {
	std::int64_t residue, period, count;
	bool operator==(const LinearCongruenceSolution &) const = default;
};

constexpr std::optional<LinearCongruenceSolution> linear_congruence(std::int64_t a, std::int64_t b, std::int64_t m) {
	if (m <= 0) throw std::invalid_argument("linear_congruence modulus");
	a %= m;
	b %= m;
	if (a < 0) a += m;
	if (b < 0) b += m;
	std::int64_t r = m, s = a, u = 0, v = 1;
	while (s) {
		std::int64_t q = r / s;
		r -= q * s;
		u -= q * v;
		std::swap(r, s);
		std::swap(u, v);
	}
	if (b % r) return std::nullopt;
	std::int64_t period = m / r;
	if (u < 0) u += period;
	std::int64_t residue = __int128_t(u) * (b / r) % period;
	return LinearCongruenceSolution{residue, period, r};
}


#line 1 "components/barrett32.hpp"



#line 6 "components/barrett32.hpp"

struct Barrett32 {
	std::uint32_t mod;
	std::uint64_t reciprocal;
	explicit Barrett32(std::uint32_t m) : mod(m), reciprocal(m > 1 ? std::uint64_t((__uint128_t(1) << 64) / m) : 0) {
		assert(m > 0);
	}
	std::uint32_t reduce(std::uint64_t x) const {
		if (mod == 1) return 0;
		std::uint64_t q = (__uint128_t(x) * reciprocal) >> 64, r = x - q * mod;
		return r < mod ? r : r - mod;
	}
	std::uint32_t mul(std::uint32_t a, std::uint32_t b) const { return reduce(std::uint64_t(a) * b); }
	std::uint32_t pow(std::uint32_t a, std::uint64_t e) const {
		std::uint32_t r = mod == 1 ? 0 : 1;
		for (; e; e >>= 1, a = mul(a, a)) if (e & 1) r = mul(r, a);
		return r;
	}
};


#line 7 "math/modular_arithmetic.hpp"

inline std::uint32_t pow_mod(std::int64_t x, std::int64_t n, std::uint32_t m) {
	if (!m || n < 0) throw std::invalid_argument("pow_mod arguments");
	std::int64_t r = x % std::int64_t(m);
	if (r < 0) r += m;
	return Barrett32(m).pow(std::uint32_t(r), std::uint64_t(n));
}

constexpr std::int64_t inv_mod(std::int64_t x, std::int64_t m) {
	auto result = linear_congruence(x, 1, m);
	if (!result) throw std::domain_error("inverse does not exist");
	return result->residue;
}


#line 6 "math/modint.hpp"
#include <istream>
#include <ostream>
#line 9 "math/modint.hpp"

namespace modint_detail {
template <std::uint32_t Mod> struct StaticModulus {
	static_assert(Mod > 0);
	static constexpr std::uint32_t mod() { return Mod; }
	static constexpr std::uint32_t mul(std::uint32_t a, std::uint32_t b) { return std::uint64_t(a) * b % Mod; }
};
template <int Id> struct DynamicModulus {
	static inline Barrett32 reducer{998244353};
	static std::uint32_t mod() { return reducer.mod; }
	static std::uint32_t mul(std::uint32_t a, std::uint32_t b) { return reducer.mul(a, b); }
};
template <class Policy> class [[gnu::warn_unused]] Modint {
	std::uint32_t value_ = 0;
public:
	constexpr Modint() = default;
	template <class I, std::enable_if_t<std::is_integral_v<I> || std::is_same_v<I, __int128_t> || std::is_same_v<I, __uint128_t>, int> = 0>
	constexpr Modint(I x) {
		if constexpr (std::is_signed_v<I> || std::is_same_v<I, __int128_t>) {
			auto r = __int128_t(x) % mod();
			value_ = std::uint32_t(r < 0 ? r + mod() : r);
		} else value_ = std::uint32_t(__uint128_t(x) % mod());
	}
	[[nodiscard]] static constexpr std::uint32_t mod() { return Policy::mod(); }
	static void set_mod(std::uint32_t m) requires requires { Policy::reducer; } { Policy::reducer = Barrett32(m); }
	[[nodiscard]] static constexpr Modint raw(std::uint32_t x) { assert(x < mod()); Modint result; result.value_ = x; return result; }
	[[nodiscard]] constexpr std::uint32_t val() const { return value_; }
	constexpr Modint &operator+=(Modint x) {
		std::uint64_t sum = std::uint64_t(value_) + x.value_;
		value_ = std::uint32_t(sum >= mod() ? sum - mod() : sum);
		return *this;
	}
	constexpr Modint &operator-=(Modint x) { value_ = value_ >= x.value_ ? value_ - x.value_ : std::uint32_t(std::uint64_t(value_) + mod() - x.value_); return *this; }
	constexpr Modint &operator*=(Modint x) { value_ = Policy::mul(value_, x.value_); return *this; }
	Modint &operator/=(Modint x) { return *this *= x.inv(); }
	[[nodiscard]] constexpr Modint operator+() const { return *this; }
	[[nodiscard]] constexpr Modint operator-() const { return raw(value_ ? mod() - value_ : 0); }
	constexpr Modint &operator++() { return *this += 1; }
	constexpr Modint &operator--() { return *this -= 1; }
	constexpr Modint operator++(int) { auto old = *this; ++*this; return old; }
	constexpr Modint operator--(int) { auto old = *this; --*this; return old; }
	[[nodiscard]] friend constexpr Modint operator+(Modint a, Modint b) { return a += b; }
	[[nodiscard]] friend constexpr Modint operator-(Modint a, Modint b) { return a -= b; }
	[[nodiscard]] friend constexpr Modint operator*(Modint a, Modint b) { return a *= b; }
	[[nodiscard]] friend Modint operator/(Modint a, Modint b) { return a /= b; }
	[[nodiscard]] friend constexpr bool operator==(Modint, Modint) = default;
	[[nodiscard]] constexpr Modint pow(std::int64_t n) const {
		std::uint64_t k = n;
		Modint result(1), x = *this;
		if (n < 0) {
			x = inv();
			k = -k;
		}
		for (; k; k >>= 1, x *= x) if (k & 1) result *= x;
		return result;
	}
	[[nodiscard]] constexpr Modint inv() const { return raw(std::uint32_t(inv_mod(value_, mod()))); }
	friend std::istream &operator>>(std::istream &in, Modint &x) { std::int64_t value; if (in >> value) x = value; return in; }
	friend std::ostream &operator<<(std::ostream &out, Modint x) { return out << x.val(); }
};
}

template <std::uint32_t Mod> using StaticModint = modint_detail::Modint<modint_detail::StaticModulus<Mod>>;
template <int Id = 0> using DynamicModint = modint_detail::Modint<modint_detail::DynamicModulus<Id>>;


#line 1 "test/fixtures/fps_small_io.hpp"



#include <cstdio>

class FpsInput {
	char buffer[1 << 16];
	std::size_t at = 0, size = 0;
	int get() {
		if (at == size) {
			size = std::fread(buffer, 1, sizeof(buffer), stdin);
			at = 0;
			if (!size) return -1;
		}
		return static_cast<unsigned char>(buffer[at++]);
	}
public:
	template <class T> void read(T &value) {
		int c = get();
		while (0 <= c && c <= ' ') c = get();
		T x = 0;
		while ('0' <= c && c <= '9') x = x * 10 + T(c - '0'), c = get();
		value = x;
	}
};

class FpsOutput {
	char buffer[1 << 16];
	std::size_t size = 0;
	void put(char c) {
		if (size == sizeof(buffer)) flush();
		buffer[size++] = c;
	}
	void flush() {
		std::fwrite(buffer, 1, size, stdout);
		size = 0;
	}
public:
	~FpsOutput() { flush(); }
	void write(unsigned value) {
		char digits[10];
		int count = 0;
		do digits[count++] = char('0' + value % 10), value /= 10; while (value);
		while (count) put(digits[--count]);
	}
	void write(char c) { put(c); }
};

template <class F> F read_series(FpsInput &input, int n) {
	F result(n);
	for (auto &x : result) { unsigned value = 0; input.read(value); x = F::value_type::raw(value); }
	return result;
}

template <class F> void write_series(FpsOutput &output, const F &f) {
	for (auto x : f) output.write(x.val()), output.write(' ');
	output.write('\n');
}


#line 5 "test/factorization_of_polynomials.test.cpp"

int main() {
	FpsInput input;
	FpsOutput output;
	int n = 0, p = 0;
	input.read(n), input.read(p);
	using T = DynamicModint<>;
	T::set_mod(p);
	auto factors = polynomial_factorization(read_series<std::vector<T>>(input, n + 1));
	output.write(unsigned(factors.size()));
	output.write('\n');
	for (auto &[g, e] : factors) {
		output.write(unsigned(e)), output.write(' ');
		output.write(unsigned(g.size() - 1)), output.write(' ');
		write_series(output, g);
	}
}

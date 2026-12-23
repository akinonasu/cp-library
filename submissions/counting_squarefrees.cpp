#line 1 "test/counting_squarefrees.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/counting_squarefrees"
#line 1 "math/squarefree_count.hpp"



#line 1 "math/kth_root.hpp"



#include <array>
#include <algorithm>
#include <limits>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 9 "math/kth_root.hpp"
#include <cmath>
#include <cstdint>

namespace kth_root_detail {
inline constexpr auto thresholds = [] {
	std::array<std::array<std::uint64_t, 13>, 25> table{};
	for (unsigned k = 16; k <= 40; ++k) for (unsigned a = 3; a <= 15; ++a) {
		std::uint64_t p = 1;
		for (unsigned i = 0; i < k; ++i) {
			if (p > UINT64_MAX / a) { p = 0; break; }
			p *= a;
		}
		table[k - 16][a - 3] = p - 1;
	}
	return table;
}();

inline std::uint64_t cube(std::uint64_t n) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53 && sizeof(double) == sizeof(std::uint64_t)) {
		static constexpr auto inverse_roots = [] {
			std::array<double, 64> result{};
			for (int i = 0; i < 64; ++i) {
				double a = 1 + (i + 0.5) / 64, x = 1;
				for (int j = 0; j < 8; ++j) x += x * (1 - a * x * x * x) / 3;
				result[i] = x;
			}
			return result;
		}();
		double a = double(n);
		std::uint64_t bits = std::bit_cast<std::uint64_t>(a);
		unsigned exponent = unsigned(bits >> 52) - 1023;
		constexpr double factor[] = {1, 0.79370052598409973738, 0.62996052494743658238};
		double x = inverse_roots[(bits >> 46) & 63] * factor[exponent % 3]
			* std::bit_cast<double>(std::uint64_t(1023 - exponent / 3) << 52);
		{
			double h = 1 - a * x * x * x;
			x += x * h * (1.0 / 3 + h * (2.0 / 9 + h * (14.0 / 81)));
		}
		std::uint64_t r = std::min(std::uint64_t(a * x * x + 0.5), std::uint64_t(2642245));
		return r - (r * r * r > n);
	} else {
		std::uint64_t r = std::cbrt(double(n));
		while (__uint128_t(r) * r * r > n) --r;
		while (__uint128_t(r + 1) * (r + 1) * (r + 1) <= n) ++r;
		return r;
	}
}

template<unsigned K>
constexpr double power(double x) {
	double value = 1;
	for (unsigned k = K;; x *= x) {
		if (k & 1) value *= x;
		if (!(k >>= 1)) return value;
	}
}

template<unsigned K>
inline double estimate(std::uint64_t n) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53 && sizeof(double) == sizeof(std::uint64_t)) {
		static constexpr auto roots = [] {
			std::array<double, 64> values{};
			for (int i = 0; i < 64; ++i) {
				double a = 1 + (i + 0.5) / 64, x = 1;
				for (int j = 0; j < 10; ++j) x += x * (1 - a * power<K>(x)) / K;
				values[i] = x;
			}
			return values;
		}();
		static constexpr auto factors = [] {
			std::array<double, K> values{};
			double x = 1;
			for (int j = 0; j < 10; ++j) x += x * (1 - 2 * power<K>(x)) / K;
			values[0] = 1;
			for (unsigned j = 1; j < K; ++j) values[j] = values[j - 1] * x;
			return values;
		}();
		double a = double(n);
		auto bits = std::bit_cast<std::uint64_t>(a);
		unsigned exponent = unsigned(bits >> 52) - 1023;
		double x = roots[(bits >> 46) & 63] * factors[exponent % K]
			* std::bit_cast<double>(std::uint64_t(1023 - exponent / K) << 52);
		double h = 1 - a * power<K>(x);
		constexpr double c = 1.0 / K;
		x += x * h * (c + h * (c * (c + 1) / 2 + h * (c * (c + 1) * (c + 2) / 6)));
		return 1 / x;
	} else return std::pow(double(n), 1.0 / K);
}

template <unsigned K>
inline std::uint64_t small(std::uint64_t n) {
	auto leq = [n](std::uint64_t x) {
		std::uint64_t a = x, r = 1;
		for (unsigned k = K;;) {
			if ((k & 1) && __builtin_mul_overflow(r, a, &r)) return false;
			if (!(k >>= 1)) return r <= n;
			if (__builtin_mul_overflow(a, a, &a)) return false;
		}
	};
	std::uint64_t lo = 1, hi = std::uint64_t(1) << ((std::bit_width(n) - 1) / K + 1);
	double estimate;
	if constexpr (K == 4) estimate = std::sqrt(std::sqrt(double(n)));
	else if constexpr (K == 8) estimate = std::sqrt(std::sqrt(std::sqrt(double(n))));
	else estimate = kth_root_detail::estimate<K>(n);
	std::uint64_t r = std::uint64_t(estimate);
	if (r >= hi) r = hi - 1;
	if (r < lo) r = lo;
	if (leq(r)) {
		if (!leq(r + 1)) return r;
		lo = r + 1;
	} else {
		if (leq(r - 1)) return r - 1;
		hi = r - 1;
	}
	while (lo + 1 < hi) {
		std::uint64_t mid = (lo + hi) / 2;
		if (leq(mid)) lo = mid;
		else hi = mid;
	}
	return lo;
}
}

inline std::uint64_t kth_root(std::uint64_t n, std::uint64_t k) {
	assert(k > 0);
	if (k == 1 || n <= 1) return n;
	if (k >= unsigned(std::bit_width(n))) return 1;
	if (k == 2) {
		std::uint64_t r = std::min(std::uint64_t(std::sqrt(double(n))), std::uint64_t(UINT32_MAX - 1));
		std::uint64_t next = r + 1;
		return r - (r * r > n) + (next * next <= n);
	}
	if (k >= 16) {
		if (k > 40) return 2;
		unsigned lo = 3, hi = 1U << (63 / k + 1);
		while (lo < hi) {
			unsigned mid = (lo + hi) / 2;
			if (n > kth_root_detail::thresholds[k - 16][mid - 3]) lo = mid + 1;
			else hi = mid;
		}
		return lo - 1;
	}
	switch (k) {
	case 3: return kth_root_detail::cube(n);
	case 4: return kth_root_detail::small<4>(n);
	case 5: return kth_root_detail::small<5>(n);
	case 6: return kth_root_detail::small<6>(n);
	case 7: return kth_root_detail::small<7>(n);
	case 8: return kth_root_detail::small<8>(n);
	case 9: return kth_root_detail::small<9>(n);
	case 10: return kth_root_detail::small<10>(n);
	case 11: return kth_root_detail::small<11>(n);
	case 12: return kth_root_detail::small<12>(n);
	case 13: return kth_root_detail::small<13>(n);
	case 14: return kth_root_detail::small<14>(n);
	default: return kth_root_detail::small<15>(n);
	}
}


#line 1 "math/prime_sieve.hpp"



#line 8 "math/prime_sieve.hpp"
#include <cstddef>
#line 10 "math/prime_sieve.hpp"
#include <cstring>
#line 12 "math/prime_sieve.hpp"
#include <utility>
#include <type_traits>
#if defined(__BMI2__) && defined(__x86_64__)
#include <immintrin.h>
#endif
#include <vector>

namespace prime_sieve_detail {
struct Sample {
	std::size_t skip, stride;
	std::size_t &count;
	std::vector<std::size_t> &values;
	void operator()(std::size_t p) {
		if (skip) --skip;
		else values.push_back(p), skip = stride - 1;
		++count;
	}
	template<class At> void word(std::uint64_t word, At at) {
		unsigned remaining = std::popcount(word);
		count += remaining;
		if (skip >= remaining) { skip -= remaining; return; }
		do {
			const unsigned rank = unsigned(skip);
#if defined(__BMI2__) && defined(__x86_64__)
			word &= -_pdep_u64(std::uint64_t(1) << rank, word);
#else
			for (unsigned i = 0; i < rank; ++i) word &= word - 1;
#endif
			const unsigned bit = std::countr_zero(word);
			values.push_back(at(bit));
			word &= word - 1;
			remaining -= rank + 1;
			skip = stride - 1;
		} while (skip < remaining);
		skip -= remaining;
	}
};
template<class F> inline constexpr bool sampled = std::is_same_v<F, Sample>;
inline std::size_t estimate(std::size_t n) {
	return n < 1024 ? n / 2 : std::size_t(double(n) / (std::log(double(n)) - 1.1));
}
}

inline std::vector<std::size_t> prime_sieve(std::size_t n);

template<class F> void for_each_prime(std::size_t n, F emit) {
	if (n <= 2) return;
	emit(std::size_t(2));
	if (n <= 65537) {
		const std::size_t size = n / 2;
		std::vector<std::uint8_t> prime(size, 1);
		prime[0] = 0;
		for (std::size_t p = 3; p <= (n - 1) / p; p += 2) {
			if (!prime[p / 2]) continue;
			for (std::size_t j = p * p / 2; j < size; j += p) prime[j] = 0;
		}
		std::size_t i = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		for (; i + 8 <= size; i += 8) {
			std::uint64_t word;
			std::memcpy(&word, prime.data() + i, sizeof(word));
			if constexpr (prime_sieve_detail::sampled<F>) emit.word(word, [&](unsigned bit) { return 2 * (i + bit / 8) + 1; });
			else {
				while (word) {
					emit(2 * (i + (std::countr_zero(word) >> 3)) + 1);
					word &= word - 1;
				}
			}
		}
#endif
		for (; i < size; ++i) if (prime[i]) emit(2 * i + 1);
		return;
	}
	emit(3), emit(5);
	constexpr std::array<unsigned, 8> residues{1, 7, 11, 13, 17, 19, 23, 29};
	constexpr auto index = [&] {
		std::array<unsigned, 30> index{};
		for (unsigned i = 0; i < 8; ++i) index[residues[i]] = i;
		return index;
	}();
	constexpr std::size_t period = 7 * 11 * 13;
	static const auto pattern = [&] {
		std::array<std::uint8_t, period> pattern{};
		for (std::size_t i = 0; i < period; ++i)
			for (unsigned d = 0; d < 8; ++d) {
				const auto x = 30 * i + residues[d];
				pattern[i] |= std::uint8_t(bool(x % 7 && x % 11 && x % 13) << d);
			}
		return pattern;
	}();
	std::size_t root = std::sqrt(static_cast<long double>(n - 1));
	while (root > (n - 1) / root) --root;
	while (root + 1 <= (n - 1) / (root + 1)) ++root;
	const std::size_t blocks = (root + period - 1) / period;
	const std::size_t carry = blocks * period;
	const std::size_t block_size = std::max<std::size_t>(4, (blocks + 7) / 8) * 8 * period;
	const auto primes = prime_sieve(root + 1);
	struct State {
		std::size_t p, next;
		std::array<std::uint32_t, 8> offset;
	};
	std::vector<State> state;
	state.reserve(primes.size());
	for (const auto p : primes) {
		if (p < 17) continue;
		State current;
		current.p = p;
		current.next = p * p / 30;
		for (auto r : residues) {
			const auto x = p * p % 30 + p * ((r + 30 - p % 30) % 30);
			current.offset[index[x % 30]] = x / 30;
		}
		state.push_back(current);
	}
	const std::size_t size = (n - 1) / 30 + 1;
	std::vector<std::uint8_t> prime(std::min(block_size, size) + carry);
	constexpr auto offsets = [&] {
		std::array<unsigned, 64> offsets{};
		for (unsigned i = 0; i < 64; ++i) offsets[i] = 30 * (i / 8) + residues[i % 8];
		return offsets;
	}();
	for (std::size_t base = 0; base < size;) {
		const std::size_t length = std::min(block_size, size - base);
		if (base) std::copy_n(prime.data() + block_size, carry, prime.data());
		for (std::size_t i = base ? carry : 0; i < length + carry; i += period)
			std::copy_n(pattern.data(), std::min(period, length + carry - i), prime.data() + i);
		if (base == 0) {
			prime[0] &= ~1u;
			prime[0] |= (1u << 1) | (1u << 2) | (1u << 3);
		}
		for (auto &current : state) {
			const auto p = current.p;
			const auto offset = current.offset;
			std::size_t j = current.next;
			for (; j < length; j += p) {
				auto *ptr = prime.data() + j;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 8
#endif
				for (unsigned d = 0; d < 8; ++d) ptr[offset[d]] &= ~(1u << d);
			}
			current.next = j - length;
		}
		if (base + length == size) {
			const auto remaining = n - 30 * (size - 1);
			for (unsigned d = 0; d < 8; ++d) if (residues[d] >= remaining) prime[length - 1] &= ~(1u << d);
		}
		std::fill(prime.begin() + length, prime.begin() + ((length + 7) / 8 * 8), 0);
		for (std::size_t i = 0; i < length; i += 8) {
			std::uint64_t word = 0;
			std::memcpy(&word, prime.data() + i, sizeof(word));
			if constexpr (std::endian::native == std::endian::big) word = std::byteswap(word);
			else if constexpr (std::endian::native != std::endian::little) {
				word = 0;
				for (unsigned d = 0; d < 8; ++d) word |= std::uint64_t(prime[i + d]) << (8 * d);
			}
			if constexpr (prime_sieve_detail::sampled<F>) emit.word(word, [&](unsigned bit) { return 30 * (base + i) + offsets[bit]; });
			else {
				while (word) {
					const auto x = 30 * (base + i) + offsets[std::countr_zero(word)];
					emit(x);
					word &= word - 1;
				}
			}
		}
		base += length;
	}
}

inline std::vector<std::size_t> prime_sieve(std::size_t n) {
	std::vector<std::size_t> result;
	if (n >= 1024) result.reserve(prime_sieve_detail::estimate(n));
	for_each_prime(n, [&](std::size_t p) { result.push_back(p); });
	return result;
}

inline std::pair<std::size_t, std::vector<std::size_t>> prime_sieve_sample(std::size_t n, std::size_t stride, std::size_t offset = 0) {
	assert(stride > 0);
	std::pair<std::size_t, std::vector<std::size_t>> result;
	if (n <= 2) return result;
	if (offset < stride) result.second.reserve(prime_sieve_detail::estimate(n) / stride);
	if (stride <= 4) {
		std::size_t skip = offset;
		for_each_prime(n, [&](std::size_t p) {
			if (skip) --skip;
			else result.second.push_back(p), skip = stride - 1;
			++result.first;
		});
		return result;
	}
	for_each_prime(n, prime_sieve_detail::Sample{offset, stride, result.first, result.second});
	return result;
}


#line 13 "math/squarefree_count.hpp"

namespace squarefree_count_detail {
using U = std::uint32_t;
using L = std::uint64_t;

inline U root(L n) { return U(kth_root(n, 2)); }

inline constexpr U wheel = 2310, period = 210 * 210;

template <U length, U... divisors>
inline constexpr auto counts() {
	struct Table { std::uint16_t prefix[length + 1]; };
	Table a{};
	for (U i = 1; i <= length; ++i) a.prefix[i] = a.prefix[i - 1] + ((i % divisors != 0) && ...);
	return a;
}

inline constexpr auto rough_table = counts<wheel, 2, 3, 5, 7, 11>();
inline constexpr auto free_table = counts<period, 4, 9, 25, 49>();

inline constexpr U rank(U x) {
	return x / wheel * 480 + rough_table.prefix[x % wheel];
}

template <class T>
inline T count7(T x) {
	return x / period * 27648 + free_table.prefix[x % period];
}

template <class T>
inline T count11(T x) {
	return count7(x) - count7(x / 121);
}

struct Factor {
	U d;
	int mu;
	L inverse;

	U quotient_rank(U x) const {
		const __uint128_t q = __uint128_t(x) * inverse;
		return U(q >> 64) * 480 + rough_table.prefix[U((__uint128_t(L(q)) * wheel) >> 64)];
	}
};

inline void enumerate(L n, U c, U m, std::vector<int>& low, std::vector<int>& high) {
	std::vector<U> primes;
	std::vector<L> quotients;
	primes.reserve(std::size_t(double(c) / (std::log(double(c)) - 1.25)) + 16);
	quotients.reserve(primes.capacity());
	for_each_prime(c + 1, [&](std::size_t p) {
		if (p <= 11) return;
		primes.push_back(U(p));
		quotients.push_back(n / (L(p) * p));
	});
	primes.push_back(UINT32_MAX);
	auto add = [&](U x, int weight) {
		if (x <= c) low[rank(x)] += weight;
		else high[n / (L(x) * x)] += weight;
	};
	auto dfs = [&](auto& self, U i, U x, int mu) -> void {
		const U top = m / x;
		for (; L(primes[i]) * primes[i] <= top; ++i) {
			const U p = primes[i], y = x * p;
			if (mu != 1) add(y, 1 - mu);
			self(self, i + 1, y, -mu);
			for (L z = y * p; z <= m; z *= p) {
				add(U(z), 1);
				self(self, i + 1, U(z), 0);
			}
		}
		if (mu == 1) return;
		for (; L(x) * primes[i] <= c; ++i) low[rank(x * primes[i])] += 1 - mu;
		if (primes[i] > top) return;
		const L square = L(x) * x;
		const U shift = U(std::bit_width(square) - 1);
		const L inverse = L((__uint128_t(1) << (64 + shift)) / square) + 1;
		do {
			const L q = L((__uint128_t(quotients[i]) * inverse) >> 64);
			high[q >> shift] += 1 - mu;
		} while (primes[++i] <= top);
	};
	low[1] = 2;
	dfs(dfs, 0, 1, 1);
}

inline L solve(L n) {
	const U end = root(root(n));
	const U m = U(std::pow(double(n), 0.4) * 1.35);
	const U c = std::max(m / 12 + 1, U(std::cbrt(double(n)) * 1.8));
	const U b = U(n / (L(c + 1) * (c + 1)));
	const U k = U(n / (L(m + 1) * (m + 1)));
	std::vector<int> low(rank(c) + 1), high(b + 1);
	enumerate(n, c, m, low, high);

	std::vector<Factor> rough;
	rough.reserve(rank(end));
	static constexpr auto residues = [] {
		std::array<U, 480> values{};
		U j = 0;
		for (U i = 1; i < wheel; i += 2)
			if (rank(i) != rank(i - 1)) values[j++] = i;
		return values;
	}();
	L answer = 0;
	U j = 0;
	for (U block = 0; block <= c; block += wheel) {
		for (U r : residues) {
			const U d = block + r;
			if (d > c) break;
			++j;
			const int mu = low[j] - 1;
			low[j] = low[j - 1] + mu;
			const L q = n / (L(d) * d);
			answer += mu * (d > end ? count11(U(q)) : count11(q));
			if (d > 1 && d <= end) rough.push_back({d, mu, UINT64_MAX / (d * wheel) + 1});
		}
	}

	std::vector<unsigned char> good(b + 1, 1);
	for (U a : {4, 9, 25, 49, 121})
		for (U i = a; i <= b; i += a) good[i] = 0;
	int sum = low.back() + int(rank(c));
	for (U i = b; i > k; --i) {
		sum += high[i];
		if (good[i]) {
			high[i] = sum - int(rank(root(n / i)));
			answer += high[i] - low.back();
		}
	}
	for (U i = k; i; --i) {
		if (!good[i]) continue;
		const U x = root(n / i), s = rank(root(x));
		U acc = 1 - rank(x) + s * low[s];
		const U mid = rank(x / (c + 1));
		U h = 0;
		for (; h + 1 < mid; ++h) {
			const auto& f = rough[h];
			acc -= U(f.mu) * f.quotient_rank(x) + high[i * f.d * f.d];
		}
		for (; h + 1 < s; ++h) {
			const auto& f = rough[h];
			const U t = f.quotient_rank(x);
			acc -= U(f.mu) * t + low[t];
		}
		high[i] = int(acc);
		answer += high[i] - low.back();
	}
	return answer;
}

inline L small_count(U n) {
	if (n < 169) return count11(n);
	static constexpr auto small = [] {
		signed char mu[3163]{};
		mu[1] = 1;
		for (U i = 1; i < 3163; ++i)
			for (U j = i + i; j < 3163; j += i) mu[j] -= mu[i];
		std::array<std::pair<U, int>, rank(3162)> terms{};
		U j = 0;
		for (U i = 1; i < 3163; i += 2)
			if (i % 3 && i % 5 && i % 7 && i % 11) terms[j++] = {i * i, mu[i]};
		return terms;
	}();
	L ans = 0;
	for (auto [square, mu] : small) {
		if (square > n) break;
		ans += L(mu) * count11(n / square);
	}
	return ans;
}
}

inline std::uint64_t squarefree_count(std::uint64_t n) {
	if (n < 10000000) return squarefree_count_detail::small_count(std::uint32_t(n));
	return squarefree_count_detail::solve(n);
}


#line 3 "test/counting_squarefrees.test.cpp"
#include <charconv>
#include <cstdio>

int main() {
	std::uint64_t n = 0;
	int c;
	do c = std::getchar(); while (c != EOF && c <= ' ');
	for (; '0' <= c && c <= '9'; c = std::getchar()) n = n * 10 + (c - '0');
	char buf[21];
	const auto end = std::to_chars(buf, buf + 20, squarefree_count(n)).ptr;
	*end = '\n';
	std::fwrite(buf, 1, end + 1 - buf, stdout);
}

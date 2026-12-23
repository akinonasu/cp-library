#line 1 "test/prime_count.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/counting_primes"
#line 1 "math/prime_count.hpp"



#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

namespace prime_count_detail {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using I64 = std::int64_t;

inline constexpr U32 residues[] = {1, 7, 11, 13, 17, 19, 23, 29};
inline constexpr auto masks = [] {
	std::array<U64, 240> a{};
	for (U32 i = 0; i < 64; ++i) a[i / 8 * 30 + residues[i % 8]] = U64(1) << i;
	for (U32 i = 1; i < 240; ++i) a[i] |= a[i - 1];
	return a;
}();
inline constexpr auto pattern = [] {
	std::array<unsigned char, 7 * 11 * 13> a{};
	for (U32 i = 0; i < a.size(); ++i)
		for (U32 j = 0; j < 8; ++j) {
			const U32 v = i * 30 + residues[j];
			if (v % 7 && v % 11 && v % 13) a[i] |= 1u << j;
		}
	return a;
}();

struct Sieve {
	U32 length;
	std::unique_ptr<U64[]> bits;
	std::unique_ptr<U32[]> ranks;

	explicit Sieve(U32 n) : length(n / 240 + 1), bits(new U64[length]), ranks(new U32[length]) {
		auto *bytes = reinterpret_cast<unsigned char *>(bits.get());
		constexpr U32 period = pattern.size();
		for (U32 i = 0; i < length * 8; i += period)
			std::memcpy(bytes + i, pattern.data(), std::min(period, length * 8 - i));
	}

	void build(U32 n) {
		U32 sum = 0, i = 0;
		for (; i + 3 <= n / 240; i += 4) {
			const U32 a = std::popcount(bits[i]), b = std::popcount(bits[i + 1]);
			const U32 c = std::popcount(bits[i + 2]), d = std::popcount(bits[i + 3]);
			ranks[i] = sum;
			ranks[i + 1] = sum + a;
			ranks[i + 2] = sum + (a + b);
			ranks[i + 3] = sum + (a + b) + c;
			sum += (a + b) + (c + d);
		}
		for (; i <= n / 240; ++i) {
			ranks[i] = sum;
			sum += std::popcount(bits[i]);
		}
	}

	U32 count(U32 x) const {
		return ranks[x / 240] + std::popcount(bits[x / 240] & masks[x % 240]);
	}

	void remove(U32 p) {
		auto *bytes = reinterpret_cast<unsigned char *>(bits.get());
		U32 offset[8];
		for (U32 r : residues) {
			const U32 v = p * (p - p % 30 + r + 30 * (r < p % 30));
			offset[std::popcount(masks[v % 30]) - 1] = v / 30;
		}
		U32 i = 0;
		for (; i + p * p / 30 + p < length * 8; i += p) {
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 8
#endif
			for (U32 j = 0; j < 8; ++j) bytes[i + offset[j]] &= ~(1u << j);
		}
		for (U32 j = 0; j < 8; ++j)
			for (U32 k = i + offset[j]; k < length * 8; k += p) bytes[k] &= ~(1u << j);
	}
};

inline U32 isqrt(U64 n) {
	const U32 x = std::sqrt(double(n));
	return x - (U64(x) * x > n) + (U64(x + 1) * (x + 1) <= n);
}

inline U32 icbrt(U64 n) {
	U32 root = 0;
	for (U32 bit = 1u << 14; bit; bit >>= 1) {
		const U64 x = root + bit;
		if (x * x * x <= n) root += bit;
	}
	return root;
}

inline I64 pairs(I64 n) { return n * (n - 1) / 2; }

inline U64 count_leaves(U64 n) {
	const U32 sq = isqrt(n), fourth = isqrt(sq), cube = icbrt(n);
	const U32 y = 5 * cube, z = n / y;
	std::vector<unsigned char> composite(y + 1);
	std::vector<U32> primes{0, 2};
	primes.reserve(y / 6);
	for (U32 p = 3; p <= y; p += 2) {
		if (composite[p]) continue;
		primes.push_back(p);
		if (p <= y / p)
			for (U32 j = p * p; j <= y; j += 2 * p) composite[j] = true;
	}
	const U32 a = primes.size() - 1;
	auto reciprocal = std::make_unique_for_overwrite<U64[]>(a + 1);
	for (U32 i = 1; i <= a; ++i) reciprocal[i] = UINT64_MAX / primes[i] + 1;
	auto divide = [&](U64 x, U32 j) -> U32 { return (__uint128_t(x) * reciprocal[j]) >> 64; };

	Sieve sieve(std::max(z, 30030u));
	sieve.build(30030);
	auto ordinary = [&](auto &&self, U64 x, U32 limit, U32 first) -> I64 {
		I64 sum = x / 30030 * 5760 + sieve.count(x % 30030);
		for (U32 j = first; j <= a && primes[j] <= limit; ++j)
			sum -= self(self, x / primes[j], limit / primes[j], j + 1);
		return sum;
	};
	I64 result = ordinary(ordinary, n, y, 7) + a - 1 - pairs(a);

	auto small = std::make_unique_for_overwrite<std::uint16_t[]>(y / 2 + 1);
	for (U32 j = 1; j < a; ++j)
		std::fill(small.get() + primes[j] / 2, small.get() + primes[j + 1] / 2, j);
	std::fill(small.get() + primes[a] / 2, small.get() + y / 2 + 1, a);
	auto small_pi = [&](U32 x) -> U32 { return small[(x - 1) / 2]; };

	U32 i = 7;
	for (; primes[i] <= fourth; ++i) {
		const U32 p = primes[i];
		const U64 m = n / p;
		sieve.build(std::min<U64>(z, m / p));
		const U32 first = std::max(i, small_pi(y / p)) + 1;
		const U32 last = p * p > y && m / y < y ? small_pi(m / y) : a;
		I64 sum = I64(a - last) * (2 - I64(i)) - I64(last + 1 - first) * (i - 7);
		for (U32 j = last + 1; j <= a; ++j) sum += small_pi(divide(m, j));
		for (U32 j = first; j <= last; ++j) sum += sieve.count(divide(m, j));

		auto products = [&](auto &&self, U32 start, U32 product, int sign) -> void {
			for (U32 j = start; j <= a && primes[j] <= y / product; ++j) {
				const U32 d = product * primes[j];
				if (d > y / p) sum += sign * (I64(sieve.count(m / d)) - (i - 7));
				if (primes[j] <= y / d) self(self, j + 1, d, -sign);
			}
		};
		for (U32 j = i + 1; primes[j] * primes[j] <= y; ++j)
			products(products, j + 1, primes[j], -1);
		result += sum;
		sieve.remove(p);
	}

	for (U32 j = i; primes[j] <= z / primes[j]; ++j) sieve.remove(primes[j]);
	sieve.build(z);
	auto pi = [&](U32 x) { return sieve.count(x) + 5; };
	result += pairs(a - i + 1);
	for (; primes[i] <= cube; ++i) {
		const U32 p = primes[i];
		const U64 m = n / p;
		const U32 t = small_pi(isqrt(m));
		const U32 split = std::max(i, small_pi(m / (y + 1)));
		result += std::min(a, pi(m / p)) - t;
		for (U32 j = i + 1; j <= split; ++j) result += pi(divide(m, j)) + a;
		for (U32 j = split + 1; j <= t; ++j) result += 2 * small_pi(divide(m, j));
		result -= I64(t - i) * (i - 1 + t);
	}

	result += pairs(pi(sq));
	for (U32 w = y / 240; w <= sq / 240; ++w) {
		U64 b = sieve.bits[w];
		if (w == y / 240) b &= ~masks[y % 240];
		if (w == sq / 240) b &= masks[sq % 240];
		for (; b; b &= b - 1) {
			const U32 k = std::countr_zero(b);
			const U32 p = w * 240 + k / 8 * 30 + residues[k % 8];
			result -= pi(n / p);
		}
	}
	return result;
}

template<bool FastDivide>
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((optimize("O3")))
#endif
std::uint64_t compute(std::uint64_t n) {
	if (n < 2) return 0;
	std::uint64_t root = std::sqrt(static_cast<long double>(n));
	while (__uint128_t(root) * root > n) --root;
	while (__uint128_t(root + 1) * (root + 1) <= n) ++root;
	constexpr auto phi = [] {
		std::array<unsigned, 30> values{};
		for (unsigned i = 1; i < 30; ++i) values[i] = values[i - 1] + bool(i % 2 && i % 3 && i % 5);
		return values;
	}();
	auto survivors = [&](std::uint64_t x) { return x / 30 * 8 + phi[x % 30]; };
	const bool wheel = root >= 25;
	std::size_t size = wheel ? survivors(root) : (root + 1) / 2;
	auto small = std::make_unique_for_overwrite<std::uint32_t[]>((root + 1) / 2);
	auto rough = std::make_unique_for_overwrite<std::uint32_t[]>(size);
	auto large = std::make_unique_for_overwrite<std::uint64_t[]>(size);
	auto quotient = std::make_unique_for_overwrite<std::uint64_t[]>(size);
	std::vector<std::uint8_t> removed(root + 1);
	if (wheel) {
		for (std::size_t i = 0; i < (root + 1) / 2; ++i) small[i] = survivors(2 * i + 1) + 1;
		small[0] = 0, small[1] = 1;
		std::size_t k = 0;
		for (std::uint64_t r = 1; r <= root; r += 2) {
			if (r % 3 == 0 || r % 5 == 0) { removed[r] = 1; continue; }
			rough[k] = r;
			if constexpr (FastDivide) quotient[k] = double(n) / r;
			else quotient[k] = n / r;
			large[k] = survivors(quotient[k]) + 1;
			++k;
		}
	} else {
		for (std::size_t i = 0; i < size; ++i) {
			small[i] = i;
			rough[i] = 2 * i + 1;
			if constexpr (FastDivide) quotient[i] = double(n) / rough[i];
			else quotient[i] = n / rough[i];
			large[i] = (quotient[i] - 1) / 2;
		}
	}
	std::uint32_t count = wheel ? 2 : 0;
	for (std::uint64_t p = wheel ? 7 : 3; p * p <= root; p += 2) {
		if (removed[p]) continue;
		removed[p] = 1;
		for (std::uint64_t i = p * p; i <= root; i += 2 * p) removed[i] = 1;
		const std::uint64_t reciprocal = UINT64_MAX / p + FastDivide;
		auto divide = [=](std::uint64_t x) {
			std::uint64_t q = (__uint128_t(x) * reciprocal) >> 64;
			if constexpr (FastDivide) return q;
			else return q + (x - q * p >= p);
		};
		std::size_t next = 0, k = 0;
		for (; k < size && std::uint64_t(rough[k]) * p <= root; ++k) {
			const std::uint32_t r = rough[k];
			if (removed[r]) continue;
			large[next] = large[k] - large[small[r * p / 2] - count] + count;
			quotient[next] = quotient[k];
			rough[next++] = r;
		}
		for (; k < size; ++k) {
			const std::uint32_t r = rough[k];
			if (removed[r]) continue;
			large[next] = large[k] - small[(divide(quotient[k]) - 1) / 2] + count;
			quotient[next] = quotient[k];
			rough[next++] = r;
		}
		size = next;
		std::size_t i = (root - 1) / 2;
		for (std::uint64_t j = (root / p - 1) | 1; j >= p; j -= 2) {
			const std::uint32_t delta = small[j / 2] - count;
			const std::size_t end = j * p / 2;
			for (; i >= end; --i) small[i] -= delta;
		}
		++count;
	}
	std::uint64_t result = 1 + large[0] + std::uint64_t(size) * (size - 1) / 2;
	result += (std::uint64_t(count) - 1) * (size - 1);
	for (std::size_t k = 1; k < size; ++k) result -= large[k];
	for (std::size_t k = 1; k < size; ++k) {
		const std::uint64_t p = rough[k], reciprocal = UINT64_MAX / p + FastDivide;
		auto divide = [=](std::uint64_t x) {
			std::uint64_t q = (__uint128_t(x) * reciprocal) >> 64;
			if constexpr (FastDivide) return q;
			else return q + (x - q * p >= p);
		};
		const std::size_t end = small[(divide(quotient[k]) - 1) / 2] - count;
		if (end <= k) break;
		for (std::size_t j = k + 1; j <= end; ++j)
			result += small[(divide(quotient[j]) - 1) / 2];
		result -= std::uint64_t(end - k) * (count + k - 1);
	}
	return result;
}
}

inline std::uint64_t prime_count(std::uint64_t n) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53) {
		if (n <= (std::uint64_t(1) << 42)) {
			if constexpr (std::endian::native == std::endian::little)
				if (n >= (1u << 20)) return prime_count_detail::count_leaves(n);
			return prime_count_detail::compute<true>(n);
		}
	}
	return prime_count_detail::compute<false>(n);
}


#line 1 "components/fast_io.hpp"



#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 4 "test/prime_count.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	std::uint64_t n = 0;
	input.read(n);
	output.println(prime_count(n));
}

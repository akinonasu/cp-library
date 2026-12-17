#line 1 "test/stirling_number_of_the_second_kind_small_p_large_n.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_second_kind_small_p_large_n"
#line 1 "math/stirling_number_small_prime.hpp"



#line 1 "components/prime_binomial_table.hpp"



#line 1 "components/barrett32.hpp"



#include <cassert>
#include <cstdint>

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


#line 5 "components/prime_binomial_table.hpp"
#include <algorithm>
#line 8 "components/prime_binomial_table.hpp"
#include <vector>

namespace prime_binomial_detail {
class Table {
	using U = std::uint32_t;
	using W = std::uint64_t;
	Barrett32 ring;
	std::vector<U> fact, finv;

	U digit(U n, U k) const {
		return ring.mul(fact[n], ring.mul(finv[k], finv[n - k]));
	}
public:
	Table(U prime, W max_n)
		: ring(prime), fact(std::min<W>(max_n, prime - 1) + 1), finv(fact.size()) {
		assert(prime >= 2);
		const U last = U(fact.size() - 1);
		fact[0] = 1;
		for (U i = 1; i <= last; ++i) fact[i] = ring.mul(fact[i - 1], i);
		finv[last] = last == prime - 1 ? prime - 1 : ring.pow(fact[last], prime - 2);
		for (U i = last; i; --i) finv[i - 1] = ring.mul(finv[i], i);
	}
	[[nodiscard]] U comb(W n, W k) const {
		const U p = ring.mod;
		assert(n < fact.size() || fact.size() == p);
		if (k > n) return 0;
		if (n < p) return digit(U(n), U(k));
		if (p == 2) return (n & k) == k;
		U value = 1;
		while (k) {
			const U a = U(n % p), b = U(k % p);
			if (a < b) return 0;
			value = ring.mul(value, digit(a, b));
			n /= p;
			k /= p;
		}
		return value;
	}
};
}


#line 6 "math/stirling_number_small_prime.hpp"
#include <cstddef>
#line 8 "math/stirling_number_small_prime.hpp"
#include <stdexcept>
#line 10 "math/stirling_number_small_prime.hpp"

class StirlingNumberSmallPrime {
	using U = std::uint32_t;
	using W = std::uint64_t;
	using I = std::int64_t;
	U p;
	prime_binomial_detail::Table binomial;
	std::vector<std::uint16_t> table;

	static U checked(int prime) {
		if (prime < 2 || prime > 65535) throw std::invalid_argument("StirlingNumberSmallPrime modulus");
		return U(prime);
	}
	static std::size_t offset(U n) { return std::size_t(n) * (n + 1) / 2; }

public:
	explicit StirlingNumberSmallPrime(int prime) : p(checked(prime)), binomial(p, p - 1), table(offset(p)) {
		const U reciprocal = U((W(1) << 32) / p);
		table[0] = 1;
		for (U n = 1; n < p; ++n) {
			auto *curr = table.data() + offset(n);
			const auto *prev = curr - n;
			for (U k = 1; k < n; ++k) {
				const U value = prev[k - 1] + k * prev[k];
				const U r = value - U(W(value) * reciprocal >> 32) * p;
				curr[k] = std::uint16_t(std::min(r, r - p));
			}
			curr[n] = 1;
		}
	}
	[[nodiscard]] int mod() const { return int(p); }
	[[nodiscard]] int first(I n, I k, bool signed_values = true) const {
		if (k < 0 || k > n) return 0;
		if (n == k) return 1;
		const I groups = n / p;
		const U row = U(n % p);
		if (k < groups + (row != 0)) return 0;
		const I chosen = (k - groups - (row != 0)) / (p - 1);
		const U column = U(k - groups - chosen * (p - 1));
		if (column > row) return 0;
		const U small = row ? table[offset(p - column) + p - row] : 1;
		const U value = small * binomial.comb(groups, chosen) % p;
		const bool negative = (groups - chosen + row - column) % 2 != 0;
		return int(value && (negative ^ (!signed_values && (n - k) % 2)) ? p - value : value);
	}
	[[nodiscard]] int second(I n, I k) const {
		if (k < 0 || k > n) return 0;
		if (n == k) return 1;
		if (!k) return 0;
		const I groups = k / p;
		const U column = U(k % p);
		const I exponent = (n - groups - 1) / (p - 1);
		const U row = U(n - groups - exponent * (p - 1));
		if (!column) return row == p - 1 ? int(binomial.comb(exponent, groups - 1)) : 0;
		if (column > row) return 0;
		return int(table[offset(row) + column] * binomial.comb(exponent, groups) % p);
	}
};


#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#include <bit>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#line 15 "components/fast_io.hpp"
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
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t capacity = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buffer;
	const char *current = "", *end = current;
	std::string scratch;
	void *mapping = nullptr;
	std::size_t mapped_size = 0;
	bool refill() {
		if (!file) return false;
		std::size_t n = std::fread(buffer.get(), 1, capacity, file);
		current = buffer.get();
		end = current + n;
		return n;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto spaces = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (spaces) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(spaces) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && static_cast<unsigned char>(*p) > ' ') ++p;
		return p;
	}

public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat status;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &status) && S_ISREG(status.st_mode) && status.st_size > offset) {
			mapped_size = status.st_size;
			mapping = mmap(nullptr, mapped_size, PROT_READ, MAP_PRIVATE, fd, 0);
			if (mapping != MAP_FAILED) {
				current = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + mapped_size;
				return;
			}
			mapping = nullptr;
		}
#endif
		file = input;
		buffer = std::make_unique_for_overwrite<char[]>(capacity);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (mapping) munmap(mapping, mapped_size);
#endif
	}
	std::string_view token() {
		while (true) {
			while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
			if (current != end) break;
			if (!refill()) return {};
		}
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buffer.get(), std::size_t(current - buffer.get()));
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			while (true) {
				while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
				if (current != end) break;
				if (!refill()) return false;
			}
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
						for (; n < 10 && static_cast<unsigned char>(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (static_cast<unsigned char>(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T parsed{};
			auto result = std::from_chars(current, end, parsed);
			if (result.ec == std::errc{} && (result.ptr != end ? static_cast<unsigned char>(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = parsed;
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
	std::unique_ptr<char[]> buffer = std::make_unique_for_overwrite<char[]>(1 << 16);
	std::size_t capacity = 1 << 16, length = 0;
	char *reserve(std::size_t n) {
		if (n > capacity - length) {
			if (!flush()) throw std::runtime_error("output failed");
			if (n > capacity) {
				std::size_t next = std::max(n, 2 * capacity);
				buffer = std::make_unique_for_overwrite<char[]>(next);
				capacity = next;
			}
		}
		return buffer.get() + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(buffer.get() + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(buffer.get(), buffer.get() + offset, length - offset);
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
		__uint128_t magnitude = __uint128_t(value);
		if (value < 0) write('-'), magnitude = 0 - magnitude;
		write(magnitude);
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


#line 4 "test/stirling_number_of_the_second_kind_small_p_large_n.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int t = 0, p = 0;
	in.read(t), in.read(p);
	StirlingNumberSmallPrime stirling(p);
	while (t--) {
		std::int64_t n = 0, k = 0;
		in.read(n), in.read(k);
		out.println(stirling.second(n, k));
	}
}

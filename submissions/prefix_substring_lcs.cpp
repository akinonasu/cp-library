#line 1 "test/prefix_substring_lcs.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/prefix_substring_lcs"
#line 1 "components/fast_io.hpp"



#include <algorithm>
#include <array>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "components/fast_io.hpp"
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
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


#line 1 "string/prefix_substring_lcs.hpp"



#line 1 "components/sequence_span.hpp"



#line 5 "components/sequence_span.hpp"
#include <limits>
#include <span>
#line 9 "components/sequence_span.hpp"
#include <vector>

namespace sequence_span_detail {
template<class T, std::size_t N>
std::span<const T> view(std::span<T, N> s) {
	assert(s.size() <= std::size_t(std::numeric_limits<int>::max()));
	return {s.data(), s.size()};
}

inline std::span<const char> view(std::string_view s) {
	return view(std::span(s.data(), s.size()));
}

template<class T, class Allocator>
std::span<const T> view(const std::vector<T, Allocator> &s) {
	return view(std::span(s.data(), s.size()));
}

template<class T>
bool less(const T &x, const T &y) {
	if constexpr (std::is_same_v<T, char>) return static_cast<unsigned char>(x) < static_cast<unsigned char>(y);
	else return x < y;
}
}


#line 9 "string/prefix_substring_lcs.hpp"
#if defined(__x86_64__)
#include <immintrin.h>
#endif

class PrefixSubstringLCS {
	static constexpr int small = 2048;
	int m_, n_, shift_ = 0, blocks_ = 0;
	std::vector<std::uint16_t> short_rows_;
	std::vector<int> rows_, inverse_, rank_;

	template<class S, class T, class Index>
	void build_(S s, T t, std::vector<Index> &rows) {
		rows.resize(s.size() * t.size());
		for (int i = 0; i < m_; ++i) {
			auto *row = rows.data() + std::size_t(i) * n_;
			Index left = 0;
			for (int j = 0; j < n_; ++j) {
				Index top = i ? row[j - n_] : Index(j + 1);
				bool cross = s[i] == t[j] || top < left;
				row[j] = cross ? left : top;
				left = cross ? top : left;
			}
		}
	}
	void index_() {
		shift_ = (std::bit_width(unsigned(n_ - 1)) + 1) / 2;
		blocks_ = (n_ >> shift_) + 1;
		int width = 1 << shift_, full = (blocks_ - 1) * width;
		inverse_.assign(rows_.size(), n_);
		rank_.resize(std::size_t(m_) * blocks_ * blocks_);
		for (int i = 0; i < m_; ++i) {
			const int *row = rows_.data() + std::size_t(i) * n_;
			int *pos = inverse_.data() + std::size_t(i) * n_;
			int *table = rank_.data() + std::size_t(i) * blocks_ * blocks_;
			for (int j = 0; j < n_; ++j) {
				int x = row[j];
				if (x) pos[x - 1] = j;
				if (j < full) {
					int y = (x + (width - 1)) >> shift_;
					++table[y * blocks_ + (j >> shift_) + 1];
				}
			}
			for (int y = 0; y < blocks_; ++y) {
				int sum = 0;
				for (int x = 1; x < blocks_; ++x) {
					sum += table[x];
					table[x] = sum + (y ? table[x - blocks_] : 0);
				}
				table += blocks_;
			}
		}
	}
#if defined(__x86_64__)
	__attribute__((target("avx2,popcnt"))) static int count_(const std::uint16_t *row, int l, int r) {
		auto limit = _mm256_set1_epi16(short(l + 1));
		int total = 0, i = l;
		for (; i + 16 <= r; i += 16) {
			auto values = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(row + i));
			auto bits = _mm256_movemask_epi8(_mm256_cmpgt_epi16(limit, values));
			total += std::popcount(unsigned(bits));
		}
		total /= 2;
		for (; i < r; ++i) total += row[i] <= l;
		return total;
	}
#endif

public:
	template<class First, class Second>
	PrefixSubstringLCS(const First &first, const Second &second) {
		auto s = sequence_span_detail::view(first);
		auto t = sequence_span_detail::view(second);
		m_ = int(s.size());
		n_ = int(t.size());
		if (!m_ || !n_) return;
		if (n_ <= small) build_(s, t, short_rows_);
		else {
			build_(s, t, rows_);
			index_();
		}
	}
	int query(int a, int l, int r) const {
		assert(0 <= a && a <= m_ && 0 <= l && l <= r && r <= n_);
		if (!a || l == r) return 0;
		auto offset = std::size_t(a - 1) * n_;
		if (n_ <= small) {
			const auto *row = short_rows_.data() + offset;
#if defined(__x86_64__)
			if (__builtin_cpu_supports("avx2") && __builtin_cpu_supports("popcnt")) return count_(row, l, r);
#endif
			int result = 0;
			for (int i = l; i < r; ++i) result += row[i] <= l;
			return result;
		}
		const int *row = rows_.data() + offset;
		const int *pos = inverse_.data() + offset;
		const int *table = rank_.data() + std::size_t(a - 1) * blocks_ * blocks_;
		int y = l >> shift_, x = r >> shift_, end = x << shift_;
		int result = table[y * blocks_ + x] - l;
		for (int i = y << shift_; i < l; ++i) result += pos[i] < end;
		for (int i = end; i < r; ++i) result += row[i] <= l;
		return result;
	}
};


#line 5 "test/prefix_substring_lcs.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	std::string s, t;
	input.read(q);
	input.read(s);
	input.read(t);
	PrefixSubstringLCS lcs(s, t);
	while (q--) {
		int a = 0, l = 0, r = 0;
		input.read(a);
		input.read(l);
		input.read(r);
		output.println(unsigned(lcs.query(a, l, r)));
	}
}

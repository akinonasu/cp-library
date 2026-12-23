#line 1 "test/general_weighted_matching.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/general_weighted_matching"
#line 1 "components/fast_io_bulk.hpp"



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


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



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


#line 5 "components/fast_io_output.hpp"
#include <limits>
#include <utility>

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 8 "components/fast_io_bulk.hpp"
#include <span>
#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 1 "graph/general_weighted_matching.hpp"



#line 1 "graph/general_matching.hpp"



#line 1 "components/incremental_tree_union.hpp"



#line 9 "components/incremental_tree_union.hpp"
#include <vector>

namespace matching_detail {
class IncrementalTreeUnion {
	using Word = unsigned;
	static constexpr int width = std::numeric_limits<Word>::digits;
	struct Block {
		int above, size = 0;
		Word marked = 0;
		std::array<int, width> vertices{};
	};
	struct Node {
		int parent = 0, block = -1;
		Word path = 0, bit = 0;
		int group, next = -1, last, size = 1, top;
	};
	std::vector<Node> nodes;
	std::vector<Block> blocks;
	int capacity;

	void append(int id, int v, bool marked) {
		auto &block = blocks[id];
		auto &node = nodes[v];
		node.bit = Word(1) << block.size;
		node.path = node.bit;
		if (v && node.parent != block.above) node.path |= nodes[node.parent].path;
		node.block = id;
		if (marked) block.marked |= node.bit;
		block.vertices[block.size++] = v;
	}
	void split(int id) {
		Block old = blocks[id];
		blocks[id].size = 0;
		blocks[id].marked = 0;
		std::array<Word, width + 1> pending{};
		auto emit = [&](int dest, Word bits) {
			while (bits) {
				int i = std::countr_zero(bits);
				append(dest, old.vertices[i], (old.marked >> i) & 1);
				bits &= bits - 1;
			}
		};
		for (int i = capacity - 1; i >= 0; --i) {
			int v = old.vertices[i], p = nodes[v].parent;
			int j = v && p != old.above ? std::countr_zero(nodes[p].bit) : capacity;
			pending[j] |= pending[i] | (Word(1) << i);
			if (std::popcount(pending[j]) >= capacity / 4) {
				int dest = static_cast<int>(blocks.size());
				blocks.emplace_back(j == capacity ? old.above : p);
				emit(dest, pending[j]);
				pending[j] = 0;
			}
		}
		emit(id, pending[capacity]);
	}
	int join_groups(int a, int b) {
		int top = nodes[b].top;
		if (nodes[a].size < nodes[b].size) std::swap(a, b);
		for (int v = b; v >= 0; v = nodes[v].next) nodes[v].group = a;
		nodes[nodes[a].last].next = b;
		nodes[a].last = nodes[b].last;
		nodes[a].size += nodes[b].size;
		nodes[a].top = top;
		return a;
	}
public:
	explicit IncrementalTreeUnion(int n) : nodes(static_cast<std::size_t>(n) + 1),
		capacity(std::max(8, static_cast<int>(std::bit_width(static_cast<Word>(n))))) {
		reset();
	}
	void reset() {
		for (const auto &block : blocks)
			for (int i = 0; i < block.size; ++i) nodes[block.vertices[i]].block = -1;
		nodes[0] = {.group = 0, .last = 0, .top = 0};
		blocks.clear();
		blocks.emplace_back(-1);
		append(0, 0, true);
	}
	void grow(int p, int v) {
		assert(nodes[v].block < 0);
		nodes[v] = {.parent = p, .group = v, .last = v, .top = v};
		int id = nodes[p].block;
		append(id, v, true);
		if (blocks[id].size == capacity) split(id);
	}
	void link(int v) { blocks[nodes[v].block].marked &= ~nodes[v].bit; }
	int find(int v) {
		if (nodes[v].block < 0) return v;
		int group = -1;
		for (;;) {
			const auto &block = blocks[nodes[v].block];
			Word ancestors = nodes[v].path & block.marked;
			if (ancestors) return block.vertices[std::bit_width(ancestors) - 1];
			int above = nodes[block.above].group;
			group = group < 0 ? above : join_groups(group, above);
			v = nodes[group].top;
		}
	}
};
}


#line 9 "graph/general_matching.hpp"
#include <numeric>
#line 12 "graph/general_matching.hpp"

class GeneralMatching {
	using Edge = std::pair<int, int>;
	int n, cardinality = 0;
	bool solved = true;
	std::vector<Edge> input;

	struct Search {
		int n, active = 0;
		std::vector<int> start, to, mate, label, base, seen, queue;
		std::vector<std::int64_t> potential;
		std::vector<Edge> bridge, contractions;
		std::vector<int> bucket, next, source, member, sibling;
		int clock = 0, stamp = 0;

		template <class Index>
		Search(int count, const std::vector<Edge> &edges, Index index, int cardinality)
			: n(count), start(static_cast<std::size_t>(n) + 2) {
			for (auto [u, v] : edges) ++start[index(u)], ++start[index(v)];
			for (int v = 1; v <= n; ++v) {
				active += start[v] != 0;
				start[v] += start[v - 1];
			}
			if (cardinality == active / 2) return;
			start[n + 1] = start[n];
			to.resize(start[n]);
			for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
				auto [u, v] = *it;
				int a = index(u), b = index(v);
				to[--start[a]] = b;
				to[--start[b]] = a;
			}
			mate.resize(n + 1);
		}
		Search(const Search &graph, const std::vector<int> &vertices, const std::vector<int> &index)
			: n(static_cast<int>(vertices.size())), active(n),
			start(static_cast<std::size_t>(n) + 2), mate(n + 1) {
			for (int v = 1; v <= n; ++v) {
				int u = vertices[v - 1];
				start[v + 1] = start[v] + (graph.start[u + 1] - graph.start[u]);
				mate[v] = index[graph.mate[u]];
			}
			to.reserve(start[n + 1]);
			for (int u : vertices)
				for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) to.push_back(index[graph.to[e]]);
		}
		void contract(matching_detail::IncrementalTreeUnion &tree, int x, int y) {
			int a = tree.find(x), b = tree.find(y);
			int u = a, v = b;
			++stamp;
			seen[u] = seen[v] = stamp;
			for (;;) {
				if (mate[v]) std::swap(u, v);
				u = tree.find(bridge[u].first);
				if (seen[u] == stamp) break;
				seen[u] = stamp;
			}
			for (int w : {a, b}) while (w != u) {
				int inner = mate[w], above = tree.find(bridge[w].first);
				bridge[inner] = {x, y};
				label[inner] = label[x];
				potential[inner] = 2LL * clock + 1 - potential[inner];
				queue.push_back(inner);
				tree.link(w);
				tree.link(inner);
				contractions.emplace_back(w, u);
				contractions.emplace_back(inner, u);
				w = above;
			}
		}
		bool distances(matching_detail::IncrementalTreeUnion &tree) {
			std::fill(label.begin(), label.end(), 0);
			std::fill(seen.begin(), seen.end(), 0);
			std::fill(potential.begin(), potential.end(), 1);
			std::fill(bucket.begin(), bucket.end(), -1);
			queue.clear();
			contractions.clear();
			stamp = 0;
			for (int v = 1; v <= n; ++v) if (!mate[v] && start[v] != start[v + 1]) {
				tree.grow(0, v);
				label[v] = v;
				queue.push_back(v);
			}
			auto grow = [&](int x, int y) {
				int z = mate[y];
				tree.grow(x, y);
				tree.grow(y, z);
				label[y] = -1;
				label[z] = label[x];
				potential[y] = clock;
				potential[z] = clock + 1;
				bridge[z] = {x, y};
				queue.push_back(z);
			};
			int shortest = n / 2 + 1;
			std::size_t head = 0, keep = 0;
			for (clock = 0; clock <= n / 2; ++clock) {
				keep = contractions.size();
				if (clock == shortest) break;
				for (int e = bucket[clock]; e >= 0; e = next[e]) {
					int y = to[e], x = source[e];
					if (!label[y]) grow(x, y);
					else if (label[y] > 0 && potential[x] + potential[y] == 2LL * clock) {
						if (label[x] != label[y]) { shortest = clock; break; }
						if (tree.find(x) != tree.find(y)) contract(tree, x, y);
					}
				}
				while (clock < shortest && head < queue.size()) {
					int x = queue[head++];
					for (int e = start[x]; e < start[x + 1]; ++e) {
						int y = to[e];
						if (label[y] < 0) continue;
						auto t = label[y] ? (potential[x] + potential[y]) / 2 : potential[x] + 1;
						if (label[y] && label[y] != label[x]) {
							if (t < shortest) shortest = static_cast<int>(t);
							if (clock == shortest) break;
						} else if (!label[y] || tree.find(x) != tree.find(y)) {
							if (t == clock) {
								if (label[y]) contract(tree, x, y);
								else grow(x, y);
							} else if (t <= n / 2) {
								source[e] = x;
								next[e] = bucket[t];
								bucket[t] = e;
							}
						}
					}
				}
				if (clock == shortest) break;
			}
			if (clock > n / 2) return false;
			for (int v = 1; v <= n; ++v) {
				if (label[v] > 0) potential[v] -= clock;
				if (label[v] < 0) potential[v] = 1 + clock - potential[v];
			}
			std::iota(base.begin(), base.end(), 0);
			while (keep) {
				auto [v, b] = contractions[--keep];
				base[v] = base[b];
			}
			return true;
		}
		int augment(matching_detail::IncrementalTreeUnion &tree) {
			auto find = [&](int v) { return tree.find(base[v]); };
			std::fill(label.begin(), label.end(), 0);
			std::fill(member.begin(), member.end(), 0);
			for (int v = 1; v <= n; ++v) {
				sibling[v] = member[base[v]];
				member[base[v]] = v;
			}
			std::vector<Edge> flips;
			auto flip = [&](int x, int y) {
				flips = {{y, x}, {x, y}};
				while (!flips.empty()) {
					auto [v, w] = flips.back();
					flips.pop_back();
					int t = mate[v];
					mate[v] = w;
					if (mate[t] != v) continue;
					auto [a, b] = bridge[v];
					if (find(b) == b) {
						mate[t] = a;
						flips.emplace_back(a, t);
					} else {
						flips.emplace_back(b, a);
						flips.emplace_back(a, b);
					}
				}
			};
			struct Frame { int vertex, outer, edge; };
			std::vector<Frame> stack;
			auto scan = [&](int b, int outer) {
				int v = member[b];
				stack.push_back({v, outer, start[v]});
			};
			int paths = 0, order = 0;
			for (int root = 1; root <= n; ++root) if (!mate[root] && start[root] != start[root + 1] && !label[base[root]]) {
				int r = base[root];
				tree.grow(0, r);
				label[r] = ++order;
				scan(r, r);
				while (!stack.empty()) {
					auto &[x, bx, edge] = stack.back();
					if (edge == start[x + 1]) {
						x = sibling[x];
						if (x) edge = start[x];
						else stack.pop_back();
						continue;
					}
					int y = to[edge++];
					if (potential[x] + potential[y] != 0) continue;
					int by = find(y);
					if (!label[by]) {
						label[by] = -1;
						if (!mate[by]) {
							flip(x, y);
							++paths;
							stack.clear();
							continue;
						}
						int bz = find(mate[by]);
						tree.grow(bx, by);
						tree.grow(by, bz);
						bridge[bz] = {x, y};
						label[bz] = ++order;
						scan(bz, bz);
					} else if (label[bx] < label[by]) {
						int outer = bx, from = x;
						while (by != outer) {
							int inner = find(mate[by]), above = find(bridge[by].first);
							bridge[inner] = {from, y};
							tree.link(by);
							tree.link(inner);
							scan(inner, outer);
							by = above;
						}
					}
				}
			}
			assert(paths > 0);
			return paths;
		}
		int peel() {
			std::vector<int> degree(n + 1);
			queue.clear();
			for (int v = 1; v <= n; ++v) {
				degree[v] = start[v + 1] - start[v];
				if (degree[v] == 1) queue.push_back(v);
			}
			if (queue.empty()) return 0;
			int remaining = start[n + 1] / 2;
			int pairs = 0;
			for (std::size_t i = 0; i < queue.size(); ++i) {
				int u = queue[i];
				if (degree[u] != 1) continue;
				int e = start[u];
				while (degree[to[e]] < 0) ++e;
				int v = to[e];
				remaining -= degree[v];
				degree[u] = -v;
				degree[v] = -u;
				for (int j = start[v]; j < start[v + 1]; ++j) {
					int w = to[j];
					if (degree[w] > 0 && --degree[w] == 1) queue.push_back(w);
				}
				++pairs;
			}
			active = 0;
			if (!remaining) {
				for (int v = 1; v <= n; ++v) mate[v] = -degree[v];
				return pairs;
			}
			int end = 0;
			for (int v = 1; v <= n; ++v) {
				int begin = start[v];
				start[v] = end;
				if (degree[v] <= 0) mate[v] = -degree[v];
				else {
					++active;
					if (degree[mate[v]] < 0) mate[v] = 0;
					for (int e = begin; e < start[v + 1]; ++e) if (degree[to[e]] > 0) to[end++] = to[e];
				}
			}
			start[n + 1] = end;
			return pairs;
		}
		int augment_length_three(int count, int bound) {
			auto cursor = start;
			std::vector<int> skipped_root(n + 1);
			for (int u = 1; u <= n && count < bound; ++u) if (!mate[u]) {
				for (int e = start[u]; e < start[u + 1]; ++e) {
					int v = to[e], w = mate[v];
					int x = skipped_root[w];
					if (x == u || mate[x]) x = 0;
					int &pos = cursor[w];
					while (!x && pos < start[w + 1]) {
						int candidate = to[pos++];
						if (candidate == u) skipped_root[w] = u;
						else if (!mate[candidate]) x = candidate;
					}
					if (x) {
						mate[u] = v;
						mate[v] = u;
						mate[w] = x;
						mate[x] = w;
						++count;
						break;
					}
				}
			}
			return count;
		}
		int solve_components(int count, int bound) {
			std::vector<int> index(n + 1), vertices;
			const int initial_count = count;
			for (int root = 1; root <= n && count < bound; ++root) {
				if (mate[root] || index[root] || start[root] == start[root + 1]) continue;
				vertices.clear();
				vertices.push_back(root);
				index[root] = 1;
				int free = 0;
				for (std::size_t head = 0; head < vertices.size(); ++head) {
					int u = vertices[head];
					free += !mate[u];
					for (int e = start[u]; e < start[u + 1]; ++e) {
						int v = to[e];
						if (index[v]) continue;
						if (count == initial_count && vertices.size() >= std::size_t(n) / 4) return -1;
						vertices.push_back(v);
						index[v] = static_cast<int>(vertices.size());
					}
				}
				int size = static_cast<int>(vertices.size());
				if (free < 2) continue;
				Search part(*this, vertices, index);
				int initial = (size - free) / 2;
				count += part.solve_phases(initial, size / 2, false) - initial;
				for (int v = 1; v <= size; ++v)
					mate[vertices[v - 1]] = part.mate[v] ? vertices[part.mate[v] - 1] : 0;
			}
			return count;
		}
		int solve_phases(int count, int bound, bool split) {
			label.resize(n + 1);
			base.resize(n + 1);
			seen.resize(n + 1);
			potential.resize(n + 1);
			bridge.resize(n + 1);
			member.resize(n + 1);
			sibling.resize(n + 1);
			bucket.resize(n / 2 + 1);
			next.resize(start[n + 1]);
			source.resize(start[n + 1]);
			matching_detail::IncrementalTreeUnion tree(n);
			int phases = 0;
			while (distances(tree)) {
				tree.reset();
				count += augment(tree);
				if (count == bound) break;
				if (split && ++phases == 2 && bound - count >= 8) {
					int result = solve_components(count, bound);
					if (result >= 0) return result;
				}
				tree.reset();
			}
			return count;
		}
		bool certified() {
			std::vector<unsigned char> reachable(n + 1);
			queue.clear();
			for (int u = 1; u <= n; ++u) if (!mate[u] && start[u] < start[u + 1]) {
				queue.push_back(u);
				reachable[u] = 1;
			}
			for (std::size_t i = 0; i < queue.size(); ++i) {
				int u = queue[i];
				for (int e = start[u]; e < start[u + 1]; ++e) {
					int v = to[e], w = mate[v];
					if (!w || reachable[v]) return false;
					if (!reachable[w]) {
						queue.push_back(w);
						reachable[w] = 1;
					}
				}
			}
			return true;
		}
		int compress_paths() {
			auto two = [&](int v) { return start[v + 1] - start[v] == 2; };
			auto other = [&](int v, int previous) { return to[start[v]] ^ to[start[v] + 1] ^ previous; };
			std::vector<int> index(n + 1);
			auto &vertices = queue;
			vertices.clear();
			auto retain = [&](int v) {
				vertices.push_back(v);
				index[v] = static_cast<int>(vertices.size());
			};
			for (int v = 1; v <= n; ++v) if (start[v + 1] != start[v]) {
				mate[v] = 0;
				if (!two(v)) retain(v);
			}

			std::vector<Edge> reduced;
			struct Path { int u, first, v; };
			std::vector<Path> paths;
			int count = 0, pairs = 0;
			auto emit = [&](int u, int v) {
				reduced.emplace_back(u, v);
				if (!mate[u] && !mate[v]) mate[u] = v, mate[v] = u, ++count;
			};
			auto remove = [&](int u, int v) {
				index[u] = index[v] = -1;
				mate[u] = v, mate[v] = u;
				++pairs;
			};
			for (int u = 1; u <= n; ++u) if (!two(u)) {
				for (int e = start[u]; e < start[u + 1]; ++e) {
					int v = to[e];
					if (!two(v)) {
						if (u < v) emit(u, v);
						continue;
					}
					if (index[v]) continue;
					int first = v, previous = u;
					while (two(v)) {
						int w = other(v, previous);
						if (!two(w)) {
							retain(v);
							emit(v, w);
							break;
						}
						remove(v, w);
						previous = w;
						v = other(w, v);
					}
					if (u != v) {
						emit(u, v);
						if (v != first) paths.push_back({u, first, v});
					}
				}
			}
			for (int u = 1; u <= n; ++u) if (!index[u] && two(u)) {
				int v = u;
				while (!index[v]) {
					int w = to[start[v]];
					if (index[w]) w = to[start[v] + 1];
					if (index[w]) break;
					remove(v, w);
					v = other(w, v);
				}
			}
			int size = static_cast<int>(vertices.size());
			if (count < size / 2) {
				Search part(size, reduced, [&](int v) { return index[v]; }, count);
				if (count < part.active / 2) {
					for (int v : vertices) part.mate[index[v]] = index[mate[v]];
					count = part.solve(count, false);
					for (int v : vertices) mate[v] = part.mate[index[v]] ? vertices[part.mate[index[v]] - 1] : 0;
				}
			}
			for (auto [u, first, v] : paths) if (mate[u] == v) {
				int x = u, y = first;
				while (y != v) {
					int w = mate[y];
					mate[x] = y, mate[y] = x;
					x = w;
					y = other(w, y);
				}
				mate[x] = v, mate[v] = x;
			}
			return pairs + count;
		}
		int solve(int count, bool compress = true) {
			int forced = peel();
			if (forced) {
				if (!active) return forced;
				count = forced;
				for (int v = 1; v <= n; ++v) if (start[v] != start[v + 1]) {
					if (!mate[v]) {
						for (int e = start[v]; e < start[v + 1]; ++e) if (!mate[to[e]]) {
							mate[v] = to[e];
							mate[to[e]] = v;
							break;
						}
					}
					count += v < mate[v];
				}
			}
			int bound = forced + active / 2;
			if (count == bound) return count;
			count = augment_length_three(count, bound);
			if (count == bound) return count;
			if (compress && start[n + 1] / 2 - active <= active / 4) return forced + compress_paths();
			if (bound - count > active / 16 && certified()) return count;
			return solve_phases(count, bound, true);
		}
	};
	bool augment_short() {
		std::vector<int> neighbor(n, -1);
		auto first = input.end() - std::min(input.size(), std::size_t(n) * 32);
		for (auto it = input.end(); it != first;) {
			auto [u, v] = *--it;
			if (mate[u] >= 0) std::swap(u, v);
			if (mate[u] >= 0) continue;
			int w = mate[v];
			if (w >= 0) {
				int x = neighbor[w];
				if (x < 0 || x == u || mate[x] >= 0) {
					neighbor[v] = u;
					continue;
				}
				mate[w] = x, mate[x] = w;
			}
			mate[u] = v, mate[v] = u;
			if (++cardinality == n / 2) return true;
		}
		if (first != input.begin()) {
			for (auto it = first; it != input.end(); ++it) {
				auto [u, v] = *it;
				int a = mate[u], b = mate[v];
				if (a < 0 || b < 0) continue;
				int x = neighbor[a], y = neighbor[b];
				if (x < 0 || y < 0 || x == y || mate[x] >= 0 || mate[y] >= 0 || a == v) continue;
				mate[a] = x, mate[x] = a;
				mate[b] = y, mate[y] = b;
				mate[u] = v, mate[v] = u;
				if (++cardinality == n / 2) return true;
			}
		}
		return false;
	}
public:
	std::vector<int> mate;
	explicit GeneralMatching(int n) : n(n), mate(n, -1) { assert(n >= 0); }
	int size() const { return n; }
	void reserve(std::size_t m) { input.reserve(m); }
	void add_edge(int u, int v) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		if (u == v || cardinality == n / 2) return;
		input.emplace_back(u, v);
		solved = false;
		if (mate[u] == -1 && mate[v] == -1) {
			mate[u] = v;
			mate[v] = u;
			++cardinality;
		}
	}
	int build() {
		if (solved || cardinality == n / 2) return cardinality;
		const bool dense = input.size() / 8 >= std::size_t(n) && cardinality >= n / 2 - n / 8;
		const bool sparse = input.size() <= std::size_t(n) && cardinality >= n / 4 && cardinality <= n / 3;
		if ((dense || sparse) && augment_short()) return cardinality;
		auto run = [&](int count, auto index, auto vertex) {
			Search search(count, input, index, cardinality);
			if (cardinality == search.active / 2) return;
			for (int v = 1; v <= count; ++v) {
				int w = mate[vertex(v)];
				if (w >= 0) search.mate[v] = index(w);
			}
			cardinality = search.solve(cardinality);
			for (int v = 1; v <= count; ++v) {
				int w = search.mate[v];
				mate[vertex(v)] = w ? vertex(w) : -1;
			}
		};
		if (input.size() >= static_cast<std::size_t>(n) / 2) {
			run(n, [](int v) { return v + 1; }, [](int v) { return v - 1; });
		} else {
			std::vector<int> id(n), vertex;
			for (auto [u, v] : input) for (int x : {u, v}) if (!id[x]) {
				vertex.push_back(x);
				id[x] = static_cast<int>(vertex.size());
			}
			run(static_cast<int>(vertex.size()), [&](int v) { return id[v]; }, [&](int v) { return vertex[v - 1]; });
		}
		solved = true;
		return cardinality;
	}
	int matching_size() { return build(); }
	std::vector<std::pair<int, int>> maximum_matching() { build(); return edges(); }
	std::vector<std::pair<int, int>> edges() const {
		std::vector<std::pair<int, int>> result;
		result.reserve(cardinality);
		for (int u = 0; u < n; ++u) if (u < mate[u]) result.emplace_back(u, mate[u]);
		return result;
	}
};


#line 1 "components/sparse_weighted_blossom.hpp"



#line 1 "components/radix_sort.hpp"



#line 11 "components/radix_sort.hpp"

template <int Bits, class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key &&key) {
	static_assert(1 <= Bits && Bits <= 16);
	constexpr unsigned buckets = 1U << Bits, mask = buckets - 1;
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	static_assert(std::is_integral_v<K> && std::is_unsigned_v<K> && sizeof(K) <= sizeof(std::uint64_t));
	if (values.size() < 2) return;
	if (values.size() < 256) {
		std::stable_sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
		return;
	}
	std::uint64_t first = key(values.front()), previous = first, varying = 0;
	bool sorted = true;
	for (std::size_t i = 1; i < values.size(); ++i) {
		std::uint64_t current = key(values[i]);
		varying |= first ^ current;
		sorted &= previous <= current;
		previous = current;
	}
	if (sorted) return;
	std::vector<T> scratch(values.size());
	if constexpr (Bits == 11 && sizeof(K) <= 4) {
		if (values.size() <= UINT32_MAX && (varying & mask) && ((varying >> 11) & mask) && (varying >> 22)) {
			std::array<std::array<std::uint32_t, buckets>, 3> counts{};
			for (const auto &value : values) {
				std::uint32_t k = key(value);
				++counts[0][k & mask];
				++counts[1][(k >> 11) & mask];
				++counts[2][k >> 22];
			}
			for (int pass = 0; pass < 3; ++pass) {
				auto &count = counts[pass];
				std::uint32_t sum = 0;
				for (auto &x : count) {
					auto n = x;
					x = sum, sum += n;
				}
				for (auto &&value : values) scratch[count[(std::uint32_t(key(value)) >> (11 * pass)) & mask]++] = std::move(value);
				values.swap(scratch);
			}
			return;
		}
	}
	using Counts = std::conditional_t<(Bits <= 11), std::array<std::size_t, buckets>, std::vector<std::size_t>>;
	Counts count = [] {
		if constexpr (Bits <= 11) return Counts{};
		else return Counts(buckets);
	}();
	for (int shift = 0; shift < 64; shift += Bits) {
		if (!((varying >> shift) & mask)) continue;
		std::fill(count.begin(), count.end(), 0);
		for (const auto &value : values) ++count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask];
		std::size_t sum = 0;
		for (auto &x : count) {
			auto n = x;
			x = sum, sum += n;
		}
		for (auto &&value : values) scratch[count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask]++] = std::move(value);
		values.swap(scratch);
	}
}

template <class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key key) {
	stable_radix_sort<8>(values, std::move(key));
}

namespace radix_sort_detail {
template <int Bits = 8, class T, class Key>
void sort_by_key(std::vector<T> &values, Key key) {
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	if constexpr (std::is_integral_v<K> && !std::is_same_v<K, bool> && sizeof(K) <= 8 && std::is_default_constructible_v<T>) {
		using U = std::make_unsigned_t<K>;
		constexpr U sign = std::is_signed_v<K> ? U(1) << (sizeof(K) * 8 - 1) : U(0);
		stable_radix_sort<Bits>(values, [&](const T &value) { return U(U(key(value)) ^ sign); });
	} else std::sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
}
}


#line 14 "components/sparse_weighted_blossom.hpp"

namespace weighted_matching_detail {

template <class T>
class SparseBlossom {
	enum Label : unsigned char { free_node, outer, inner };
	struct Edge { int v; T w; };
	struct Link { int u, v; };
	struct Arc { int child; Link edge; };
	struct Node {
		int parent = -1, base, group, first, last, size;
		Label label;
		T dual = 0, offset;
		Link incoming;
		std::vector<Arc> cycle;
	};
	struct Event { std::uint64_t when; int u, v; std::size_t next; };
	struct Slack { T key; int from, child[2]; };
	int n;
	std::vector<int> &mate;
	std::vector<Node> nodes;
	std::vector<std::size_t> start;
	std::vector<Edge> adj;
	std::vector<int> group, owner, position, next, available, queue, todo, heap;
	std::vector<unsigned char> scanned;
	std::vector<T> dual;
	std::vector<Slack> slack;
	std::vector<Link> path, work;
	std::vector<unsigned> seen;
	unsigned stamp = 0;
	Link endpoint;
	T now = 0, cutoff;
	static constexpr auto nil = std::size_t(-1);
	std::array<std::size_t, 64> bucket;
	std::vector<Event> events;

	void push(std::size_t i) {
		auto &e = events[i];
		int b = std::bit_width(e.when ^ std::uint64_t(now));
		e.next = std::exchange(bucket[b], i);
	}
	void schedule(T when, int u, int v) {
		if (when >= cutoff) return;
		assert(when >= now);
		events.push_back({std::uint64_t(when), u, v, nil});
		push(events.size() - 1);
	}
	bool pop(Link &e) {
		if (bucket[0] == nil) {
			int b = 1;
			while (b < 64 && bucket[b] == nil) ++b;
			if (b == 64) return false;
			auto first = std::exchange(bucket[b], nil);
			auto time = events[first].when;
			for (auto i = first; i != nil; i = events[i].next) time = std::min(time, events[i].when);
			now = T(time);
			for (auto i = first; i != nil;) {
				auto j = events[i].next;
				push(i);
				i = j;
			}
		}
		auto &item = events[bucket[0]];
		bucket[0] = item.next;
		e = {item.u, item.v};
		return true;
	}

	int top(int v) const { return owner[group[v]]; }
	int previous(int b) const {
		int v = mate[nodes[b].base];
		return v < 0 ? -1 : top(nodes[top(v)].incoming.u);
	}
	int ancestor(int a, int b) {
		if (!++stamp) std::fill(seen.begin(), seen.end(), 0), ++stamp;
		for (; a >= 0 || b >= 0; std::swap(a, b)) if (a >= 0) {
			if (seen[a] == stamp) return a;
			seen[a] = stamp;
			a = previous(a);
		}
		return -1;
	}
	template <class F>
	void each(int b, F visit) {
		for (int v = nodes[b].first;; v = next[v]) {
			visit(v);
			if (v == nodes[b].last) break;
		}
	}
	int heavy(int b) const {
		int best = nodes[b].cycle.front().child;
		for (auto &arc : nodes[b].cycle) if (nodes[arc.child].size > nodes[best].size) best = arc.child;
		return best;
	}
	void join(int b, bool initial) {
		Node &x = nodes[b];
		x.size = 0;
		for (auto &arc : x.cycle) {
			Node &y = nodes[arc.child];
			if (!x.size) x.first = y.first;
			else next[x.last] = y.first;
			x.last = y.last;
			x.size += y.size;
		}
		x.group = nodes[heavy(b)].group;
		if (!initial) {
			for (auto &arc : x.cycle) if (nodes[arc.child].group != x.group)
				each(arc.child, [&](int v) { group[v] = x.group; });
		}
		owner[x.group] = b;
	}

	static int branch(int v, int depth) { return unsigned(v) >> depth & 1; }
	void insert(int g, int v) {
		int *p = &heap[g];
		for (int d = 0; *p >= 0; ++d) {
			if (slack[v].key < slack[*p].key) {
				for (int k = 0; k < 2; ++k) slack[v].child[k] = slack[*p].child[k];
				std::swap(*p, v);
			}
			p = &slack[*p].child[branch(v, d)];
		}
		*p = v;
		slack[v].child[0] = slack[v].child[1] = -1;
	}
	void erase(int g, int v) {
		int *p = &heap[g];
		for (int d = 0; *p != v; ++d) p = &slack[*p].child[branch(v, d)];
		for (;;) {
			auto &s = slack[*p];
			int a = s.child[0], b = s.child[1];
			if (a < 0 && b < 0) { *p = -1; break; }
			int side = a < 0 || (b >= 0 && slack[b].key < slack[a].key);
			*p = s.child[side];
			for (int k = 0; k < 2; ++k) std::swap(slack[*p].child[k], s.child[k]);
			p = &slack[*p].child[side];
			*p = v;
		}
	}
	void relax(int u, int v, int b, T key) {
		auto &s = slack[v];
		if (s.from >= 0 && key >= s.key) return;
		int g = group[v];
		if (s.from >= 0) erase(g, v);
		s.from = u;
		s.key = key;
		insert(g, v);
		if (nodes[b].label == free_node && heap[g] == v) schedule(key + nodes[b].offset, b, -1);
	}
	void enqueue(int v) {
		if (dual[v] < cutoff) cutoff = dual[v], endpoint = {v, -1};
		queue.push_back(v);
	}
	void expose(int b) {
		auto &x = nodes[b];
		x.label = outer;
		if (b >= n) x.dual -= now;
		each(b, [&](int v) {
			dual[v] += x.offset + now;
			enqueue(v);
		});
	}
	void hide(int b, Link edge) {
		auto &x = nodes[b];
		x.label = inner;
		x.incoming = edge;
		x.offset -= now;
		if (b >= n) {
			x.dual += now;
			schedule(x.dual, -1, b);
		}
	}
	void grow(int b) {
		auto &x = nodes[b];
		if (x.parent != -1 || x.label != free_node) return;
		int v = heap[x.group];
		assert(v >= 0 && slack[v].key + x.offset == now);
		hide(b, {slack[v].from, v});
		expose(top(mate[x.base]));
	}

	void trace(int x, int root) {
		while (x != root) {
			int u = nodes[x].base, v = mate[u];
			if (v < 0) { assert(root == -1); break; }
			path.push_back({u, v});
			auto e = nodes[top(v)].incoming;
			path.push_back({e.v, e.u});
			x = top(e.u);
		}
	}
	void contract(int a, int b, Link edge, int root) {
		path.clear();
		trace(a, root);
		std::reverse(path.begin(), path.end());
		for (auto &e : path) std::swap(e.u, e.v);
		path.push_back(edge);
		trace(b, root);

		int id = available.back();
		available.pop_back();
		auto &x = nodes[id];
		x.parent = -1;
		x.base = nodes[root].base;
		x.dual = -now;
		x.label = outer;
		x.cycle.reserve(path.size());
		for (auto e : path) {
			int c = top(e.u);
			x.cycle.push_back({c, e});
			Node &y = nodes[c];
			y.parent = id;
			if (y.label == inner) {
				if (c >= n) y.dual -= now;
				each(c, [&](int v) {
					dual[v] += y.offset + 2 * now;
					enqueue(v);
				});
			} else if (c >= n) y.dual += now;
		}
		join(id, false);
	}
	int orient(int b, int child) {
		auto &cycle = nodes[b].cycle;
		int k = 0;
		while (cycle[k].child != child) ++k;
		if (k & 1) {
			std::reverse(cycle.begin() + 1, cycle.end());
			Link first = cycle[0].edge;
			for (int i = 0; i < int(cycle.size()); ++i) {
				const auto e = i + 1 == int(cycle.size()) ? first : cycle[i + 1].edge;
				cycle[i].edge = {e.v, e.u};
			}
			k = int(cycle.size()) - k;
		}
		return k;
	}
	void expand(int b) {
		auto &x = nodes[b];
		if (x.parent != -1 || x.label != inner) return;
		int entry = -1, pos = position[x.incoming.v];
		for (const auto &arc : x.cycle) {
			const auto &child = nodes[arc.child];
			if (position[child.first] <= pos && pos <= position[child.last]) {
				entry = arc.child;
				break;
			}
		}
		assert(entry >= 0);
		int k = orient(b, entry);
		for (auto &arc : x.cycle) {
			Node &c = nodes[arc.child];
			c.parent = -1;
			c.offset = x.offset + now;
			owner[c.group] = arc.child;
			if (c.group != x.group) {
				heap[c.group] = -1;
				each(arc.child, [&](int v) {
					group[v] = c.group;
					if (slack[v].from >= 0) {
						erase(x.group, v);
						insert(c.group, v);
					}
				});
			}
		}
		for (int i = 0; i < k; i += 2) {
			auto e = x.cycle[i].edge;
			hide(x.cycle[i].child, {e.v, e.u});
			expose(x.cycle[i + 1].child);
		}
		hide(entry, x.incoming);
		for (int i = k + 1; i < int(x.cycle.size()); ++i) {
			int c = x.cycle[i].child;
			nodes[c].label = free_node;
			int v = heap[nodes[c].group];
			if (v >= 0) schedule(slack[v].key + nodes[c].offset, c, -1);
		}
		std::vector<Arc>().swap(x.cycle);
		x.parent = -2;
		available.push_back(b);
	}

	void flip(Link e) {
		mate[e.u] = e.v;
		mate[e.v] = e.u;
	}
	void augment(int a, int b, Link edge) {
		path.clear();
		trace(a, -1);
		if (b >= 0) trace(b, -1);
		path.push_back(edge);
		work.clear();
		for (std::size_t i = 1; i < path.size() - 1; i += 2) {
			auto e = path[i];
			flip(e);
			work.push_back({top(e.u), e.u});
			work.push_back({top(e.v), e.v});
		}
		if (b >= 0) flip(edge);
		else mate[edge.u] = -1;
		work.push_back({a, edge.u});
		if (b >= 0) work.push_back({b, edge.v});
		while (!work.empty()) {
			auto [stop, v] = work.back();
			work.pop_back();
			for (int c = v; c != stop;) {
				int id = nodes[c].parent;
				auto &x = nodes[id];
				int k = orient(id, c);
				for (int i = 0; i < k; i += 2) {
					auto e = x.cycle[i].edge;
					flip(e);
					work.push_back({x.cycle[i].child, e.u});
					work.push_back({x.cycle[i + 1].child, e.v});
				}
				std::rotate(x.cycle.begin(), x.cycle.begin() + k, x.cycle.end());
				x.base = v;
				c = id;
			}
		}
	}
	void prepare(int b) {
		todo.clear();
		todo.push_back(b);
		while (!todo.empty()) {
			int x = todo.back();
			todo.pop_back();
			if (x < 0) join(~x, true);
			else if (x >= n) {
				todo.push_back(~x);
				for (auto &arc : nodes[x].cycle) todo.push_back(arc.child);
			}
		}
		Node &x = nodes[b];
		x.offset = 0;
		x.label = free_node;
		owner[x.group] = b;
		if (b >= n) {
			int index = 0;
			each(b, [&](int v) { group[v] = x.group; position[v] = index++; });
		} else group[b] = b;
	}
	void finish() {
		for (int b = 0; b < 2 * n; ++b) if (nodes[b].parent == -1) {
			Node &x = nodes[b];
			T delta = x.label == outer ? -now : x.label == inner ? x.offset + now : x.offset;
			if (b >= n && x.label != free_node) x.dual += x.label == inner ? -now : now;
			each(b, [&](int v) { dual[v] += delta; });
		}
	}
	void complete(int root, const T *matrix) {
		now = 0;
		cutoff = dual[root];
		endpoint = {root, -1};
		bucket.fill(nil);
		events.clear();
		queue.clear();
		for (int v = 0; v < n; ++v) {
			scanned[v] = 0;
			heap[v] = slack[v].from = -1;
		}
		for (int b = 0; b < 2 * n; ++b)
			if (nodes[b].parent == -1) prepare(b);
		expose(top(root));
		std::size_t head = 0;
		while (now < cutoff) {
			while (head < queue.size()) {
				int u = queue[head++], a = top(u);
				scanned[u] = 1;
				auto scan = [&](int v, T w) {
					const T cost = dual[u] + dual[v] - w;
					if (cost >= 2 * cutoff) return;
					const int b = top(v);
					if (a == b) return;
					if (nodes[b].label == outer) {
						if (scanned[v]) schedule(cost / 2, u, v);
					} else if (cost < cutoff) {
						if (mate[nodes[b].base] < 0) cutoff = cost, endpoint = {u, v};
						else relax(u, v, b, cost);
					}
				};
				if (matrix) {
					const T *w = matrix + n * u;
					for (int v = 0; v < n; ++v) if (w[v]) scan(v, 2 * w[v]);
				} else {
					for (auto j = start[u]; j < start[u + 1]; ++j) scan(adj[j].v, adj[j].w);
				}
			}
			Link e;
			if (!pop(e) || now >= cutoff) break;
			if (e.u < 0) expand(e.v);
			else if (e.v < 0) grow(e.u);
			else {
				int a = top(e.u), b = top(e.v);
				if (a != b) contract(a, b, e, ancestor(a, b));
			}
		}
		now = cutoff;
		finish();
		augment(top(endpoint.u), endpoint.v < 0 ? -1 : top(endpoint.v), endpoint);
	}
	void initialize() {
		for (int v = 0; v < n; ++v) {
			auto &x = nodes[v];
			x.base = x.first = x.last = x.group = v;
			x.size = 1;
			nodes[v + n].parent = -2;
			available.push_back(v + n);
		}
	}
public:
	SparseBlossom(int n, std::vector<int> &mate, std::vector<T> price, const T *matrix)
		: n(n), mate(mate), nodes(2 * n), group(n), owner(n), position(n), next(n), heap(n),
		  scanned(n), dual(std::move(price)), slack(n), seen(2 * n) {
		initialize();
		for (int v = 0; v < n; ++v) if (mate[v] < 0 && dual[v] > 0) complete(v, matrix);
	}
	template <class Edges>
	SparseBlossom(int n, const Edges &edges, std::vector<int> &mate)
		: n(n), mate(mate), nodes(2 * n), start(n + 1), adj(2 * edges.size()), group(n), owner(n),
		  position(n), next(n), heap(n), scanned(n), dual(n), slack(n), seen(2 * n) {
		for (auto &e : edges) ++start[e.u], ++start[e.v];
		for (int v = 1; v <= n; ++v) start[v] += start[v - 1];
		for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
			const auto &e = *it;
			adj[--start[e.u]] = {e.v, T(e.w) * 2};
			adj[--start[e.v]] = {e.u, T(e.w) * 2};
		}
		initialize();
		for (int v = 0; v < n; ++v) if (start[v] != start[v + 1]) dual[v] = adj[start[v]].w / 2;
		auto seed = [&](int u) {
			if (scanned[u] || mate[u] >= 0) return;
			scanned[u] = 1;
			T best = 0;
			int v = -1;
			for (auto j = start[u]; j < start[u + 1]; ++j) {
				auto [to, w] = adj[j];
				if (w < best) break;
				T value = w - dual[to];
				if (value > best || (value == best && mate[to] < 0)) best = value, v = to;
			}
			dual[u] = best;
			if (v >= 0 && mate[v] < 0) flip({u, v});
		};
		for (auto &e : edges) seed(e.u), seed(e.v);
		for (int v = 0; v < n; ++v) if (mate[v] < 0 && dual[v] > 0) complete(v, nullptr);
	}
};

template <class Edge>
void sparse_solve(int n, std::vector<Edge> &edges, std::vector<int> &mate) {
	if (edges.empty()) return;
	stable_radix_sort<10>(edges, [](const Edge &e) { return ~std::uint64_t(e.w); });
	const std::int64_t maximum = edges.front().w;
	if (maximum <= std::numeric_limits<std::int32_t>::max() / 16)
		SparseBlossom<std::int32_t>(n, edges, mate);
	else if (maximum <= std::numeric_limits<std::int64_t>::max() / 16)
		SparseBlossom<std::int64_t>(n, edges, mate);
	else SparseBlossom<__int128_t>(n, edges, mate);
}
}


#line 1 "components/weighted_blossom.hpp"



#line 1 "components/default_init_allocator.hpp"



#line 5 "components/default_init_allocator.hpp"
#include <new>

template <class T>
struct DefaultInitAllocator : std::allocator<T> {
	template <class U>
	struct rebind {
		using other = DefaultInitAllocator<U>;
	};
	DefaultInitAllocator() = default;
	template <class U>
	DefaultInitAllocator(const DefaultInitAllocator<U> &) noexcept {}
	template <class U>
	void construct(U *p) { ::new (static_cast<void *>(p)) U; }
};


#line 14 "components/weighted_blossom.hpp"

namespace weighted_matching_detail {
template <class T> class Blossom {
	struct Edge { int u, v; T weight; };
	int n, stride, nodes;
	std::size_t head = 0;
	std::uint32_t stamp = 0;
	std::vector<Edge, DefaultInitAllocator<Edge>> graph;
	std::vector<T> dual, best, twice;
	T elapsed = 0;
	std::vector<int> match, base, parent, slack, queue, adjacent;
	std::vector<int, DefaultInitAllocator<int>> from;
	std::vector<std::size_t> start;
	std::vector<int> state;
	std::vector<std::uint32_t> seen;
	std::vector<std::vector<int>> children;
	Edge &edge(int u, int v) { return graph[std::size_t(u) * stride + v]; }
	int &child(int b, int v) { return from[std::size_t(b - n - 1) * (n + 1) + v]; }
	T gap(const Edge &e) const { return dual[e.u] + dual[e.v] - e.weight * 2; }
	void relax(int u, int b, T d) {
		if (state[b] == 1) return;
		T value = d + elapsed + (state[b] == 0 ? elapsed : 0);
		if (!slack[b] || value < best[b]) slack[b] = u, best[b] = value;
	}
	void reset_slack(int b) {
		slack[b] = 0;
		for (int u = 1; u <= n; ++u)
			if (base[u] != b && state[base[u]] == 0 && edge(u, b).weight > 0) relax(u, b, gap(edge(u, b)));
	}
	void enqueue(int b) {
		if (b <= n) queue.push_back(b);
		else for (int c : children[b]) enqueue(c);
	}
	void set_base(int b, int root) {
		base[b] = root;
		if (b > n) for (int c : children[b]) set_base(c, root);
	}
	int orient(int b, int c) {
		auto &list = children[b];
		int p = std::find(list.begin(), list.end(), c) - list.begin();
		assert(p < int(list.size()));
		if (p & 1) { std::reverse(list.begin() + 1, list.end()); p = int(list.size()) - p; }
		return p;
	}
	void set_match(int b, int v) {
		Edge e = edge(b, v);
		match[b] = e.v;
		if (b <= n) return;
		int c = child(b, e.u), p = orient(b, c);
		auto &list = children[b];
		for (int i = 0; i < p; ++i) set_match(list[i], list[i ^ 1]);
		set_match(c, v);
		std::rotate(list.begin(), list.begin() + p, list.end());
	}
	void augment(int u, int v) {
		while (u) {
			int next = base[match[u]];
			set_match(u, v);
			if (!next) break;
			u = base[parent[next]];
			set_match(next, u);
			v = next;
		}
	}
	int lca(int u, int v) {
		if (!++stamp) std::fill(seen.begin(), seen.end(), 0), ++stamp;
		for (; u || v; std::swap(u, v)) if (u) {
			if (seen[u] == stamp) return u;
			seen[u] = stamp;
			u = base[match[u]];
			if (u) u = base[parent[u]];
		}
		return 0;
	}
	void contract(int u, int v, int root) {
		int b = n + 1;
		while (b <= nodes && base[b]) ++b;
		nodes = std::max(nodes, b);
		dual[b] = 0; state[b] = 0; match[b] = match[root];
		auto &list = children[b];
		list.clear(); list.push_back(root);
		for (int x = u; x != root;) {
			int y = base[match[x]];
			list.push_back(x); list.push_back(y); enqueue(y);
			x = base[parent[y]];
		}
		std::reverse(list.begin() + 1, list.end());
		for (int x = v; x != root;) {
			int y = base[match[x]];
			list.push_back(x); list.push_back(y); enqueue(y);
			x = base[parent[y]];
		}
		set_base(b, b);
		for (int x = 1; x <= nodes; ++x) edge(b, x) = edge(x, b) = Edge{};
		std::fill_n(from.begin() + std::size_t(b - n - 1) * (n + 1), n + 1, 0);
		for (int c : list) {
			for (int x = 1; x <= nodes; ++x) if (edge(c, x).weight > 0) {
				if (!edge(b, x).weight || gap(edge(c, x)) < gap(edge(b, x))) {
					edge(b, x) = edge(c, x); edge(x, b) = edge(x, c);
				}
			}
			if (c <= n) child(b, c) = c;
			else for (int x = 1; x <= n; ++x) if (child(c, x)) child(b, x) = c;
		}
		reset_slack(b);
	}
	void expand(int b) {
		for (int c : children[b]) set_base(c, c);
		int entry = child(b, edge(b, parent[b]).u), p = orient(b, entry);
		auto &list = children[b];
		for (int i = 0; i < p; i += 2) {
			int u = list[i], v = list[i + 1];
			parent[u] = edge(v, u).u;
			state[u] = 1; state[v] = 0; slack[u] = 0;
			reset_slack(v); enqueue(v);
		}
		state[entry] = 1; parent[entry] = parent[b]; slack[entry] = 0;
		for (int i = p + 1; i < int(list.size()); ++i) {
			state[list[i]] = -1; reset_slack(list[i]);
		}
		base[b] = 0;
	}
	bool found(const Edge &e) {
		int u = base[e.u], v = base[e.v];
		if (state[v] == -1) {
			parent[v] = e.u; state[v] = 1;
			int next = base[match[v]];
			assert(next);
			slack[v] = slack[next] = 0; state[next] = 0; enqueue(next);
		} else if (state[v] == 0) {
			int root = lca(u, v);
			if (!root) { augment(u, v); augment(v, u); return true; }
			contract(u, v, root);
		}
		return false;
	}
#if CP_GCC_X86
	[[gnu::optimize("O3")]]
#endif
	bool bulk(int u) {
		const T *row = twice.data() + std::size_t(u) * (n + 1);
		const T label = dual[u], time = elapsed;
		const int size = n;
		int tight = 0;
		for (int v = 1; v <= size; ++v) {
			T d = label + dual[v] - row[v];
			T key = d + time + (state[v] == 0 ? time : 0);
			int active = int(row[v] > 0) & (state[v] != 1) & (base[v] == v);
			int update = active & (int(slack[v] == 0) | (key < best[v]));
			best[v] = update ? key : best[v];
			slack[v] = update ? u : slack[v];
			tight |= active & (d == 0);
		}
		if (tight) return false;
		for (int b = n + 1; b <= nodes; ++b) {
			if (base[b] != b || b == base[u] || state[b] == 1 || !edge(u, b).weight) continue;
			T d = gap(edge(u, b));
			if (!d) return false;
			relax(u, b, d);
		}
		return true;
	}
	bool step() {
		elapsed = 0;
		std::fill(state.begin(), state.end(), -1);
		std::fill(slack.begin(), slack.end(), 0);
		queue.clear(); head = 0;
		for (int b = 1; b <= nodes; ++b) if (base[b] == b && !match[b]) {
			parent[b] = 0; state[b] = 0; enqueue(b);
		}
		if (queue.empty()) return false;
		for (;;) {
			while (head < queue.size()) {
				int u = queue[head++];
				if (state[base[u]] != 0) continue;
				if (!twice.empty() && bulk(u)) continue;
				for (std::size_t i = start[u]; i < start[u + 1]; ++i) {
					int v = adjacent[i];
					if (base[u] == base[v]) continue;
					T d = dual[u] + dual[v] - edge(u, v).weight * 2;
					if (!d) { if (found(edge(u, v))) return true; }
					else relax(u, base[v], d);
				}
			}
			T delta = std::numeric_limits<T>::max() / 2;
			for (int b = n + 1; b <= nodes; ++b)
				if (base[b] == b && state[b] == 1) delta = std::min(delta, dual[b] / 2);
			for (int b = 1; b <= nodes; ++b) if (base[b] == b && slack[b]) {
				T d = gap(edge(slack[b], b));
				if (state[b] == -1) delta = std::min(delta, d);
				else if (state[b] == 0) delta = std::min(delta, d / 2);
			}
			for (int u = 1; u <= n; ++u) {
				if (state[base[u]] == 0) {
					if (dual[u] <= delta) return false;
					dual[u] -= delta;
				} else if (state[base[u]] == 1) dual[u] += delta;
			}
			for (int b = n + 1; b <= nodes; ++b) if (base[b] == b) {
				if (state[b] == 0) dual[b] += delta * 2;
				else if (state[b] == 1) dual[b] -= delta * 2;
			}
			elapsed += delta;
			queue.clear(); head = 0;
			for (int b = 1; b <= nodes; ++b)
				if (base[b] == b && slack[b] && base[slack[b]] != b && !gap(edge(slack[b], b)))
					if (found(edge(slack[b], b))) return true;
			for (int b = n + 1; b <= nodes; ++b)
				if (base[b] == b && state[b] == 1 && !dual[b]) expand(b);
		}
	}
public:
	Blossom(int n, std::span<const std::int64_t> weights, T maximum)
		: n(n), stride(n + n / 2 + 1), nodes(n), graph(std::size_t(stride) * stride), dual(stride), best(stride),
		match(stride), base(stride), parent(stride), slack(stride), from(std::size_t(n / 2) * (n + 1)),
		start(n + 2), state(stride, -1), seen(stride), children(stride) {
		for (int u = 1; u <= n; ++u) {
			base[u] = u; dual[u] = maximum;
			start[u] = adjacent.size();
			for (int v = 1; v <= n; ++v) {
				T weight = T(weights[std::size_t(u - 1) * n + v - 1]);
				edge(u, v) = Edge{u, v, weight};
				if (weight > 0) adjacent.push_back(v);
			}
		}
		start[n + 1] = adjacent.size();
		queue.reserve(n);
		if (n >= 32 && adjacent.size() >= std::size_t(n) * n / 8) {
			twice.resize(std::size_t(n + 1) * (n + 1));
			for (int u = 1; u <= n; ++u)
				for (int v = 1; v <= n; ++v) twice[std::size_t(u) * (n + 1) + v] = 2 * edge(u, v).weight;
		}
	}
	void solve(std::vector<int> &mate) {
		while (step()) {}
		for (int u = 1; u <= n; ++u) mate[u - 1] = match[u] ? match[u] - 1 : -1;
	}
};
}


#line 1 "components/weighted_matching_assignment.hpp"



#line 9 "components/weighted_matching_assignment.hpp"

namespace weighted_matching_detail {

inline constexpr int assignment_size = 512;
inline constexpr int assignment_weight = std::numeric_limits<int>::max() / (4 * assignment_size);

#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3")]]
#if defined(__AVX512F__)
[[gnu::target("prefer-vector-width=512")]]
#endif
#endif
inline std::vector<int> assignment(int n, const int *matrix, std::vector<int> &mate, bool dense) {
	constexpr int scale = assignment_size, inf = std::numeric_limits<int>::max();
	std::vector<int> row(n), col(n);
	auto best = [&](int i, const int *price) {
		const int *w = matrix + i * n;
		int ans = 0;
		for (int j = 0; j < n; ++j) ans = std::max(ans, w[j] - price[j]);
		return ans;
	};
	if (dense) {
		int sum = 0;
		for (int i = 0; i < n; ++i) {
			const int *w = matrix + i * n;
			col[i] = std::accumulate(w, w + n, 0) / n;
			sum += col[i];
		}
		const int avg = sum / n;
		auto [low, high] = std::minmax_element(col.begin(), col.end());
		const bool spread = *high - *low > avg / 5;
		for (int &v : col) v = std::clamp(avg / 2 + (spread ? 3 * (v - avg) / 2 : 0), 0, assignment_weight);
	}
	for (int pass = 0; pass < 10; ++pass) {
		row.swap(col);
		for (int i = 0; i < n; ++i) col[i] = (row[i] + best(i, row.data())) / 2;
	}
	for (int i = 0; i < n; ++i) row[i] = best(i, col.data());

	std::vector<int> match(n, -1), rev(n, -1), unmatched(n);
	std::iota(unmatched.begin(), unmatched.end(), 0);
	for (int step = 0; step < 4 * n && !unmatched.empty(); ++step) {
		const int i = unmatched.back();
		unmatched.pop_back();
		const int *w = matrix + n * i;
		int top = 0;
		for (int v = 0; v < n; ++v) top = std::max(top, (w[v] - col[v]) * scale + v);
		row[i] = top / scale;
		if (top < scale) continue;
		const int j = top % scale;
		const int old = std::exchange(col[j], w[j]);
		const int second = best(i, col.data());
		col[j] = w[j] - second;
		if (rev[j] >= 0) {
			if (col[j] == old) continue;
			match[rev[j]] = -1;
			unmatched.push_back(rev[j]);
		}
		row[i] = second;
		match[i] = j;
		rev[j] = i;
	}

	std::vector<int> order(n), dist(n), from(n), packed(n);
	std::vector<std::pair<int, int>> visited;
	for (int pass = 0; pass < 2; ++pass) {
		int low = 0, high = n;
		for (int j = 0; j < n; ++j) {
			const int rank = rev[j] < 0 ? low++ : --high;
			order[rank] = j;
			packed[j] = col[j] * scale + rank;
		}
		for (int root = 0; root < n; ++root) if (match[root] < 0 && row[root]) {
			visited.clear();
			std::fill(dist.begin(), dist.end(), inf);
			int end = root, limit = row[root], i = root, d = 0, j = -1;
			for (;;) {
				const int price = d + row[i];
				if (price < limit) limit = price, end = i;
				unsigned least = inf;
				const int *w = matrix + i * n;
				int *__restrict distance = dist.data(), *__restrict source = from.data();
				const int *__restrict cost = packed.data();
				for (int v = 0; v < n; ++v) {
					const int cand = (price - w[v]) * scale + cost[v];
					source[v] = cand < distance[v] ? i : source[v];
					distance[v] = std::min(cand, distance[v]);
					least = std::min(least, unsigned(distance[v]));
				}
				d = int(least) / scale;
				if (d >= limit) { d = limit; break; }
				const int index = int(least) % scale, v = order[index];
				if (index < low) {
					j = v;
					const int last = order[--low];
					packed[v] += low - index;
					packed[last] -= low - index;
					std::swap(order[index], order[low]);
					break;
				}
				visited.emplace_back(v, d);
				dist[v] = -1;
				i = rev[v];
			}
			row[root] -= d;
			for (auto [v, t] : visited) {
				row[rev[v]] -= d - t;
				col[v] += d - t;
				packed[v] += (d - t) * scale;
			}
			if (j < 0) {
				if (end == root) continue;
				j = std::exchange(match[end], -1);
			}
			do {
				i = rev[j] = from[j];
				j = std::exchange(match[i], j);
			} while (i != root);
		}
		row.swap(col);
		match.swap(rev);
	}

	unmatched.clear();
	for (int i = 0; i < n; ++i) {
		if (rev[i] < 0) unmatched.push_back(i);
		row[i] += col[i];
	}
	for (int &v : match) if (v < 0) v = unmatched.back(), unmatched.pop_back();
	for (int start = 0; start < n; ++start) if (match[start] >= 0) {
		int last = start;
		for (int u = match[start]; u != start; u = match[u])
			if (row[u] < row[last]) last = u;
		int u = match[last];
		match[last] = -1;
		while (u != last) {
			const int v = std::exchange(match[u], -1);
			if (matrix[u * n + v]) mate[u] = v, mate[v] = u;
			if (v == last) break;
			u = std::exchange(match[v], -1);
		}
	}
	return row;
}

}


#line 12 "graph/general_weighted_matching.hpp"
#include <deque>
#line 17 "graph/general_weighted_matching.hpp"

class GeneralWeightedMatching {
public:
	using weight_type = std::int64_t;
	using total_type = __int128_t;
private:
	struct Edge { int u, v; weight_type w; };
	struct Record {
		Edge edge;
		std::size_t child[2]{};
	};
	struct Index {
		std::vector<std::size_t> root;
		std::deque<Record> records;
		explicit Index(int n) : root(n) {}
	};
	static constexpr int matrix_limit = weighted_matching_detail::assignment_size;
	int n;
	std::vector<int> weights;
	std::unique_ptr<Index> index;
	std::size_t count = 0, at_maximum = 0;
	weight_type maximum = 0;
	total_type total = 0;
	int cardinality = 0;
	bool built = true;
	static int checked_size(int n) { assert(0 <= n && n <= (std::numeric_limits<int>::max() - 1) / 2); return n; }
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < n); }

	void add_sparse(int u, int v, weight_type w) {
		if (u > v) std::swap(u, v);
		auto *slot = &index->root[u];
		auto &records = index->records;
		for (unsigned key = unsigned(v); *slot; key >>= 1) {
			Record &record = records[*slot - 1];
			if (record.edge.v == v) {
				if (w > record.edge.w) record.edge.w = w, built = false;
				return;
			}
			slot = &record.child[key & 1];
		}
		if (count == records.size()) records.emplace_back();
		records[count] = Record{Edge{u, v, w}};
		*slot = ++count;
		built = false;
	}

	static void dense(int n, const std::vector<weight_type> &weights, weight_type maximum, std::vector<int> &mate) {
		std::int64_t bound = 4 * (std::int64_t(n) + 1);
		if (maximum <= std::numeric_limits<int>::max() / bound)
			weighted_matching_detail::Blossom<int>(n, weights, int(maximum)).solve(mate);
		else if (maximum <= std::numeric_limits<std::int64_t>::max() / bound)
			weighted_matching_detail::Blossom<std::int64_t>(n, weights, maximum).solve(mate);
		else weighted_matching_detail::Blossom<__int128_t>(n, weights, maximum).solve(mate);
	}

	static void pseudoforest(int n, const std::vector<Edge> &edges, std::vector<int> &mate) {
		std::vector<weight_type> gain(n);
		int omit = -1;
		if (int(edges.size()) == n) {
			for (int i = 0; i < n; ++i) if (gain[edges[i].v]++) { omit = i; break; }
			std::fill(gain.begin(), gain.end(), 0);
		}
		auto run = [&](std::vector<int> &partner, int x, int y) {
			total_type sum = 0;
			for (int i = int(edges.size()); i-- > 0;) {
				auto [u, v, w] = edges[i];
				if (i == omit || u == x || v == x || u == y || v == y) continue;
				if (gain[u] < w - gain[v]) gain[u] = w - gain[v], partner[u] = v;
			}
			for (int u = 0; u < n; ++u) {
				sum += gain[u];
				if (partner[u] > u) partner[partner[u]] = u;
			}
			return sum;
		};
		const total_type without = run(mate, -1, -1);
		if (omit == -1) return;
		auto [u, v, w] = edges[omit];
		std::fill(gain.begin(), gain.end(), 0);
		std::vector<int> other(n, -1);
		if (w + run(other, u, v) > without) {
			other[u] = v; other[v] = u;
			mate.swap(other);
		}
	}

	static constexpr int sparse_limit = 96;

	static bool use_assignment(int n, std::size_t m, weight_type maximum) {
		return n >= sparse_limit && n <= matrix_limit && maximum <= weighted_matching_detail::assignment_weight &&
			m * 32 >= std::size_t(n) * n;
	}

	static void assign(int n, std::size_t m, const std::vector<int> &weights, std::vector<int> &mate) {
		auto price = weighted_matching_detail::assignment(n, weights.data(), mate, m * 8 >= std::size_t(n) * n * 3);
		for (int i = 0; i < n; ++i) if (mate[i] < 0 && price[i] > 0) {
			weighted_matching_detail::SparseBlossom<int>(n, mate, std::move(price), weights.data());
			break;
		}
	}


	static void solve(int n, std::vector<Edge> &edges, std::vector<int> &mate) {
		if (edges.size() <= std::size_t(n)) return pseudoforest(n, edges, mate);
		weight_type lo = edges.front().w, hi = lo;
		for (const auto &e : edges) lo = std::min(lo, e.w), hi = std::max(hi, e.w);
		if (lo == hi && edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2)) {
			GeneralMatching graph(n);
			graph.reserve(edges.size());
			for (const auto &e : edges) graph.add_edge(e.u, e.v);
			graph.build();
			mate.swap(graph.mate);
			return;
		}
		if (use_assignment(n, edges.size(), hi)) {
			std::vector<int> matrix(n * n);
			for (auto [u, v, w] : edges) matrix[u * n + v] = matrix[v * n + u] = int(w);
			return assign(n, edges.size(), matrix, mate);
		}
		if (n >= sparse_limit) return weighted_matching_detail::sparse_solve(n, edges, mate);
		std::vector<weight_type> matrix(std::size_t(n) * n);
		for (auto [u, v, w] : edges) matrix[std::size_t(u) * n + v] = matrix[std::size_t(v) * n + u] = w;
		dense(n, matrix, hi, mate);
	}

	weight_type matrix_weight(int u, int v) const {
		if (u > v) std::swap(u, v);
		const int hi = weights[u * n + v], lo = weights[v * n + u];
		if (hi >= 0) return hi;
		return (weight_type(hi & std::numeric_limits<int>::max()) << 32) | unsigned(lo);
	}

	void components() {
		std::vector<std::size_t> start;
		std::vector<std::pair<int, weight_type>> adj;
		if (index) {
			start.resize(n + 1);
			adj.resize(count * 2);
			for (std::size_t i = 0; i < count; ++i) {
				const auto &edge = index->records[i].edge;
				++start[edge.u]; ++start[edge.v];
			}
			for (int i = 1; i <= n; ++i) start[i] += start[i - 1];
			for (std::size_t i = 0; i < count; ++i) {
				auto [u, v, w] = index->records[i].edge;
				adj[--start[u]] = {v, w};
				adj[--start[v]] = {u, w};
			}
		}
		auto each = [&](int u, const auto &visit) {
			if (index) {
				for (std::size_t j = start[u]; j < start[u + 1]; ++j) visit(adj[j].first, adj[j].second);
			} else if (maximum <= std::numeric_limits<int>::max()) {
				const int *row = weights.data() + n * u;
				for (int v = 0; v < n; ++v) if (row[v]) visit(v, row[v]);
			} else {
				for (int v = 0; v < n; ++v) if (auto w = matrix_weight(u, v)) visit(v, w);
			}
		};
		std::fill(mate.begin(), mate.end(), -1);
		std::vector<int> id(n, -1), vertices, local;
		std::vector<Edge> edges;
		for (int root = 0; root < n; ++root) if (id[root] == -1) {
			vertices.clear();
			id[root] = 0;
			vertices.push_back(root);
			for (std::size_t i = 0; i < vertices.size() && vertices.size() < std::size_t(n); ++i)
				each(vertices[i], [&](int v, weight_type) {
					if (id[v] == -1) {
						id[v] = int(vertices.size());
						vertices.push_back(v);
					}
				});
			const int k = int(vertices.size());
			if (k <= 1) continue;
			if (k == n && !index && at_maximum != count && count > std::size_t(n) &&
				(n < sparse_limit || use_assignment(n, count, maximum))) {
				if (n >= sparse_limit) assign(n, count, weights, mate);
				else {
					std::vector<weight_type> wide(n * n);
					for (int u = 0; u < n; ++u)
						for (int v = 0; v < n; ++v) wide[u * n + v] = matrix_weight(u, v);
					dense(n, wide, maximum, mate);
				}
				for (int u = 0; u < n; ++u) if (u < mate[u]) {
					total += matrix_weight(u, mate[u]);
					++cardinality;
				}
				return;
			}
			edges.clear();
			if (k == n) edges.reserve(count);
			for (int i = 0; i < k; ++i) each(vertices[i], [&](int v, weight_type w) {
				if (i < id[v]) edges.push_back({i, id[v], w});
			});
			if (k == n) decltype(adj){}.swap(adj);
			local.assign(k, -1);
			solve(k, edges, local);
			for (int i = 0; i < k; ++i) if (local[i] >= 0) mate[vertices[i]] = vertices[local[i]];
			for (auto [u, v, w] : edges) if (local[u] == v) total += w, ++cardinality;
		}
	}
public:
	std::vector<int> mate;
	explicit GeneralWeightedMatching(int n = 0)
		: n(checked_size(n)), weights(n <= matrix_limit ? std::size_t(n) * n : 0),
		  index(n > matrix_limit ? std::make_unique<Index>(n) : nullptr), mate(n, -1) {}
	GeneralWeightedMatching(const GeneralWeightedMatching &other)
		: n(other.n), weights(other.weights), index(other.index ? std::make_unique<Index>(*other.index) : nullptr),
		  count(other.count), at_maximum(other.at_maximum), maximum(other.maximum), total(other.total),
		  cardinality(other.cardinality), built(other.built), mate(other.mate) {}
	GeneralWeightedMatching &operator=(const GeneralWeightedMatching &other) {
		if (this != &other) GeneralWeightedMatching(other).swap(*this);
		return *this;
	}
	GeneralWeightedMatching(GeneralWeightedMatching &&other) noexcept : GeneralWeightedMatching() { swap(other); }
	GeneralWeightedMatching &operator=(GeneralWeightedMatching &&other) noexcept {
		if (this != &other) { GeneralWeightedMatching moved(std::move(other)); swap(moved); }
		return *this;
	}
	int size() const { return n; }
	void add_edge(int u, int v, weight_type weight) {
		vertex(u); vertex(v);
		if (u == v || weight <= 0) return;
		if (n > matrix_limit) return add_sparse(u, v, weight);
		if (u > v) std::swap(u, v);
		auto &hi = weights[u * n + v], &lo = weights[v * n + u];
		const auto current = hi >= 0 ? weight_type(hi) : matrix_weight(u, v);
		if (weight <= current) return;
		count += current == 0;
		if (weight > maximum) maximum = weight, at_maximum = 1;
		else at_maximum += weight == maximum;
		if (weight <= std::numeric_limits<int>::max()) hi = lo = int(weight);
		else {
			hi = int(weight >> 32) | std::numeric_limits<int>::min();
			lo = int(weight);
		}
		built = false;
	}
	total_type build() {
		if (built) return total;
		total = 0; cardinality = 0;
		components();
		built = true; return total;
	}
	total_type weight() const { assert(built); return total; }
	int matching_size() const { assert(built); return cardinality; }
	std::vector<std::pair<int, int>> edges() const {
		assert(built);
		std::vector<std::pair<int, int>> result; result.reserve(cardinality);
		for (int u = 0; u < n; ++u) if (u < mate[u]) result.emplace_back(u, mate[u]);
		return result;
	}
	void clear() {
		std::fill(weights.begin(), weights.end(), 0);
		if (index) std::fill(index->root.begin(), index->root.end(), 0);
		std::fill(mate.begin(), mate.end(), -1);
		count = at_maximum = 0;
		maximum = 0; total = 0; cardinality = 0; built = true;
	}
	void swap(GeneralWeightedMatching &other) noexcept {
		using std::swap;
		swap(n, other.n); weights.swap(other.weights); swap(maximum, other.maximum);
		index.swap(other.index); swap(count, other.count); swap(at_maximum, other.at_maximum);
		swap(total, other.total); swap(cardinality, other.cardinality); swap(built, other.built); mate.swap(other.mate);
	}
};


#line 4 "test/general_weighted_matching.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n), in.read(m);
	GeneralWeightedMatching graph(n);
	read_unsigned_records<3>(in, m, [&](unsigned u, unsigned v, unsigned w) { graph.add_edge(u, v, w); });
	auto weight = graph.build();
	out.write(graph.matching_size()); out.write(' '); out.println(weight);
	for (auto [u, v] : graph.edges()) { out.write(u); out.write(' '); out.println(v); }
}

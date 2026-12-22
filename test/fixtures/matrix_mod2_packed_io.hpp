#ifndef TEST_MATRIX_MOD2_PACKED_IO_HPP
#define TEST_MATRIX_MOD2_PACKED_IO_HPP

#include "matrix_mod2_io.hpp"

#if CP_GCC_LINUX64
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <sys/stat.h>

#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace {
using matrix_mod2_detail::Word;
constexpr int limit = 4096;

Word pack(const char* p) {
	auto bits = [](const char* s) {
		auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(s));
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(x, _mm256_set1_epi8('1'))));
	};
	return bits(p) | (Word(bits(p + 32)) << 32);
}

void unpack(char* p, Word value) {
	const auto bytes = _mm256_setr_epi64x(0, 0x0101010101010101, 0x0202020202020202, 0x0303030303030303);
	const auto mask = _mm256_set1_epi64x(0x8040201008040201ULL);
	for (int i = 0; i < 2; ++i) {
		auto x = _mm256_shuffle_epi8(_mm256_set1_epi32(int(value)), bytes);
		auto zero = _mm256_cmpeq_epi8(x & mask, _mm256_setzero_si256());
		_mm256_storeu_si256(reinterpret_cast<__m256i*>(p + 32 * i), _mm256_add_epi8(_mm256_set1_epi8('1'), zero));
		value >>= 32;
	}
}

struct PackedInput {
	void* mapping = MAP_FAILED;
	std::size_t size = 0;
	const char *p = nullptr, *end = nullptr;
	PackedInput() {
		struct stat st;
		if (fstat(0, &st) || !S_ISREG(st.st_mode) || st.st_size < (1 << 19)) return;
		size = st.st_size;
		mapping = mmap(nullptr, size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, 0, 0);
		if (mapping == MAP_FAILED) return;
		p = static_cast<const char*>(mapping);
		end = p + size;
	}
	void close() {
		if (mapping == MAP_FAILED) return;
		madvise(mapping, size, MADV_SEQUENTIAL);
		munmap(mapping, size);
		mapping = MAP_FAILED;
	}
	~PackedInput() { close(); }
	void skip() { while (p != end && *p <= ' ') ++p; }
	int dimension() {
		skip();
		if (p == end) return 0;
		int x = 0;
		auto result = std::from_chars(p, end, x);
		p = result.ptr;
		return result.ec == std::errc{} && x >= 1 && x <= limit ? x : 0;
	}
	template<class Block>
	bool read(int rows, int cols, int block, int stride, Block dest) {
		for (int i = 0; i < rows; ++i) {
			skip();
			if (end - p < cols) return false;
			for (int first = 0, part = 0; first < cols; first += block, ++part) {
				Word* dst = dest(i, part);
				int j = 0, len = std::min(block, cols - first);
				for (; j + 64 <= len; j += 64) dst[j / 64 * stride] = pack(p + first + j);
				if (j < len) {
					Word tail = 0;
					for (int t = j; t < len; ++t) tail |= Word(p[first + t] == '1') << (t - j);
					dst[j / 64 * stride] = tail;
				}
			}
			p += cols;
		}
		return true;
	}
};

template<class Block>
int write_packed(int n, int m, int rows, int width, Block source) {
	constexpr int capacity = 1 << 17;
	alignas(4096) char buffer[capacity + limit + 64];
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	int used = 0;
	for (int i = 0; i < n; ++i) {
		for (int first = 0, part = 0; first < m; first += width * 64, ++part) {
			const Word* src = source(i, part);
			int len = std::min(m - first, width * 64);
			for (int j = 0; j < len; j += 64)
				unpack(buffer + used + first + j, src[j / 512 * 8 * rows + j / 64 % 8]);
		}
		used += m;
		buffer[used++] = '\n';
		if (used >= capacity) {
			if (std::fwrite(buffer, 1, capacity, stdout) != capacity) return 1;
			used -= capacity;
			std::memcpy(buffer, buffer + capacity, used);
		}
	}
	return std::fwrite(buffer, 1, used, stdout) != std::size_t(used);
}
}
#pragma GCC pop_options
#endif
#endif

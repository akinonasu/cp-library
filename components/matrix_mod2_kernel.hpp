#ifndef MATRIX_MOD2_KERNEL_HPP
#define MATRIX_MOD2_KERNEL_HPP

#include "compiler_features.hpp"
#if CP_GCC_X86
#include <immintrin.h>
#endif
#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace matrix_mod2_detail {
using Word = std::uint64_t;

inline std::size_t words(int n) { return (std::size_t(n) + 63) / 64; }
inline Word mask(int n) { return n == 64 ? ~Word(0) : (Word(1) << n) - 1; }
inline bool bit(const Word* row, int column) { return (row[unsigned(column) / 64] >> (column & 63)) & 1; }
inline void xor_row(Word* __restrict__ to, const Word* __restrict__ from, int first, int stride) {
	for (int j = first; j < stride; ++j) to[j] ^= from[j];
}

inline std::vector<int> eliminate(std::vector<Word>& data, int rows, int stride, int columns, bool reduced) {
	assert(rows >= 0 && stride >= 0 && columns >= 0 && std::int64_t(columns) <= std::int64_t(stride) * 64);
	assert(data.size() == std::size_t(rows) * stride);
	std::vector<int> pivots;
	if (!rows || !columns) return pivots;
	std::vector<Word*> row(rows);
	for (int i = 0; i < rows; ++i) row[i] = data.data() + std::size_t(i) * stride;
	pivots.reserve(std::min(rows, columns));
	auto next_column = [&](int start, int column) {
		int next = columns;
		for (int i = start; i < rows; ++i) {
			int j = column / 64;
			Word value = row[i][j] & (~Word(0) << (column & 63));
			while (!value && std::int64_t(j + 1) * 64 < next) value = row[i][++j];
			if (value) next = std::min<std::int64_t>(next, std::int64_t(j) * 64 + std::countr_zero(value));
		}
		return next;
	};
	int rank = 0, column = 0;
	if (rows < 128 || stride == 1) {
		while (rank < rows && column < columns) {
			int found = rank;
			while (found < rows && !bit(row[found], column)) ++found;
			if (found == rows) { column = next_column(rank, column); continue; }
			std::swap(row[rank], row[found]);
			for (int i = reduced ? 0 : rank + 1; i < rows; ++i)
				if (i != rank && bit(row[i], column)) xor_row(row[i], row[rank], column / 64, stride);
			pivots.push_back(column++);
			++rank;
		}
	} else {
		std::vector<unsigned char> applied(rows);
		std::vector<Word> table;
		while (rank < rows && column < columns) {
			int start = rank, first = column / 64, count = 0;
			std::array<int, 8> panel{};
			std::fill(applied.begin() + rank, applied.end(), 0);
			while (count < 8 && rank < rows && column < columns) {
				int found = rank;
				while (found < rows) {
					for (int k = applied[found]; k < count; ++k)
						if (bit(row[found], panel[k])) xor_row(row[found], row[start + k], first, stride);
					applied[found] = static_cast<unsigned char>(count);
					if (bit(row[found], column)) break;
					++found;
				}
				if (found == rows) { column = next_column(rank, column); continue; }
				std::swap(row[rank], row[found]);
				std::swap(applied[rank], applied[found]);
				panel[count++] = column;
				pivots.push_back(column++);
				++rank;
			}
			if (!count) break;
			if (!reduced && rank == rows) break;
			for (int k = count; k--;) for (int j = 0; j < k; ++j)
				if (bit(row[start + j], panel[k])) xor_row(row[start + j], row[start + k], first, stride);
			bool contiguous = panel[count - 1] - panel[0] == count - 1;
			int pivot_word = panel[0] / 64, offset = panel[0] & 63;
			unsigned valid = (1U << count) - 1;
			std::uint64_t active = 0, additions = 0;
			for (int i = reduced ? 0 : rank; i < rows; ++i) {
				if (start <= i && i < rank) { applied[i] = 0; continue; }
				unsigned pattern = 0;
				if (contiguous) {
					Word value = row[i][pivot_word] >> offset;
					if (offset + count > 64) value |= row[i][pivot_word + 1] << (64 - offset);
					pattern = unsigned(value) & valid;
				} else for (int k = 0; k < count; ++k) pattern |= unsigned(bit(row[i], panel[k])) << k;
				applied[i] = static_cast<unsigned char>(pattern);
				active += pattern != 0;
				additions += std::popcount(pattern);
			}
			if (!active) continue;
			if (additions <= valid + active) {
				for (int i = reduced ? 0 : rank; i < rows; ++i) {
					if (start <= i && i < rank) continue;
					unsigned pattern = applied[i];
					while (pattern) {
						xor_row(row[i], row[start + std::countr_zero(pattern)], first, stride);
						pattern &= pattern - 1;
					}
				}
				continue;
			}
			if (table.empty()) table.resize((std::size_t(1) << std::min({8, rows, columns})) * stride);
			for (unsigned pattern = 1; pattern < (1U << count); ++pattern) {
				unsigned previous = pattern & (pattern - 1), k = std::countr_zero(pattern);
				Word* __restrict__ to = table.data() + std::size_t(pattern) * stride;
				const Word* __restrict__ from = table.data() + std::size_t(previous) * stride;
				const Word* __restrict__ pivot = row[start + k];
				for (int j = first; j < stride; ++j) to[j] = from[j] ^ pivot[j];
			}
			for (int i = reduced ? 0 : rank; i < rows; ++i) {
				if (start <= i && i < rank) continue;
				unsigned pattern = applied[i];
				if (pattern) xor_row(row[i], table.data() + std::size_t(pattern) * stride, first, stride);
			}
		}
	}
	std::vector<int> order(rows);
	for (int i = 0; i < rows; ++i) order[i] = int((row[i] - data.data()) / stride);
	std::vector<Word> temporary;
	for (int i = 0; i < rows; ++i) {
		if (order[i] < 0 || order[i] == i) continue;
		temporary.assign(data.begin() + std::size_t(i) * stride, data.begin() + std::size_t(i + 1) * stride);
		int current = i;
		while (order[current] != i) {
			int next = order[current];
			std::copy_n(data.data() + std::size_t(next) * stride, stride, data.data() + std::size_t(current) * stride);
			order[current] = -1;
			current = next;
		}
		std::copy(temporary.begin(), temporary.end(), data.begin() + std::size_t(current) * stride);
		order[current] = -1;
	}
	return pivots;
}

inline void transpose_block(Word* block) {
	Word select = 0xffffffffULL;
	for (unsigned shift = 32; shift; shift >>= 1, select ^= select << shift) {
		for (unsigned k = 0; k < 64; k = (k + shift + 1) & ~shift) {
			Word change = ((block[k] >> shift) ^ block[k + shift]) & select;
			block[k] ^= change << shift;
			block[k + shift] ^= change;
		}
	}
}

inline std::vector<Word> transpose(const std::vector<Word>& data, int n, int m) {
	std::size_t input = words(m), output = words(n);
	std::vector<Word> result(std::size_t(m) * output);
	if (!n || !m) return result;
	if (n < 8 || m < 8) {
		for (int i = 0; i < n; ++i) for (std::size_t j = 0; j < input; ++j) {
			Word value = data[std::size_t(i) * input + j];
			if (j + 1 == input && (m & 63)) value &= mask(m & 63);
			while (value) {
				std::size_t column = j * 64 + std::countr_zero(value);
				result[column * output + unsigned(i) / 64] |= Word(1) << (i & 63);
				value &= value - 1;
			}
		}
		return result;
	}
	for (int i = 0; i < n;) {
		int height = std::min(64, n - i);
		for (int j = 0; j < m;) {
			int width = std::min(64, m - j);
			std::array<Word, 64> block{};
			Word valid = mask(width);
			for (int k = 0; k < height; ++k) block[k] = data[std::size_t(i + k) * input + unsigned(j) / 64] & valid;
			transpose_block(block.data());
			for (int k = 0; k < width; ++k) result[std::size_t(j + k) * output + unsigned(i) / 64] = block[k];
			j += width;
		}
		i += height;
	}
	return result;
}

#if CP_GCC_X86
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
struct PackedProduct {
	int parts, rows, inner, width, pitch, left_size, right_size, output_size;

	constexpr PackedProduct(int n, int k, int m) {
		parts = n >= 1536 && k >= 1024 && m >= 1024 && ((m + 511) / 512) % 2 == 0 ? 2 : 1;
		rows = (n + 8 * parts - 1) / (8 * parts) * 8;
		inner = (k + 64 * parts - 1) / (64 * parts);
		width = (m + 512 * parts - 1) / (512 * parts) * 8;
		pitch = rows + 8;
		left_size = pitch * inner;
		right_size = 64 * inner * width;
		output_size = rows * width;
	}
	constexpr int storage() const { return parts * parts * (left_size + right_size + output_size); }
	Word* left(Word* work, int i, int j) const {
		return work + (i / rows * parts + j) * left_size + i % rows;
	}
	Word* right(Word* work, int i, int j) const {
		int height = inner * 64;
		return work + parts * parts * left_size + (i / height * parts + j) * right_size + i % height * width;
	}
	const Word* output(const Word* work, int i, int j) const {
		return work + parts * parts * (left_size + right_size) + (i / rows * parts + j) * output_size + i % rows * 8;
	}

	using Vec = __m256i;
	static Vec load(const Word* p) { return _mm256_load_si256(reinterpret_cast<const Vec*>(p)); }
	static void store(Word* p, Vec x) { _mm256_store_si256(reinterpret_cast<Vec*>(p), x); }
	template<int bits>
	static void extend(Word* __restrict__ table, const Word* __restrict__ b, int stride) {
#pragma GCC unroll 7
		for (int j = 0; j < bits; ++j) {
			Vec x = load(b + j * stride), y = load(b + j * stride + 4);
			for (int i = 0; i < (8 << j); i += 8) {
				Word* to = table + i + (8 << j);
				store(to, load(table + i) ^ x);
				store(to + 4, load(table + i + 4) ^ y);
			}
		}
	}
	static constexpr int start(int g) { return 64 * g / 10; }
	static constexpr int offset(int g) {
		int large = start(g) - 6 * g;
		return 8 * (64 * (g - large) + 128 * large);
	}
	[[gnu::noinline]] static void accumulate(
		const Word* __restrict__ a, Word* __restrict__ c, const Word* __restrict__ table, int n) {
		for (int i = 0; i < n; ++i) {
			Word key = a[i];
			Vec x[2] = {load(c + 8 * i), _mm256_setzero_si256()};
			Vec y[2] = {load(c + 8 * i + 4), _mm256_setzero_si256()};
#pragma GCC unroll 10
			for (int g = 0; g < 10; ++g) {
				int shift = start(g), bits = start(g + 1) - shift;
				Word scaled = shift == 0 ? key << 3 : key >> (shift - 3);
				Word index = scaled & (8 * ((1U << bits) - 1));
				const Word* from = table + offset(g) + index;
				x[g & 1] ^= load(from);
				y[g & 1] ^= load(from + 4);
			}
			store(c + 8 * i, x[0] ^ x[1]);
			store(c + 8 * i + 4, y[0] ^ y[1]);
		}
	}
	[[gnu::noinline]] static void build(Word* table, const Word* b, int width) {
		for (int g = 0; g < 10; ++g) {
			const Word* from = b + start(g) * width;
			if (start(g + 1) - start(g) == 6) extend<6>(table + offset(g), from, width);
			else extend<7>(table + offset(g), from, width);
		}
	}
	bool sparse(const Word* a, const Word* b, Word* c) const {
		int ones = 0, limit = inner * rows;
		for (int k = 0; k < inner; ++k) {
			for (int i = 0; i < rows; ++i) ones += std::popcount(a[k * pitch + i]);
			if (ones > limit && (k + 1) * 64 * rows - ones > limit) return false;
		}
		if (!ones) return true;
		bool flip = ones > limit;
		for (int j = 0; j < width; j += 8) {
			Vec x = _mm256_setzero_si256(), y = x;
			if (flip) for (int k = 0; k < inner * 64; ++k) {
				x ^= load(b + k * width + j);
				y ^= load(b + k * width + j + 4);
			}
			for (int i = 0; i < rows; ++i) {
				Word* dst = c + j * rows + i * 8;
				Vec u = x ^ load(dst), v = y ^ load(dst + 4);
				for (int k = 0; k < inner; ++k) {
					Word bits = a[k * pitch + i] ^ -Word(flip);
					while (bits) {
						const Word* p = b + (k * 64 + std::countr_zero(bits)) * width + j;
						u ^= load(p);
						v ^= load(p + 4);
						bits &= bits - 1;
					}
				}
				store(dst, u);
				store(dst + 4, v);
			}
		}
		return true;
	}
	[[gnu::noinline]] void product(const Word* a, const Word* b, Word* c) const {
		if (sparse(a, b, c)) return;
		alignas(64) Word table[offset(10)];
		for (int g = 0; g < 10; ++g) std::fill_n(table + offset(g), 8, Word(0));
		for (int j = 0; j < width; j += 8) for (int k = 0; k < inner; ++k) {
			build(table, b + 64 * k * width + j, width);
			accumulate(a + k * pitch, c + j * rows, table, rows);
		}
	}
	void run(Word* work) const {
		int l = left_size, r = right_size, h = output_size;
		Word *a = work, *b = a + parts * parts * l, *c = b + parts * parts * r;
		if (parts == 1) return product(a, b, c);
		Word *s = a + 2 * l, *t = b + r;
		for (int i = 0; i < l; ++i) s[i] ^= a[i];
		for (int i = 0; i < r; ++i) t[i] ^= b[3 * r + i];
		product(s, t, c + 2 * h);
		product(a, b, c);
		for (int i = 0; i < l; ++i) s[i] ^= a[i] ^ a[3 * l + i];
		for (int i = 0; i < r; ++i) t[i] ^= b[i] ^ b[3 * r + i];
		product(s, t, c + 3 * h);
		for (int i = 0; i < l; ++i) s[i] ^= a[i];
		for (int i = 0; i < r; ++i) t[i] ^= b[3 * r + i];
		product(s, t, c + h);
		for (int i = 0; i < h; ++i) {
			Word x = c[i] ^ c[i + h], y = x ^ c[i + 2 * h], z = c[i + 3 * h];
			c[i + h] = x ^ z;
			c[i + 2 * h] = y;
			c[i + 3 * h] = y ^ z;
		}
		for (int i = 0; i < l; ++i) s[i] ^= a[l + i];
		for (int i = 0; i < r; ++i) t[i] ^= b[2 * r + i];
		product(s, b + 3 * r, c + h);
		product(a + 3 * l, t, c + 2 * h);
		product(a + l, b + 2 * r, c);
	}
	void multiply(const Word* a, const Word* b, Word* c, int n, int k, int m) const {
		std::vector<Word> memory(storage() + 7);
		auto* work = memory.data() + ((-reinterpret_cast<std::uintptr_t>(memory.data()) & 63) / sizeof(Word));
		int in = int(words(k)), out = int(words(m));
		for (int i = 0; i < n; ++i) for (int j = 0; j < in; j += inner) {
			Word* dst = left(work, i, j / inner);
			for (int t = 0; t < std::min(in - j, inner); ++t) dst[t * pitch] = a[i * in + j + t];
		}
		for (int i = 0; i < k; ++i) for (int j = 0; j < out; j += width)
			std::copy_n(b + i * out + j, std::min(out - j, width), right(work, i, j / width));
		run(work);
		for (int i = 0; i < n; ++i) for (int j = 0; j < out; j += width) {
			const Word* src = output(work, i, j / width);
			for (int t = 0; t < std::min(out - j, width); t += 8)
				std::copy_n(src + t * rows, std::min(out - j - t, 8), c + i * out + j + t);
		}
	}
};

struct PackedInverse {
	int n, rows, width;

	explicit PackedInverse(int n) : n(n), rows((n + 63) / 64 * 64), width((n + 511) / 512 * 8) {}
	Word* at(Word* work, int i, int j) const {
		return work + (j & ~7) * rows + i * 8 + j % 8;
	}
	using Swaps = std::vector<std::pair<int, int>>;
	void restore(Word* work, Word* temp, const Swaps& swaps) const {
		if (swaps.size() > unsigned(rows / 8)) {
			for (int i = 0; i < rows; i += 64) {
				for (int j = 0; j < rows; j += 64) {
					Word* p = at(work, i, j / 64);
					for (int k = 0; k < 64; ++k) temp[j + k] = p[k * 8];
					transpose_block(temp + j);
				}
				for (auto it = swaps.rbegin(); it != swaps.rend(); ++it)
					std::swap(temp[it->first], temp[it->second]);
				for (int j = 0; j < rows; j += 64) {
					transpose_block(temp + j);
					Word* p = at(work, i, j / 64);
					for (int k = 0; k < 64; ++k) p[k * 8] = temp[j + k];
				}
			}
			return;
		}
		for (auto it = swaps.rbegin(); it != swaps.rend(); ++it) {
			auto [u, v] = *it;
			Word *x = at(work, 0, u / 64), *y = at(work, 0, v / 64);
			for (int i = 0; i < rows * 8; i += 8) {
				Word bit = ((x[i] >> (u & 63)) ^ (y[i] >> (v & 63))) & 1;
				x[i] ^= bit << (u & 63);
				y[i] ^= bit << (v & 63);
			}
		}
	}
	bool run(Word* work) const {
		for (int i = n; i < rows; ++i) *at(work, i, i / 64) = Word(1) << (i % 64);
		std::vector<Word> keys(rows);
		Swaps swaps;
		alignas(64) Word table[PackedProduct::offset(10)]{};
		for (int j = 0; j < rows / 64; ++j) {
			int first = j * 64;
			Word* col = at(work, 0, j);
			Word basis[64]{}, inverse[64]{}, missing = ~Word(0);
			for (int i = first; missing && i < rows; ++i) {
				int t = i < first + 64 ? i - first : std::countr_zero(missing);
				Word x = col[i * 8], y = Word(1) << t;
				while (x) {
					int k = std::countr_zero(x);
					if (!basis[k]) {
						basis[k] = x;
						inverse[k] = y;
						missing ^= Word(1) << t;
						if (i != first + t) {
							for (int s = 0; s < width; s += 8) {
								Word* p = work + s * rows;
								std::swap_ranges(p + i * 8, p + i * 8 + 8, p + (first + t) * 8);
							}
							swaps.emplace_back(i, first + t);
						}
						break;
					}
					x ^= basis[k];
					y ^= inverse[k];
				}
			}
			if (missing) return false;
			for (int k = 63; k >= 0; --k) {
				for (Word x = basis[k] & (basis[k] - 1); x; x &= x - 1)
					inverse[k] ^= inverse[std::countr_zero(x)];
			}
			Word small[8][256];
			for (int g = 0; g < 8; ++g) {
				small[g][0] = 0;
				for (int k = 0; k < 8; ++k) for (int i = 0; i < (1 << k); ++i)
					small[g][i + (1 << k)] = small[g][i] ^ inverse[8 * g + k];
			}
			Word outside = 0;
			for (int i = 0; i < rows; ++i) {
				Word key = col[i * 8], value = 0;
#pragma GCC unroll 8
				for (int g = 0; g < 8; ++g) value ^= small[g][(key >> (g * 8)) & 255];
				keys[i] = value;
				if (unsigned(i - first) >= 64) outside |= key;
			}
			std::copy_n(inverse, 64, keys.data() + first);
			for (int s = 0; s < width; s += 8) {
				Word* p = work + s * rows;
				Word* src = p + first * 8;
				PackedProduct::build(table, src, 8);
				std::fill_n(src, 64 * 8, Word(0));
				if (outside) PackedProduct::accumulate(keys.data(), p, table, rows);
				else PackedProduct::accumulate(inverse, src, table, 64);
			}
			for (int i = 0; i < rows; ++i) col[i * 8] = keys[i];
		}
		restore(work, keys.data(), swaps);
		return true;
	}
	bool invert(const Word* input, Word* result) const {
		std::vector<Word> memory(rows * width + 7);
		auto* work = memory.data() + ((-reinterpret_cast<std::uintptr_t>(memory.data()) & 63) / sizeof(Word));
		int stride = rows / 64;
		for (int i = 0; i < n; ++i) for (int j = 0; j < stride; j += 8)
			std::copy_n(input + i * stride + j, std::min(8, stride - j), at(work, i, j));
		if (!run(work)) return false;
		for (int i = 0; i < n; ++i) for (int j = 0; j < stride; j += 8)
			std::copy_n(at(work, i, j), std::min(8, stride - j), result + i * stride + j);
		return true;
	}
};
#pragma GCC pop_options
#endif

template<bool flip>
inline void add_selected_rows(const Word* a, const Word* b, Word* c, int n, int inner, std::size_t out) {
	std::size_t left = words(inner);
	std::vector<Word> sum;
	if constexpr (flip) {
		sum.resize(out);
		for (int k = 0; k < inner; ++k) xor_row(sum.data(), b + std::size_t(k) * out, 0, int(out));
	}
	for (int i = 0; i < n; ++i) {
		const Word* row = a + std::size_t(i) * left;
		Word* __restrict__ target = c + std::size_t(i) * out;
		if constexpr (flip) std::copy(sum.begin(), sum.end(), target);
		auto consume = [&](std::size_t j) {
			Word value = row[j] ^ -Word(flip);
			if (j + 1 == left && (inner & 63)) value &= mask(inner & 63);
			while (value) {
				std::size_t k = j * 64 + std::countr_zero(value);
				xor_row(target, b + k * out, 0, int(out));
				value &= value - 1;
			}
		};
		std::size_t j = 0;
#if CP_GCC_X86 && defined(__AVX2__)
		for (; j + 32 <= left; j += 32) {
			unsigned active = 0;
			for (int t = 0; t < 32; t += 4) {
				auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(row + j + t));
				auto empty = _mm256_cmpeq_epi64(x, _mm256_set1_epi64x(-int(flip)));
				active |= unsigned(_mm256_movemask_pd(_mm256_castsi256_pd(empty)) ^ 15) << t;
			}
			while (active) {
				consume(j + std::countr_zero(active));
				active &= active - 1;
			}
		}
#endif
		for (; j < left; ++j) consume(j);
	}
}

inline std::vector<Word> multiply(const std::vector<Word>& a, const std::vector<Word>& b, int n, int inner, int m) {
	std::size_t left = words(inner), out = words(m);
	std::vector<Word> result(std::size_t(n) * out);
	if (!n || !inner || !m) return result;
	std::uint64_t count = 0;
	bool inspect = m <= 16 || (n >= 128 && inner >= 16 && m >= 64);
	if (inspect) for (Word value : a) count += std::popcount(value);
	if (inspect && !count) return result;
	if (n >= 128 && inner >= 16 && m >= 64) {
		std::uint64_t existing = std::min(count, ((std::uint64_t(inner) + 7) / 8) * (std::uint64_t(n) + 256));
		std::uint64_t complement = std::uint64_t(n) * inner - count + inner + n;
		if (complement * 2 < existing) {
			add_selected_rows<true>(a.data(), b.data(), result.data(), n, inner, out);
			if (m & 63) for (int i = 0; i < n; ++i) result[std::size_t(i) * out + out - 1] &= mask(m & 63);
			return result;
		}
	}
	if (m <= 16 && count > std::uint64_t(n) * m * left + std::uint64_t(inner) * 4) {
		auto transposed = transpose(b, inner, m);
		for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) {
			Word value = 0;
			for (std::size_t k = 0; k < left; ++k) value ^= a[std::size_t(i) * left + k] & transposed[std::size_t(j) * left + k];
			if (std::popcount(value) & 1) result[std::size_t(i)] |= Word(1) << j;
		}
		return result;
	}
	bool table_mode = n >= 128 && inner >= 16 && m >= 64 && count > ((std::uint64_t(inner) + 7) / 8) * (std::uint64_t(n) + 256);
#if CP_GCC_X86
	if (table_mode && std::min({n, inner, m}) >= 512 && std::max({n, inner, m}) <= 8192 &&
		n <= 4 * m && __builtin_cpu_supports("avx2")) {
		PackedProduct(n, inner, m).multiply(a.data(), b.data(), result.data(), n, inner, m);
		return result;
	}
#endif
	if (table_mode) {
		bool fused = inner >= 64 && out <= 64;
		std::vector<Word> table(std::size_t(fused ? 2048 : 256) * out);
		int begin = 0;
		if (fused) for (; inner - begin >= 64; begin += 64) {
			for (unsigned group = 0; group < 8; ++group) {
				Word* base = table.data() + std::size_t(group) * 256 * out;
				for (unsigned pattern = 1; pattern < 256; ++pattern) {
					unsigned previous = pattern & (pattern - 1), k = std::countr_zero(pattern);
					Word* __restrict__ to = base + std::size_t(pattern) * out;
					const Word* __restrict__ from = base + std::size_t(previous) * out;
					const Word* __restrict__ row = b.data() + std::size_t(begin + int(group * 8 + k)) * out;
					for (std::size_t j = 0; j < out; ++j) to[j] = from[j] ^ row[j];
				}
			}
			for (int i = 0; i < n; ++i) {
				Word selectors = a[std::size_t(i) * left + unsigned(begin) / 64];
				const Word* source[8];
				for (unsigned group = 0; group < 8; ++group)
					source[group] = table.data() + (std::size_t(group) * 256 + ((selectors >> (group * 8)) & 255)) * out;
				Word* __restrict__ to = result.data() + std::size_t(i) * out;
				auto a0 = source[0], a1 = source[1], a2 = source[2], a3 = source[3];
				auto a4 = source[4], a5 = source[5], a6 = source[6], a7 = source[7];
				for (std::size_t j = 0; j < out; ++j) to[j] ^= a0[j] ^ a1[j] ^ a2[j] ^ a3[j] ^ a4[j] ^ a5[j] ^ a6[j] ^ a7[j];
			}
		}
		for (; begin < inner;) {
			int width = std::min(8, inner - begin);
			for (unsigned pattern = 1; pattern < (1U << width); ++pattern) {
				unsigned previous = pattern & (pattern - 1), k = std::countr_zero(pattern);
				Word* __restrict__ to = table.data() + std::size_t(pattern) * out;
				const Word* __restrict__ from = table.data() + std::size_t(previous) * out;
				const Word* __restrict__ row = b.data() + std::size_t(begin + k) * out;
				for (std::size_t j = 0; j < out; ++j) to[j] = from[j] ^ row[j];
			}
			for (int i = 0; i < n; ++i) {
				unsigned pattern = unsigned(a[std::size_t(i) * left + unsigned(begin) / 64] >> (begin & 63)) & ((1U << width) - 1);
				if (pattern) xor_row(result.data() + std::size_t(i) * out, table.data() + std::size_t(pattern) * out, 0, int(out));
			}
			begin += width;
		}
	} else {
		add_selected_rows<false>(a.data(), b.data(), result.data(), n, inner, out);
	}
	if (m & 63) for (int i = 0; i < n; ++i) result[std::size_t(i) * out + out - 1] &= mask(m & 63);
	return result;
}
}

#endif

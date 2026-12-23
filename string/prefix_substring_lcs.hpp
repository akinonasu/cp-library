#ifndef PREFIX_SUBSTRING_LCS_HPP
#define PREFIX_SUBSTRING_LCS_HPP

#include "../components/sequence_span.hpp"
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <vector>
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

#endif

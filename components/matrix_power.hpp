#ifndef MATRIX_POWER_HPP
#define MATRIX_POWER_HPP

#include "matrix_arithmetic.hpp"
#include "matrix_elimination_modular.hpp"
#include <bit>
#include <optional>
#include <span>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace matrix_detail {
constexpr bool prime_modulus(uint32_t p) {
	if (p < 2 || p % 2 == 0) return p == 2;
	if (p % 3 == 0) return p == 3;
	for (uint32_t d = 5; uint64_t(d) * d <= p; d += 6)
		if (p % d == 0 || p % (d + 2) == 0) return false;
	return true;
}

template <class T>
struct FrobeniusPower {
	using Ops = ModularField<T>;
	using V = uint32_t;
	using Row = vector<V>;
	static constexpr int count = ModularElimination<Ops>::batch;
	int n, work = 0;
	vector<Row> basis, reduced;
	vector<int> pivots;
	Row transpose, upper, inverses;
	vector<int32_t> packed;
	int block = 0;
	uint64_t random = 0x243f6a8885a308d3ULL;
	explicit FrobeniusPower(std::span<const T> a, int size) : n(size), transpose(a.size()), upper(a.size()), inverses(size) {
		for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) transpose[size_t(j) * n + i] = a[size_t(i) * n + j].val();
	}
	Row seed() {
		Row x(n);
		for (auto &v : x) {
			random ^= random << 7;
			random ^= random >> 9;
			v = random % Ops::mod;
		}
		return x;
	}
	Row apply(const Row &x) const {
		Row result(n);
#if CP_GNU_X86
		if (block) {
			vector<int32_t> centered(n);
			for (int i = 0; i < n; ++i) centered[i] = center<Ops::mod>(x[i]);
#if CP_LIBRARY_AVX512
			if (block == 16) product_packed_avx512<Ops::mod, 1>(centered.data(), packed.data(), result.data(), 1, n, n);
			else
#endif
			product_packed_avx2<Ops::mod, 1>(centered.data(), packed.data(), result.data(), 1, n, n);
			return result;
		}
#endif
		std::array<const V *, count> source;
		for (int i = 0; i < n; i += count) {
			int used = min(count, n - i);
			for (int j = 0; j < used; ++j) source[j] = transpose.data() + size_t(i + j) * n;
			ModularElimination<Ops>::update(result.data(), source.data(), x.data() + i, used, 0, n);
		}
		return result;
	}
	optional<Row> chain(Row x, int first = 0) {
		while (++work <= 4 * n) {
			const int m = int(basis.size());
			Row y = x, factors(m);
			std::array<const V *, count> source;
			std::array<V, count> coeff;
			for (int j = 0; j < m; j += count) {
				int used = min(count, m - j);
				for (int u = 0; u < used; ++u) {
					int p = pivots[j + u];
					uint64_t value = y[p];
					for (int k = 0; k < u; ++k) value += uint64_t(source[k][p]) * coeff[k];
					V factor = factors[j + u] = value % Ops::mod;
					coeff[u] = Ops::neg(factor);
					source[u] = reduced[j + u].data();
				}
				ModularElimination<Ops>::update(y.data(), source.data(), coeff.data(), used, 0, n);
			}
			int p = 0;
			while (p < n && !y[p]) ++p;
			if (p == n) {
				for (int i = m - 1; i >= first; --i) {
					V sum = Ops::dot(upper.data() + size_t(i) * n + i + 1, factors.data() + i + 1, m - i - 1);
					factors[i] = Ops::mul(Ops::add(factors[i], Ops::neg(sum)), inverses[i]);
				}
				for (auto &value : factors) value = Ops::neg(value);
				factors.push_back(1);
				return factors;
			}
			for (int j = 0; j < m; ++j) upper[size_t(j) * n + m] = factors[j];
			upper[size_t(m) * n + m] = y[p];
			inverses[m] = Ops::inv(y[p]);
			Ops::scale(y.data() + p, n - p, inverses[m]);
			pivots.push_back(p);
			reduced.push_back(std::move(y));
			basis.push_back(std::move(x));
			x = apply(basis.back());
		}
		return nullopt;
	}
	static Row power(const Row &r, uint64_t k) {
		int d = int(r.size());
		if (d == 1) {
			V v = k ? r[0] : 1;
			for (auto bit = std::bit_floor(k) >> 1; bit; bit >>= 1) {
				v = Ops::mul(v, v);
				if (bit & k) v = Ops::mul(v, r[0]);
			}
			return {v};
		}
		int bits = 0;
		while ((k >> bits) >= r.size()) ++bits;
		Row p((k >> bits) + 1);
		p.back() = 1;
		while (bits) {
			int m = int(p.size()), shift = (k >> --bits) & 1;
			Row rev(p.rbegin(), p.rend()), q(2 * m - 1 + shift);
			for (int i = 0; i < 2 * m - 1; ++i) {
				int l = std::max(0, i + 1 - m);
				V v = Ops::dot(p.data() + l, rev.data() + (m - 1 - i + l), (i + 1) / 2 - l);
				v = Ops::add(v, v);
				q[i + shift] = i & 1 ? v : Ops::add(v, Ops::mul(p[i / 2], p[i / 2]));
			}
			for (int i = int(q.size()) - 1; i >= d; --i)
				if (q[i]) Ops::axpy(q.data() + i - d, r.data(), d, q[i]);
			q.resize(min(r.size(), q.size()));
			p.swap(q);
		}
		p.resize(d);
		return p;
	}
	static Row power_sum(const Row &r, uint64_t k) {
		Row extended(r.size() + 1);
		extended[0] = Ops::neg(r[0]);
		for (size_t i = 1; i < r.size(); ++i) extended[i] = Ops::add(r[i - 1], Ops::neg(r[i]));
		extended.back() = Ops::add(r.back(), 1);
		auto p = power(extended, k);
		for (size_t i = r.size(); i > 1; --i) p[i - 1] = Ops::add(p[i - 1], p[i]);
		p.erase(p.begin());
		return p;
	}
	optional<vector<Row>> decompose(bool diagonal = true) {
#if CP_GNU_X86
		if (n >= 32 && avx2()) {
			block = avx512_product() ? 16 : 8;
			packed.resize(transpose.size());
			pack_columns<Ops::mod>(packed.data(), transpose, n, n, block);
		}
#endif
		for (int attempt = 0; attempt < 3; ++attempt) {
			basis.clear(), reduced.clear(), pivots.clear();
			work = 0;
			vector<Row> relations;
			bool valid = true;
			while (int(basis.size()) < n) {
				const int start = int(basis.size());
				Row x = seed();
				if (!diagonal) for (int p : pivots) x[p] = 0;
				auto rec = chain(std::move(x), diagonal ? 0 : start);
				if (!rec) { valid = false; break; }
				if (int(basis.size()) == start) {
					Row x(n);
					int p = 0;
					while (std::find(pivots.begin(), pivots.end(), p) != pivots.end()) ++p;
					x[p] = 1;
					rec = chain(std::move(x), diagonal ? 0 : start);
					if (!rec) { valid = false; break; }
				}
				const int d = int(basis.size()) - start;
				if (!diagonal && !start && d <= 2) return nullopt;
				if (diagonal && std::any_of(rec->begin(), rec->begin() + start, [](V v) { return v != 0; })) {
					Row remainder = *rec, quotient(start + 1);
					for (int i = int(remainder.size()) - 1; i >= d; --i) {
						V factor = remainder[i];
						quotient[i - d] = factor;
						Ops::axpy(remainder.data() + i - d, rec->data() + start, d + 1, Ops::neg(factor));
					}
					Row x = basis[start];
					for (int j = 0; j < start; ++j) if (quotient[j]) Ops::axpy(x.data(), basis[j].data(), n, quotient[j]);
					basis.resize(start), reduced.resize(start), pivots.resize(start);
					rec = chain(std::move(x));
					if (!rec || int(basis.size()) != start + d || std::any_of(rec->begin(), rec->begin() + start, [](V v) { return v != 0; })) {
						valid = false;
						break;
					}
				}
				Row relation(d);
				for (int i = 0; i < d; ++i) relation[i] = Ops::neg((*rec)[start + i]);
				relations.push_back(std::move(relation));
			}
			if (!valid) continue;
			return relations;
		}
		return nullopt;
	}
	optional<vector<T>> characteristic() {
		bool upper_triangular = true, lower_triangular = true;
		for (int i = 0; i < n && (upper_triangular || lower_triangular); ++i) for (int j = 0; j < i; ++j) {
			upper_triangular &= transpose[size_t(j) * n + i] == 0;
			lower_triangular &= transpose[size_t(i) * n + j] == 0;
		}
		if (upper_triangular || lower_triangular) {
			Row p{1};
			for (int i = 0; i < n; ++i) {
				Row next(p.size() + 1);
				std::copy(p.begin(), p.end(), next.begin() + 1);
				Ops::axpy(next.data(), p.data(), int(p.size()), Ops::neg(transpose[size_t(i) * n + i]));
				p = std::move(next);
			}
			vector<T> result(p.size());
			for (size_t i = 0; i < p.size(); ++i) result[i] = T::raw(p[i]);
			return result;
		}
		auto relations = decompose(false);
		if (!relations) return nullopt;
		Row p{1};
		for (const auto &relation : *relations) {
			const int d = int(relation.size());
			Row next(p.size() + d);
			for (int i = 0; i < int(p.size()); ++i) {
				next[i + d] = Ops::add(next[i + d], p[i]);
				if (p[i]) Ops::axpy(next.data() + i, relation.data(), d, Ops::neg(p[i]));
			}
			p = std::move(next);
		}
		vector<T> result(p.size());
		for (size_t i = 0; i < p.size(); ++i) result[i] = T::raw(p[i]);
		return result;
	}
	template<auto evaluate = power>
	optional<vector<T>> run(uint64_t exponent) {
		auto relations = decompose();
		if (!relations) return nullopt;
		Row columns(size_t(n) * n);
		int start = 0;
#if CP_GNU_X86
		constexpr int batch = 32;
		vector<int32_t> rows;
#endif
		for (const auto &relation : *relations) {
			const int d = int(relation.size());
			Row p = evaluate(relation, exponent);
#if CP_GNU_X86
			if (block && d >= 8) {
				rows.resize(size_t(min(batch, d)) * d);
				auto *to = packed.data();
				for (int j = 0; j < n; j += block) {
					const int width = min(block, n - j);
					for (int i = 0; i < d; ++i) for (int t = 0; t < width; ++t)
						*to++ = center<Ops::mod>(basis[start + i][j + t]);
				}
			}
#endif
			for (int j = 0; j < d; ++j) {
#if CP_GNU_X86
				if (block && d >= 8) {
					int at = j % batch;
					for (int i = 0; i < d; ++i) rows[size_t(at) * d + i] = center<Ops::mod>(p[i]);
					if (at + 1 == batch || j + 1 == d) {
						auto *to = columns.data() + size_t(start + j - at) * n;
#if CP_LIBRARY_AVX512
						if (block == 16) product_packed_avx512<Ops::mod>(rows.data(), packed.data(), to, at + 1, d, n);
						else
#endif
						product_packed_avx2<Ops::mod>(rows.data(), packed.data(), to, at + 1, d, n);
					}
				} else
#endif
				{
					auto *to = columns.data() + size_t(start + j) * n;
					for (int i = 0; i < d; ++i) if (p[i]) Ops::axpy(to, basis[start + i].data(), n, p[i]);
				}
				if (j + 1 == d) break;
				V lead = p.back();
				std::move_backward(p.begin(), p.end() - 1, p.end());
				p[0] = 0;
				if (lead) Ops::axpy(p.data(), relation.data(), d, lead);
			}
			start += d;
		}
		for (int j = 0; j < n; ++j) {
			auto *column = columns.data() + size_t(j) * n;
			for (int i = 0; i < j; ++i) if (upper[size_t(i) * n + j])
				Ops::axpy(column, columns.data() + size_t(i) * n, n, Ops::neg(upper[size_t(i) * n + j]));
			Ops::scale(column, n, inverses[j]);
		}
		for (int j = n - 1; j >= 0; --j) {
			auto *column = columns.data() + size_t(j) * n;
			for (int i = j + 1; i < n; ++i) if (reduced[j][pivots[i]])
				Ops::axpy(column, columns.data() + size_t(i) * n, n, Ops::neg(reduced[j][pivots[i]]));
		}
		vector<T> result(columns.size());
		for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j)
			result[size_t(i) * n + pivots[j]] = T::raw(columns[size_t(j) * n + i]);
		return result;
	}
};
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif

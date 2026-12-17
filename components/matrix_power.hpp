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
	if (p < 2) return false;
	for (uint32_t d = 2; uint64_t(d) * d <= p; ++d) if (p % d == 0) return false;
	return true;
}

template <class T>
struct FrobeniusPower {
	using Ops = ModularField<T>;
	using V = uint32_t;
	using Row = vector<V>;
	using Rows = vector<Row>;
	using Engine = ModularElimination<Ops>;
	static constexpr int count = Engine::batch;
	using Sources = const V *[count];
	using Coeff = V[count];
	int n;
	Rows basis, reduced;
	vector<int> pivots;
	Row transpose, upper, inverses;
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
	template <class Source>
	void apply(V *result, const Row &x, Source row) const {
		Sources source;
		for (int i = 0; i < int(x.size()); i += count) {
			int used = min(count, int(x.size()) - i);
			for (int j = 0; j < used; ++j) source[j] = row(i + j);
			Engine::update(result, source, x.data() + i, used, 0, n);
		}
	}
	Row chain(Row x, int first) {
		for (;;) {
			const int m = int(basis.size());
			Row y = x, factors(m);
			Sources source;
			Coeff coeff;
			for (int j = 0; j < m; j += count) {
				int used = min(count, m - j), begin = n;
				for (int u = 0; u < used; ++u) {
					int p = pivots[j + u];
					begin = min(begin, p);
					uint64_t value = y[p];
					for (int k = 0; k < u; ++k) value += uint64_t(source[k][p]) * coeff[k];
					V factor = factors[j + u] = value % Ops::mod;
					coeff[u] = Ops::neg(factor);
					source[u] = reduced[j + u].data();
				}
				Engine::update(y.data() + begin, source, coeff, used, begin, n - begin);
			}
			int p = 0;
			while (p < n && !y[p]) ++p;
			if (p == n) {
				for (int i = m - 1; i >= first; --i) {
					factors[i] = Ops::mul(factors[i], inverses[i]);
					if (factors[i]) Ops::axpy(factors.data() + first, upper.data() + size_t(i) * n + first, i - first, Ops::neg(factors[i]));
				}
				for (auto &value : factors) value = Ops::neg(value);
				factors.push_back(1);
				return factors;
			}
			std::copy_n(factors.data(), m, upper.data() + size_t(m) * n);
			upper[size_t(m) * n + m] = y[p];
			inverses[m] = Ops::inv(y[p]);
			Ops::scale(y.data() + p, n - p, inverses[m]);
			pivots.push_back(p);
			reduced.push_back(std::move(y));
			basis.push_back(std::move(x));
			x.assign(n, 0);
			apply(x.data(), basis.back(), [&](int i) { return transpose.data() + size_t(i) * n; });
		}
	}
	static Row power(const Row &r, uint64_t k) {
		int d = int(r.size());
		if (d == 1) {
			V x = r[0], v = 1;
			for (; k; k >>= 1, x = Ops::mul(x, x)) if (k & 1) v = Ops::mul(v, x);
			return {v};
		}
		int bits = std::bit_width(k / d);
		Row p((k >> bits) + 1), b(d + 2 * count - 2), ext(d + count - 1);
		p.back() = 1;
		std::copy(r.begin(), r.end(), ext.begin() + count - 1);
		Sources terms, rows;
		for (int j = 0; j < count; ++j) {
			terms[j] = b.data() + count - 1 - j;
			rows[j] = ext.data() + count - 1 - j;
		}
		while (bits) {
			int m = int(p.size()), shift = (k >> --bits) & 1;
			Row q(2 * m - 1 + shift);
			std::copy_n(p.begin(), m, b.begin() + count - 1);
			for (int i = 0; i < m; i += count) {
				int used = min(count, m - i);
				Engine::update(q.data() + shift + i, terms, p.data() + i, used, 0, m + used - 1);
			}
			for (int i = int(q.size()); i > d;) {
				int used = min(count, i - d);
				i -= used;
				Coeff c;
				for (int j = used - 1; j >= 0; --j) {
					uint64_t x = q[i + j];
					for (int t = j + 1; t < used; ++t) x += uint64_t(c[t]) * r[d + j - t];
					c[j] = x % Ops::mod;
				}
				Engine::update(q.data() + i - d, rows, c, used, 0, d);
			}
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
	optional<Rows> decompose(bool diagonal = true) {
		for (int attempt = 0; attempt < 3; ++attempt) {
			basis.clear(), reduced.clear(), pivots.clear();
			Rows relations;
			bool valid = true;
			while (int(basis.size()) < n) {
				const int start = int(basis.size());
				auto x = seed();
				if (!diagonal) for (int p : pivots) x[p] = 0;
				auto rec = chain(std::move(x), diagonal ? 0 : start);
				if (int(basis.size()) == start) {
					Row x(n);
					int p = 0;
					while (std::find(pivots.begin(), pivots.end(), p) != pivots.end()) ++p;
					x[p] = 1;
					rec = chain(std::move(x), diagonal ? 0 : start);
				}
				const int d = int(basis.size()) - start;
				if (!diagonal && !start && d <= 2) return nullopt;
				if (diagonal && start) {
					int at = 0;
					for (const auto &prior : relations) {
						int end = at + int(prior.size());
						for (int j = end - 1; j >= at + d; --j) if (V c = rec[j]) {
							Ops::axpy(rec.data() + j - d, rec.data() + start, d, Ops::neg(c));
							for (int k = 0; k < d; ++k) {
								int i = j - d + k;
								Ops::axpy(basis[start + k].data(), basis[i].data(), n, c);
								Ops::axpy(upper.data() + size_t(start + k) * n, upper.data() + size_t(i) * n, i + 1, c);
							}
						}
						for (int j = at; j < min(end, at + d); ++j) if (rec[j]) valid = false;
						at = end;
					}
					if (!valid) break;
				}
				Row relation(d);
				for (int i = 0; i < d; ++i) relation[i] = Ops::neg(rec[start + i]);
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
		optional<Rows> relations;
		if (upper_triangular || lower_triangular) {
			relations.emplace();
			for (int i = 0; i < n; ++i) relations->push_back({transpose[size_t(i) * n + i]});
		} else relations = decompose(false);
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
		for (const auto &relation : *relations) {
			const int d = int(relation.size());
			Row p = evaluate(relation, exponent);
			for (int j = 0; j < d; ++j) {
				apply(columns.data() + size_t(start + j) * n, p, [&](int i) { return basis[start + i].data(); });
				if (j + 1 == d) break;
				V lead = p.back();
				std::move_backward(p.begin(), p.end() - 1, p.end());
				p[0] = 0;
				if (lead) Ops::axpy(p.data(), relation.data(), d, lead);
			}
			start += d;
		}
		for (int rev : {0, 1}) for (int t = 0; t < n; ++t) {
			int j = rev ? n - 1 - t : t;
			V *column = columns.data() + size_t(j) * n;
			Sources source;
			Coeff coeff;
			for (int k = 0; k < t; k += count) {
				int used = min(count, t - k);
				for (int u = 0; u < used; ++u) {
					int i = rev ? n - 1 - k - u : k + u;
					source[u] = columns.data() + size_t(i) * n;
					coeff[u] = Ops::neg(rev ? reduced[j][pivots[i]] : upper[size_t(j) * n + i]);
				}
				Engine::update(column, source, coeff, used, 0, n);
			}
			if (!rev) Ops::scale(column, n, inverses[j]);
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

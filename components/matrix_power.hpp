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
	static int padded(int n) { return (n + 15) & ~15; }
	int n, stride = padded(n);
	Rows basis;
	vector<int> pivots;
	Row matrix, inverses;
	uint64_t random = 0x243f6a8885a308d3ULL;
	explicit FrobeniusPower(std::span<const T> a, int size)
		: n(size), matrix(residues(a, size_t(n) * (stride - n))), inverses(size) {}
	V *tail(Row &x) { return x.data() + x.size() - stride; }
	V *upper_row(size_t i) { return basis[i].data() + stride; }
	static optional<vector<T>> functional(std::span<const T> a, int n, uint64_t k) {
		using Edge = std::pair<int, V>;
		vector<Edge> f(n);
		for (int i = 0; i < n; ++i) {
			for (int j = 0; j < n; ++j) if (V x = a[size_t(i) * n + j].val()) {
				if (f[i].second) return nullopt;
				f[i] = {j, x};
			}
		}
		vector<Edge> p(n), next(n);
		for (int i = 0; i < n; ++i) p[i] = {i, 1};
		auto step = [&](Edge e) {
			auto [j, x] = f[e.first];
			return Edge{j, Ops::mul(e.second, x)};
		};
		for (; k; k >>= 1) {
			if (k & 1) for (Edge &e : p) e = step(e);
			if (k == 1) break;
			std::transform(f.begin(), f.end(), next.begin(), step);
			f.swap(next);
		}
		vector<T> result(a.size(), T(0));
		for (int i = 0; i < n; ++i) result[size_t(i) * n + p[i].first] = T::raw(p[i].second);
		return result;
	}
	Row chain(int skip, int first, bool unit) {
		int prefix = 0;
		while (prefix < skip && pivots[prefix] == prefix) ++prefix;
		auto space = [&](int m) { return 2 * size_t(stride) + count + m - prefix; };
		Row x(space(skip));
		for (int p : pivots) x[p] = 1;
		V any = 0;
		int pos = 0;
		for (int i = n - 1; i >= 0; --i) {
			if (x[i]) {
				x[i] = 0;
				continue;
			}
			pos = i;
			if (unit) continue;
			random ^= random << 7;
			random ^= random >> 9;
			any |= (x[i] = random % Ops::mod);
		}
		if (!any) x[pos] = 1;
		for (;;) {
			const int m = int(basis.size());
			V *y = tail(x);
			std::copy_n(x.data(), stride, y);
			V *factors = x.data() + stride;
			Sources source;
			Coeff coeff;
			for (int j = std::exchange(skip, 0); j < m; j += count) {
				int used = min(count, m - j), begin = min(prefix, j);
				for (int u = 0; u < used; ++u) {
					coeff[u] = y[pivots[j + u]];
					source[u] = tail(basis[j + u]);
				}
				Engine::update(y + begin, source, coeff, used, begin, stride - begin);
			}
			std::copy(y, y + prefix, factors);
			for (int i = prefix; i < m; ++i) factors[i] = std::exchange(y[pivots[i]], V{});
			int p = prefix;
			while (p < n && !y[p]) ++p;
			if (p == n) {
				for (int i = m - 1; i >= first; --i) {
					factors[i] = Ops::mul(factors[i], inverses[i]);
					if (factors[i]) Ops::axpy(factors + first, upper_row(i) + first, i - first, Ops::neg(factors[i]));
				}
				return Row(factors, factors + m);
			}
			std::fill(factors + m + 1, y + prefix, 0);
			factors[m] = y[p];
			inverses[m] = Ops::inv(y[p]);
			y[p] = 0;
			Ops::scale(y + p, n - p, Ops::neg(inverses[m]));
			if (prefix == m && p == m) ++prefix;
			pivots.push_back(p);
			for (int i = m - m % count; i < m; ++i)
				if (V v = tail(basis[i])[p]) Ops::axpy(tail(basis[i]) + p, y + p, n - p, v);
			basis.push_back(std::move(x));
			x.assign(space(m + 1), 0);
			if (std::exchange(unit, false)) std::copy_n(matrix.data() + size_t(pos) * n, n, x.data());
#if CP_LIBRARY_AVX512
			else if (n >= 96 && avx512_product())
				product_packed_avx512<Ops::mod, 13>(basis.back().data(), matrix.data(), x.data(), stride / 16, n, 16);
#endif
			else for (int i = 0; i < n; i += count) {
				int len = min(count, n - i);
				for (int j = 0; j < len; ++j) source[j] = matrix.data() + size_t(i + j) * n;
				Engine::update(x.data(), source, basis.back().data() + i, len, 0, stride);
			}
		}
	}
	static Row power(const Row &r, uint64_t k) {
		int d = int(r.size());
		if (d == 1) {
			V x = r[0], v = 1;
			if (k && x < 2) return {x};
			for (; k; k >>= 1, x = Ops::mul(x, x)) if (k & 1) v = Ops::mul(v, x);
			return {v};
		}
		int bits = std::bit_width(k / d), width = padded(d);
		Row p((k >> bits) + 1), q, b(d + 2 * count - 2 + 15), remainders(size_t(width) * min(count, d));
		p.back() = 1;
		V *w = b.data() + count - 1;
		Sources terms, rows;
		for (int j = 0; bits && j < min(d, count); ++j) {
			terms[j] = w - j;
			V *to = remainders.data() + size_t(j) * width;
			rows[j] = to;
			if (j) {
				std::copy_n(rows[j - 1], d - 1, to + 1);
				Ops::axpy(to, r.data(), d, rows[j - 1][d - 1]);
			} else std::copy(r.begin(), r.end(), to);
		}
		while (bits) {
			int m = int(p.size()), shift = (k >> --bits) & 1;
			int length = 2 * m - 1 + shift;
			q.assign(length + 15, 0);
			for (int i = count; i < m; ++i) w[i] = Ops::add(p[i], p[i]);
			for (int i = 0; i < m; i += count) {
				int used = min(count, m - i);
				std::copy_n(p.data() + i, used, w + i);
				Engine::update(q.data() + shift + 2 * i, terms, p.data() + i, used, i, padded(m - i + used - 1));
				std::fill_n(w + i, used, 0);
			}
			for (int i = length; i > d;) {
				int used = min(count, i - d);
				i -= used;
				Engine::update(q.data() + i - d, rows, q.data() + i, used, 0, width);
			}
			q.resize(min(d, length));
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
		basis.reserve(n), pivots.reserve(n);
		for (int attempt = 0; attempt < 3; ++attempt) {
			basis.clear(), pivots.clear();
			Rows relations;
			bool valid = true;
			while (int(basis.size()) < n) {
				const int start = int(basis.size());
				auto rec = chain(start, diagonal ? 0 : start, start && !attempt && relations.back().size() == 1);
				const int d = int(basis.size()) - start;
				if (!diagonal && !start && d <= 2) return nullopt;
				if (diagonal && start) {
					int at = 0;
					for (const auto &prior : relations) {
						int end = at + int(prior.size());
						for (int j = end - 1; j >= at + d; --j) if (V c = rec[j]) {
							Ops::axpy(rec.data() + j - d, rec.data() + start, d, c);
							for (int k = 0; k < d; ++k) {
								int i = j - d + k;
								Ops::axpy(basis[start + k].data(), basis[i].data(), stride + i + 1, Ops::neg(c));
							}
						}
						for (int j = at; j < min(end, at + d); ++j) if (rec[j]) valid = false;
						at = end;
					}
					if (!valid) break;
				}
				relations.emplace_back(rec.begin() + start, rec.end());
			}
			if (!valid) continue;
			return relations;
		}
		return nullopt;
	}
	optional<vector<T>> characteristic() {
		bool up = true, low = true;
		for (int i = 0; i < n && (up || low); ++i) for (int j = 0; j < i; ++j) {
			up &= matrix[size_t(i) * n + j] == 0;
			low &= matrix[size_t(j) * n + i] == 0;
		}
		optional<Rows> relations;
		if (up || low) {
			relations.emplace();
			for (int i = 0; i < n; ++i) relations->push_back({matrix[size_t(i) * n + i]});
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
	optional<vector<T>> run(uint64_t exponent, bool consume = false) {
		auto relations = decompose();
		if (!relations) return nullopt;
		Row columns, block(size_t(n) * count);
		if (consume) columns.swap(matrix);
		columns.assign(size_t(n) * stride, 0);
		auto at = [&](size_t j) { return columns.data() + j * stride; };
		V *f[count], c[count];
		Sources src;
		int start = 0;
		const Row *last = nullptr;
		Row p, lead, next;
		for (const auto &r : *relations) {
			int d = int(r.size());
			if (!last || *last != r) p = evaluate(r, exponent);
			last = &r;
			lead.resize(d), next.assign(2 * d, 0);
			for (int i = 0; i < d; ++i)
				lead[i] = Ops::add(p[d - i - 1], Ops::dot(lead.data(), r.data() + d - i, i));
			for (int i = 0; i < d;) {
				int len = min(count, d - i);
				for (int k = 0; k < len; ++k, ++i) {
					src[k] = basis[start + i].data();
					f[k] = block.data() + size_t(k) * n;
					V *x = next.data() + d - i;
					*x = p[i];
					Ops::axpy(x + 1, lead.data(), d - 1, r[i]);
					std::copy_n(x, d, f[k]);
				}
				Engine::update_many(at(start), d, stride, src, f, 0, len);
			}
			start += d;
		}
		for (int rev : {0, 1}) for (int t = 0; t < n;) {
			int first = t, len = rev ? (n - t - 1) % count + 1 : min(count, n - t);
			for (int u = 0; u < len; ++u, ++t) {
				int j = rev ? n - 1 - t : t;
				if (!rev) {
					for (int i = 0; i < u; ++i) c[i] = f[i][j];
					Engine::update(at(j), src, c, u, 0, stride);
					Ops::scale(at(j), n, inverses[j]);
				}
				src[u] = at(j);
				f[u] = block.data() + size_t(u) * n;
				for (int k = rev ? 0 : j + 1; k < (rev ? n - first - len : n); ++k)
					f[u][k] = rev ? tail(basis[k])[pivots[j]] : Ops::neg(upper_row(k)[j]);
			}
			int l = rev ? 0 : t;
			for (int i = 0; i < len; ++i) f[i] += l;
			Engine::update_many(at(l), n - t, stride, src, f, 0, len);
			if (!rev) for (int i = first; i + 1 < t; ++i) {
				for (int j = i + 1; j < t; ++j) c[j - i - 1] = tail(basis[i])[pivots[j]];
				Engine::update(at(i), src + (i + 1 - first), c, t - i - 1, 0, stride);
			}
		}
		basis.clear();
		vector<T> result(size_t(n) * n);
		for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i)
			result[size_t(pivots[j]) * n + i] = T::raw(at(j)[i]);
		return result;
	}
};
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif

#ifndef CP_FPS_COMPOSITIONAL_POWER_HPP
#define CP_FPS_COMPOSITIONAL_POWER_HPP

#include "../components/fps_compose_generic.hpp"
#include "../components/fps_projection_generic.hpp"
#include "multipoint_eval_geometric.hpp"
#include <cstdint>

namespace fps_detail::iteration {
using F = fps;
using U = std::uint64_t;

inline F exponential(mint t, int n) {
	const auto &inv = Operations<mint>::inverses(n);
	F f(n);
	f[0] = 1;
	for (int i = 1; i < n; ++i) f[i] = f[i - 1] * t * inv[i];
	return f;
}

inline F middle(const F &p, const F &v, int n, int r) {
	F a(p.rbegin(), p.rend());
	F z;
#if CP_GCC_LINUX64
	if (n >= 128 && NTT::vectorized()) {
		using namespace multiply_detail;
		int len = std::bit_ceil(unsigned(n));
		z = cyclic_prefix<Product>(a, std::span<const mint>(v).first(n), len, n, n);
	} else
#endif
		z = a * v.pre(n);
	return F(z.begin() + a.size() - 1, z.begin() + a.size() - 1 + r);
}

struct Flow {
	int g;
	mint c, b;

	struct Segment {
		F p, q, slope, offset;
	};

	Segment apply(F &x, const F &kernel, const F &weight, int start, int l, int r, F state, bool carry) const {
		const int n = r - l;
		const bool collect = !weight.empty();
		if (n <= 48) {
			Segment t;
			if (carry || collect) {
				t.p.resize(n + 1);
				t.p[0] = 1;
				t.q.resize(n);
			}
			if (collect) t.slope.resize(n), t.offset.resize(n);
			for (int j = 0; j < n; ++j) {
				int i = l + j;
				if (collect) {
					for (int k = 0; k <= j; ++k) {
						t.slope[k] += weight[i] * t.p[k];
						t.offset[k] += weight[i] * t.q[k];
					}
				}
				mint a = c * (start + i * g), e = i + 1 < int(x.size()) ? x[i + 1] + b * x[i] : mint(0);
				x[i] = state[0];
				for (int k = 0; k + j + 1 < n; ++k) state[k] = a * state[k + 1] - b * state[k] + e * kernel[k];
				if (carry || (collect && j + 1 < n)) {
					for (int k = j + 1; k > 0; --k) t.p[k] = a * t.p[k - 1] - b * t.p[k];
					for (int k = j; k > 0; --k) t.q[k] = a * t.q[k - 1] - b * t.q[k];
					t.p[0] *= -b;
					t.q[0] = e - b * t.q[0];
				}
			}
			return t;
		}
		int m = l + n / 2;
		auto left = apply(x, kernel, weight, start, l, m, state.pre(m - l), true);
		auto next = middle(left.p, state, n, r - m);
		next += middle(left.q, kernel, n, r - m);
		auto right = apply(x, kernel, weight, start, m, r, std::move(next), carry);
		if (collect) {
			left.slope += right.slope * left.p;
			left.offset += right.slope * left.q;
			left.offset += right.offset;
		}
		if (carry) {
			left.p *= right.p;
			left.q *= right.p;
			left.q += right.q;
		}
		return left;
	}

	F evaluate(F &x, int start, const F &kernel, const F &weight = {}) const {
		int n = x.size();
		if (b == 0 && n >= 32) {
			F scale(n, 1);
			for (int i = 1; i < n; ++i) scale[i] = scale[i - 1] * c * (start + (i - 1) * g);
			mint inverse = scale.back().inv();
			for (int i = n - 1; i > 0; --i) {
				x[i] *= inverse;
				inverse *= c * (start + (i - 1) * g);
			}
			F sum;
			if (!weight.empty()) {
				F w(n);
				for (int i = 0; i < n; ++i) w[n - 1 - i] = weight[i] * scale[i];
				sum = (x * w).pre(n);
				std::reverse(sum.begin(), sum.end());
			}
			x = (x * kernel.pre(n)).pre(n);
			for (int i = 0; i < n; ++i) x[i] *= scale[i];
			return sum;
		}
		mint initial = x[0];
		auto t = apply(x, kernel, weight, start, 0, x.size(), kernel.pre(x.size()) * initial, false);
		if (weight.empty()) return {};
		t.slope *= initial;
		t.slope += t.offset;
		return std::move(t.slope);
	}

	F advance(const F &j, int n, mint scale, mint time, const F &weights = {}, std::vector<F> *moments = nullptr) const {
		F h(n);
		auto kernel = exponential(time, (n - 2) / g + 1);
		mint factor = 1;
		for (int s = 1; s <= g; ++s) {
			factor *= scale;
			int len = (n - 1 - s) / g + 1;
			F x(len), w;
			if (moments) w.resize(len);
			for (int i = 0, d = s; i < len; ++i, d += g) {
				x[i] = j[d];
				if (moments) w[i] = weights[d];
			}
			auto sum = evaluate(x, s, kernel, w);
			if (moments) (*moments)[s % moments->size()] += sum;
			for (int i = 0; i < len; ++i) h[s + i * g] = factor * x[i];
		}
		return h;
	}
};

inline F residual(const F &f, const F &j, const F &h, int m, int n) {
	F e;
	if (std::all_of(j.begin() + 2, j.end(), [](mint x) { return x == 0; })) e = f.pre(n);
	else e = composition_fallback::compose(f, j, n);
	for (int i = m; i < n; ++i) e[i - m] = e[i] - h[i];
	e.resize(n - m);
	return e.div_series(h.pre(n - m + 1).diff(), n - m);
}

inline void correct(F &j, const F &u, int d, int n) {
	auto derivative = j.diff();
	auto delta = derivative.pre(n - d) * u;
	if (2 * d < n) {
		int len = n - 2 * d;
		auto v = u.pre(len);
		auto square = (v * v).pre(len) * derivative.pre(len + 1).diff();
		for (int i = 0; i < len; ++i) delta[d + i] += square[i] * mint::raw((mint::mod() + 1) / 2);
	}
	j.resize(n);
	for (int i = d; i < n; ++i) j[i] += delta[i - d];
}

inline F inverse_substitute(const F &h, const F &j, const F &u) {
	int d = h.size() - 1;
	auto w = (h.diff().pre(d) * u).pre(d);
	std::reverse(w.begin(), w.end());
	auto z = composition_fallback::power_projection(j, w, d);
	const auto &inv = Operations<mint>::inverses(d);
	F result(d + 1);
	for (int i = 1; i <= d; ++i) result[i] = z[d - i] * inv[i];
	return result;
}

inline F inverse_weight(const F &j) {
	F v(j.begin() + 1, j.end());
	return v.pow(mint::mod() - int(v.size()));
}

struct Coordinates {
	F j{0, 1}, powers, reciprocal, tail;
	Flow flow{};
	int order = 0;

	explicit Coordinates(const F &f) {
		int n = f.size();
		powers.resize(n);
		powers[0] = 1;
		reciprocal.resize(n);
		mint product = 1;
		for (int i = 1; i < n; ++i) {
			powers[i] = powers[i - 1] * f[1];
			if (powers[i] == 1) {
				if (!order) order = i;
			} else {
				reciprocal[i] = product;
				product *= powers[i] - 1;
			}
		}
		product = product.inv();
		for (int i = n - 1; i; --i) if (powers[i] != 1) {
			reciprocal[i] *= product;
			product *= powers[i] - 1;
		}
		int m = 2;
		while (m < n && f[m] == 0) ++m;
		j.resize(m);
		if (m < n && powers[m - 1] == 1) {
			seed(f, m - 1);
			lift(f);
			return;
		}
		while (m < n) {
			int next = n;
			while ((next + 2) / 2 > m) next = (next + 2) / 2;
			F h(next);
			for (int i = 1; i < m; ++i) h[i] = powers[i] * j[i];
			auto v = residual(f, j, h, m, next);
			int i = m;
			for (; i < next; ++i) {
				if (powers[i - 1] == 1 && v[i - m] != 0) break;
				v[i - m] *= reciprocal[i - 1];
			}
			if (i < next && 2 * i - 1 >= n) {
				tail.resize(n - i);
				for (int k = i; k < n; ++k) {
					if (powers[k - 1] == 1) tail[k - i] = v[k - m];
					v[k - m] *= reciprocal[k - 1];
				}
				correct(j, v, m, n);
				return;
			}
			if (i > m) correct(j, v.pre(i - m), m, i);
			if (i < next) {
				seed(f, i - 1);
				lift(f);
				break;
			}
			m = next;
		}
	}

	void seed(const F &f, int g) {
		int n = std::min<int>(f.size(), 2 * g + 2);
		F h(n);
		for (int i = 1; i <= g; ++i) h[i] = powers[i] * j[i];
		auto v = residual(f, j, h, g + 1, n);
		F w(v.size());
		for (int i = 0; i < int(v.size()); ++i) {
			if (powers[i] == 1) w[i] = v[i];
			v[i] *= reciprocal[g + i];
		}
		correct(j, v, g + 1, n);
		mint c = w[0];
		flow = {g, c, c * mint(g + 1) / 2};
		int end = std::min(g, int(w.size()));
		int first = order;
		while (first < end && w[first] == 0) first += order;
		if (first >= end) {
			if (int(w.size()) > g) flow.b -= w[g] / c;
			return;
		}
		auto t = w.inv() * c;
		if (int(t.size()) > g) flow.b += t[g];
		t.resize(n - 1);
		const auto &inv = Operations<mint>::inverses(g);
		for (int i = 1; i < g; ++i) t[i] *= mint(g) * inv[g - i];
		t[g] = 0;
		auto u = t.pow((mint(n - 1) * inv[g]).val());
		F transform = t.pow((-inv[g]).val());
		transform.insert(transform.begin(), 0);
		j = inverse_substitute(j, transform, u);
	}

	void lift(const F &f) {
		const int g = flow.g, n = f.size();
		mint c = flow.c, b = flow.b;
		const mint ic = c.inv();
		std::vector<F> kernels(order);
		while (int(j.size()) < n) {
			int m = j.size(), next = n;
			while ((next + g + 2) / 2 > m) next = (next + g + 2) / 2;
			int len = next - m, start = m - g - 1, d = m - g;
			j.resize(next);
			auto h = flow.advance(j, next, powers[1], 1);
			auto e = residual(f, j, h, m, next);
			F z(len);
			auto exp = exponential(1, (len - 1) / g + 2);
			for (int s = 0; s < std::min(g, len); ++s) {
				int count = (len - s - 1) / g + 1;
				auto &kernel = kernels[(start + s) % order];
				mint lambda = powers[start + s];
				if (int(kernel.size()) < count) {
					auto den = exp.pre(count + 1);
					if (lambda == 1) den.erase(den.begin());
					else den.resize(count), den *= lambda, den[0] -= 1;
					kernel = den.inv();
				}
				F x(count);
				for (int i = 0, k = s; i < count; ++i, k += g) x[i] = (e[k] + (i ? b * e[k - g] : mint(0))) * ic;
				(void)flow.evaluate(x, start + s, kernel);
				for (int i = 0; i < count; ++i) z[s + i * g] = x[i];
			}
			F u(next - d);
			const auto &inv = Operations<mint>::inverses(next);
			for (int i = 0; i < next - d; ++i) {
				mint v = i >= g ? z[i - g] : mint(0);
				if (powers[start + i] == 1) v = ((i < len ? z[i] : mint(0)) + b * v) * inv[start - g + i] * ic;
				u[i] = c * v - (i >= g ? b * u[i - g] : mint(0));
			}
			correct(j, u, d, next);
		}
	}
};

inline F samples(const F &mu, mint first, int step, int count) {
	int n = mu.size();
	if (n <= 24) {
		F p = exponential(1, n), y(count);
		for (int i = 0; i < n; ++i) p[i] *= mu[i];
		for (auto &v : y) v = p.eval(first), first += step;
		return y;
	}
	F w(mu.rbegin(), mu.rend());
	w = (w * exponential(first, n)).pre(n);
	std::reverse(w.begin(), w.end());
	auto e = exponential(step, n);
	e[0] = 0;
	auto diff = composition_fallback::power_projection(e, w, n);
	auto factorial = exponential(1, count);
	diff.resize(std::min(n, count));
	for (int i = 0; i < int(diff.size()); ++i) diff[i] *= factorial[i];
	auto y = (diff * factorial).pre(count);
	mint fac = 1;
	for (int i = 1; i < count; ++i) y[i] *= (fac *= i);
	return y;
}

inline F orbit(const std::vector<F> &moments, mint a, mint ak, mint k, int n) {
	int q = moments.size(), len = 0;
	for (const auto &v : moments) len = std::max(len, int(v.size()));
	std::vector<F> polynomials(q, F(len));
	for (int i = 0; i < len; ++i) {
		F p(q);
		for (int j = 0; j < q; ++j) if (i < int(moments[j].size())) p[j] = moments[j][i];
		auto values = multipoint_eval_geometric(p, ak, a, q);
		for (int j = 0; j < q; ++j) polynomials[j][i] = values[j];
	}
	F result(n);
	for (int j = 0; j < q; ++j) {
		auto y = samples(polynomials[j], k + j, q, (n - 1 - j) / q + 1);
		for (int i = 0; i < int(y.size()); ++i) result[j + i * q] = y[i];
	}
	return result;
}

inline F contracting(const F &f, U k, F *column) {
	int n = f.size(), order = 2;
	while (order < n && f[order] == 0) ++order;
	std::vector<int> sizes{n};
	while (sizes.back() > order) sizes.push_back((sizes.back() - 1) / order + 1);
	if (column) column->resize(n);
	if (k >= sizes.size()) return F(n);
	if (column) {
		F w(n);
		w.back() = 1;
		for (U i = 0; i < sizes.size(); ++i) {
			if (i >= k) (*column)[i - k] = w[1];
			if (i + 1 < sizes.size()) w = composition_fallback::power_projection(f, w, sizes[i + 1]);
		}
	}
	F result(sizes[k]);
	result[1] = 1;
	while (k) {
		--k;
		result = composition_fallback::compose(result, f, sizes[k]);
	}
	return result;
}

inline F solve(const F &f, U k, F *column) {
	int n = f.size(), d = n - 1;
	assert(n >= 2 && n <= (1 << 21) && f[0] == 0);
	if (!column && k <= 1) {
		if (k == 1) return f;
		F x(n);
		x[1] = 1;
		return x;
	}
	if (f[1] == 0) return contracting(f, k, column);
	mint a = f[1], ak = a.pow(k % (mint::mod() - 1)), time = mint::raw(k % mint::mod());
	int first = 2;
	while (first < n && f[first] == 0) ++first;
	if (2 * first - 1 >= n) {
		F row(n);
		row[1] = ak;
		mint ratio = a.pow(first - 1), power = ak.pow(first - 1), scale = ak / a;
		F product(n - first + 1, 1);
		for (int i = first; i < n; ++i) {
			product[i - first + 1] = product[i - first] * (ratio == 1 ? mint(1) : ratio - 1);
			row[i] = scale * f[i] * (ratio == 1 ? time : power - 1);
			ratio *= a;
			power *= ak;
		}
		mint inverse = product.back().inv(), ia = a.inv();
		for (int i = d; i >= first; --i) {
			row[i] *= inverse * product[i - first];
			ratio *= ia;
			if (ratio != 1) inverse *= ratio - 1;
		}
		if (column) {
			column->resize(n);
			(*column)[0] = row[d];
			mint factor = ak.pow(d), step = a.pow(d);
			for (int i = 1; i < n; ++i) {
				(*column)[i] = a * (*column)[i - 1] + (d > 1 ? f[d] * factor : mint(0));
				factor *= step;
			}
		}
		return row;
	}
	if (!column && k == 2) return composition_fallback::compose(f, f);
	Coordinates coord(f);
	const auto &j = coord.j;
	auto u = inverse_weight(j);
	F w, h;
	if (column) {
		w.resize(n);
		mint inv = mint(d).inv();
		for (int i = 1; i <= d; ++i) w[i] = mint(i) * inv * u[d - i];
	}
	if (!coord.tail.empty()) {
		const int len = coord.tail.size(), first = n - len;
		auto delta = j.pre(len + 1).diff().pre(len) * coord.tail;
		h = j;
		for (int i = first; i < n; ++i) h[i] += time * delta[i - first];
		mint power = 1;
		for (int i = 1; i < n; ++i) h[i] *= (power *= ak);
		if (column) {
			std::vector<F> moments(coord.order, F(2));
			for (int i = 1; i < n; ++i) {
				auto &v = moments[i % coord.order];
				v[0] += j[i] * w[i];
				if (i >= first) v[1] += delta[i - first] * w[i];
			}
			*column = orbit(moments, a, ak, time, n);
		}
	} else if (!coord.flow.g) {
		h.resize(n);
		mint power = 1;
		for (int i = 1; i <= d; ++i) {
			h[i] = j[i] * (power *= ak);
			if (column) w[i] *= j[i];
		}
		if (column) *column = multipoint_eval_geometric(w, ak, a, n);
	} else if (column) {
		std::vector<F> moments(coord.order);
		h = coord.flow.advance(j, n, ak, time, w, &moments);
		*column = orbit(moments, a, ak, time, n);
	} else h = coord.flow.advance(j, n, ak, time);
	return inverse_substitute(h, j, u);
}
}

inline fps compositional_power(const fps &f, std::uint64_t k) {
	return fps_detail::iteration::solve(f, k, nullptr);
}

inline std::pair<fps, fps> compositional_power_with_column(const fps &f, std::uint64_t k) {
	fps column;
	auto row = fps_detail::iteration::solve(f, k, &column);
	return {std::move(row), std::move(column)};
}

#endif

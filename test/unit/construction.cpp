#include "construction/binary_matrix_with_k_ones.hpp"
#include "construction/costas_array.hpp"
#include "construction/derangement.hpp"
#include "construction/gale_ryser.hpp"
#include "construction/golomb_ruler.hpp"
#include "construction/graceful_permutation.hpp"
#include "construction/hadamard_matrix.hpp"
#include "construction/havel_hakimi.hpp"
#include "construction/langford_pairing.hpp"
#include "construction/latin_square.hpp"
#include "construction/orthogonal_latin_squares.hpp"
#include "construction/permutation_with_k_cycles.hpp"
#include "construction/permutation_with_k_inversions.hpp"
#include "construction/round_robin_tournament.hpp"
#include "construction/sidon_sequence.hpp"
#include "construction/steiner_triple_system.hpp"
#include "construction/universal_cycle.hpp"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <numeric>
#include <set>

using Vec = std::vector<int>;
using Matrix = std::vector<Vec>;

static void permutation(Vec a, int n) {
	assert(int(a.size()) == n);
	std::sort(a.begin(), a.end());
	for (int i = 0; i < n; ++i) assert(a[i] == i);
}

static void graphs() {
	for (int n = 0; n <= 5; ++n) {
		std::set<Vec> possible;
		for (int mask = 0; mask < (1 << (n * (n - 1) / 2)); ++mask) {
			Vec d(n);
			int bit = 0;
			for (int i = 0; i < n; ++i)
				for (int j = 0; j < i; ++j)
					if (mask >> bit++ & 1) ++d[i], ++d[j];
			possible.insert(d);
		}
		int total = 1;
		for (int i = 0; i < n; ++i) total *= n;
		for (int code = 0; code < total; ++code) {
			Vec d(n);
			int x = code;
			for (int &v : d) v = x % n, x /= n;
			auto edges = havel_hakimi(d);
			assert(bool(edges) == possible.contains(d));
			if (!edges) continue;
			Matrix used(n, Vec(n));
			for (auto [u, v] : *edges) {
				assert(0 <= u && u < n && 0 <= v && v < n && u != v && !used[u][v]);
				used[u][v] = used[v][u] = 1;
				--d[u], --d[v];
			}
			assert(d == Vec(n));
		}
	}
	assert(!havel_hakimi({-1}) && !havel_hakimi({1}));
	for (int n = 0; n <= 100; ++n) {
		auto games = round_robin_tournament(n);
		assert(games && int(games->size()) == (n < 2 ? 0 : n - 1 + n % 2));
		Matrix played(n, Vec(n));
		for (auto &round : *games) {
			Vec seen(n);
			assert(int(round.size()) == n / 2);
			for (auto [x, y] : round) {
				assert(!seen.at(x)++ && !seen.at(y)++);
				assert(!played[x][y]);
				played[x][y] = played[y][x] = 1;
			}
		}
		auto triples = steiner_triple_system(n);
		assert(bool(triples) == (n % 6 == 1 || n % 6 == 3));
		if (!triples) continue;
		for (auto t : *triples) for (auto x : t) for (auto y : t) if (x != y) --played.at(x).at(y);
		assert(played == Matrix(n, Vec(n)));
		assert(int(triples->size()) == n * (n - 1) / 6);
	}
}

static std::pair<Vec, Vec> sums(const Matrix &a, int h, int w) {
	Vec r(h), c(w);
	assert(int(a.size()) == h);
	for (int i = 0; i < h; ++i) {
		assert(int(a[i].size()) == w);
		for (int j = 0; j < w; ++j) {
			assert(a[i][j] == 0 || a[i][j] == 1);
			r[i] += a[i][j], c[j] += a[i][j];
		}
	}
	return {r, c};
}

static void binary() {
	for (int h = 0; h <= 3; ++h) for (int w = 0; w <= 3; ++w) {
		std::set<std::pair<Vec, Vec>> possible;
		for (int mask = 0; mask < (1 << (h * w)); ++mask) {
			Matrix a(h, Vec(w));
			for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j) a[i][j] = mask >> (i * w + j) & 1;
			possible.insert(sums(a, h, w));
		}
		int total = 1;
		for (int i = 0; i < h; ++i) total *= w + 1;
		for (int j = 0; j < w; ++j) total *= h + 1;
		for (int code = 0; code < total; ++code) {
			Vec r(h), c(w);
			int x = code;
			for (int &v : r) v = x % (w + 1), x /= w + 1;
			for (int &v : c) v = x % (h + 1), x /= h + 1;
			auto a = gale_ryser(r, c);
			assert(bool(a) == possible.contains({r, c}));
			if (a) assert(sums(*a, h, w) == std::make_pair(r, c));
		}
	}
	assert(!gale_ryser({-1}, {0}) && !gale_ryser({0}, {2}));
	for (int h = 0; h <= 12; ++h) for (int w = 0; w <= 12; ++w) {
		for (int k = -1; k <= h * w + 1; ++k) {
			auto a = binary_matrix_with_k_ones(h, w, k);
			assert(bool(a) == (0 <= k && k <= h * w));
			if (!a) continue;
			auto [r, c] = sums(*a, h, w);
			assert(std::accumulate(r.begin(), r.end(), 0) == k);
			for (auto &v : {r, c}) if (!v.empty()) {
				auto [l, u] = std::minmax_element(v.begin(), v.end());
				assert(*u - *l <= 1);
			}
		}
	}
}

static void latin(const Matrix &a, int n) {
	assert(int(a.size()) == n);
	for (int i = 0; i < n; ++i) {
		permutation(a[i], n);
		Vec col;
		for (auto &row : a) col.push_back(row.at(i));
		permutation(col, n);
	}
}

static void squares() {
	for (int n = 0; n <= 80; ++n) {
		latin(latin_square(n).value(), n);
		auto pair = orthogonal_latin_squares(n);
		assert(bool(pair) == (n % 4 != 2));
		if (pair) {
			auto &[a, b] = *pair;
			latin(a, n), latin(b, n);
			Vec v;
			for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) v.push_back(n * a[i][j] + b[i][j]);
			permutation(v, n * n);
		}
		auto a = hadamard_matrix(n);
		if (n > 0 && (!(n & (n - 1)) || n == 12 || n == 24)) assert(a);
		if (!a) continue;
		assert(n && int(a->size()) == n);
		for (auto &row : *a) {
			assert(int(row.size()) == n);
			for (int x : row) assert(std::abs(x) == 1);
			for (auto &other : *a) assert(std::inner_product(row.begin(), row.end(), other.begin(), 0) == (&row == &other ? n : 0));
		}
	}
}

static void sequences() {
	for (int n = 0; n <= 128; ++n) {
		auto p = derangement(n);
		assert(bool(p) == (n != 1));
		if (p) {
			permutation(*p, n);
			for (int i = 0; i < n; ++i) assert((*p)[i] != i);
		}
		p = graceful_permutation(n);
		permutation(p.value(), n);
		Vec diff;
		for (int i = 1; i < n; ++i) diff.push_back(std::abs((*p)[i] - (*p)[i - 1]) - 1);
		permutation(diff, std::max(0, n - 1));
		auto prime = [](int v) {
			for (int d = 2; d * d <= v; ++d) if (!(v % d)) return false;
			return v > 1;
		};
		p = costas_array(n);
		assert(bool(p) == (prime(n + 1) || prime(n + 2)));
		if (p) {
			permutation(*p, n);
			for (int d = 1; d < n; ++d) {
				std::set<int> seen;
				for (int i = d; i < n; ++i) assert(seen.insert((*p)[i] - (*p)[i - d]).second);
			}
		}
		auto s = sidon_sequence(n).value(), g = golomb_ruler(n).value();
		assert(int(s.size()) == n && int(g.size()) == n);
		std::set<unsigned long long> sums, distances;
		for (int i = 0; i < n; ++i) {
			for (int j = 0; j <= i; ++j) assert(sums.insert(s[i] + s[j]).second);
			for (int j = 0; j < i; ++j) assert(g[i] > g[j] && distances.insert(g[i] - g[j]).second);
		}
		for (int k = -1; k <= n + 1; ++k) {
			p = permutation_with_k_cycles(n, k);
			assert(bool(p) == (k <= n && k >= (n != 0)));
			if (!p) continue;
			permutation(*p, n);
			Vec seen(n);
			int count = 0;
			for (int i = 0; i < n; ++i) if (!seen[i]) {
				++count;
				for (int j = i; !seen[j]; j = (*p)[j]) seen[j] = 1;
			}
			assert(count == k);
		}
		if (n > 25) continue;
		const int max_inv = n * (n - 1) / 2;
		for (int k = -1; k <= max_inv + 1; ++k) {
			p = permutation_with_k_inversions(n, k);
			assert(bool(p) == (0 <= k && k <= max_inv));
			if (!p) continue;
			permutation(*p, n);
			int inv = 0;
			for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j) inv += (*p)[i] < (*p)[j];
			assert(inv == k);
		}
	}
	for (int n = 0; n <= 512; ++n) {
		auto a = langford_pairing(n);
		assert(bool(a) == (n % 4 == 0 || n % 4 == 3));
		if (!a) continue;
		assert(int(a->size()) == 2 * n);
		Vec last(n + 1, -1);
		for (int i = 0; i < 2 * n; ++i) {
			int x = a->at(i);
			assert(x >= 1 && x <= n);
			if (last[x] == -1) last[x] = i;
			else {
				assert(last[x] >= 0 && i - last[x] == x + 1);
				last[x] = -2;
			}
		}
	}
}

static void cycles() {
	for (int n = 2; n <= 32; ++n) for (int k : {1, 2, 3, n - 1}) {
		if (k >= n) continue;
		auto a = universal_cycle(n, k);
		assert(bool(a) == (k == 1 || k == n - 1 || (k == 2 && n % 2) || (k == 3 && n % 3 && n != 5)));
		if (!a) continue;
		int length = k == n - 1 ? n : k == 3 ? n * (n - 1) * (n - 2) / 6 : k == 2 ? n * (n - 1) / 2 : n;
		assert(int(a->size()) == length);
		std::set<Vec> seen;
		for (int i = 0; i < length; ++i) {
			Vec v;
			for (int j = 0; j < k; ++j) v.push_back((*a)[(i + j) % length]);
			std::sort(v.begin(), v.end());
			assert(v.front() >= 0 && v.back() < n && std::adjacent_find(v.begin(), v.end()) == v.end());
			assert(seen.insert(v).second);
		}
	}
	for (int n : {7, 9}) {
		auto a = universal_cycle(n, 4).value();
		std::set<std::set<int>> seen;
		for (std::size_t i = 0; i < a.size(); ++i) {
			std::set<int> window;
			for (int j = 0; j < 4; ++j) window.insert(a[(i + j) % a.size()]);
			assert(window.size() == 4 && seen.insert(window).second);
		}
		assert(seen.size() == (n == 7 ? 35 : 126));
	}
	assert(!universal_cycle(7, 5) && !universal_cycle(6, 0));
	bool stopped = false;
	try { (void)universal_cycle(9, 4, 1); } catch (const std::runtime_error &) { stopped = true; }
	assert(stopped);
}

int main() {
	graphs();
	binary();
	squares();
	sequences();
	cycles();
}

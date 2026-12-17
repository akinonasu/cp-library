#include "math/gaussian_integer.hpp"
#include <cassert>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>
#include <vector>

using G = GaussianInteger;
using W = G::Wide;

bool divides(G a, G b) {
	if (a == G{}) return b == G{};
	const W n = a.norm();
	return (W(a.x) * b.x + W(a.y) * b.y) % n == 0 && (W(a.x) * b.y - W(a.y) * b.x) % n == 0;
}

void check(G a, G b) {
	if (b != G{}) {
		auto q = a / b, r = a % b;
		assert(W(b.x) * q.x - W(b.y) * q.y + r.x == a.x);
		assert(W(b.y) * q.x + W(b.x) * q.y + r.y == a.y);
		assert(r.norm() <= b.norm() / 2);
		auto x = a, y = a;
		x /= b;
		y %= b;
		assert(x == q && y == r);
	}
	auto g = gaussian_gcd(a, b);
	assert(divides(g, a) && divides(g, b));
	assert(g == G{} || (g.x > 0 && g.y >= 0));
	assert(gaussian_gcd(b, a) == g && gaussian_gcd(a, -b) == g);
}

int main() {
	static_assert(G{1, -2}.conj() == G{1, 2});
	static_assert(G{1, 1} / G{2, 0} == G{1, 1});
	static_assert(G{-1, -1} / G{2, 0} == G{-1, -1});
	static_assert(gaussian_gcd(G{}, G{}) == G{});
	static_assert(gaussian_gcd(G{0, -3}, G{}) == G{3, 0});
	assert(gaussian_gcd({}).empty());
	std::vector<G> small;
	for (int x = -4; x <= 4; ++x)
		for (int y = -4; y <= 4; ++y) small.push_back({x, y});
	std::vector<std::pair<G, G>> queries;
	for (auto a : small) {
		for (auto b : small) {
			queries.emplace_back(a, b);
			check(a, b);
			auto g = gaussian_gcd(a, b);
			for (int x = 1; x <= 5; ++x)
				for (int y = 0; y <= 5; ++y) {
					G d{x, y};
					assert(divides(d, g) == (divides(d, a) && divides(d, b)));
				}
			auto z = a;
			z += b;
			assert(z == a + b);
			z -= b;
			assert(z == a);
			z *= b;
			assert(z == a * b && z.norm() == a.norm() * b.norm());
		}
	}
	constexpr auto max = std::numeric_limits<G::Int>::max();
	for (G::Int n : {G::Int(1) << 31, max}) {
		std::vector<G> edges{ {n, n}, {-n, n}, {n, 1}, {n, -n + 1}, {n, 0}, {-1, 0}, {0, 1}, {1, 1}, {2, 0}, {0, 0} };
		for (auto a : edges)
			for (auto b : edges) {
				queries.emplace_back(a, b);
				check(a, b);
			}
	}
	std::mt19937_64 random(254);
	for (int i = 0; i < 5000; ++i) {
		auto value = [&] { return G::Int(std::int32_t(random())); };
		G a{value(), value()}, b{value(), value()};
		if (i % 5 == 0) b = {i % 7, i % 23};
		queries.emplace_back(a, b);
	}
	auto ans = gaussian_gcd(queries);
	assert(ans.size() == queries.size());
	for (std::size_t i = 0; i < queries.size(); ++i)
		assert(ans[i] == gaussian_gcd(queries[i].first, queries[i].second));
}

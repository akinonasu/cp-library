#include "data_structure/slope_trick.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>
#include <vector>

using I = std::int64_t;
constexpr int bound = 1024;
constexpr I inf = I(1) << 50;
struct Brute {
	std::vector<I> a = std::vector<I>(2 * bound + 1);
	void hinge(int x, bool left) {
		for (int i = -bound; i <= bound; ++i) a[i + bound] += std::max(0, left ? x - i : i - x);
	}
	void shift(int l, int r) {
		auto old = a;
		std::fill(a.begin(), a.end(), inf);
		for (int i = -bound; i <= bound; ++i)
			for (int j = l; j <= r; ++j)
				if (-bound <= i - j && i - j <= bound) a[i + bound] = std::min(a[i + bound], old[i - j + bound]);
	}
	void clear_left() {
		for (int i = int(a.size()) - 2; i >= 0; --i) a[i] = std::min(a[i], a[i + 1]);
	}
	void clear_right() {
		for (std::size_t i = 1; i < a.size(); ++i) a[i] = std::min(a[i], a[i - 1]);
	}
};
void check(const SlopeTrick<I> &f, const Brute &b) {
	I best = inf;
	int first = 0, last = 0;
	for (int x = -256; x <= 256; ++x) {
		I value = b.a[x + bound];
		if (value < best) best = value, first = last = x;
		else if (value == best) last = x;
	}
	assert(f.min() == best);
	auto [l, r] = f.argmin();
	assert(l == (first == -256 ? std::nullopt : std::optional<I>(first)));
	assert(r == (last == 256 ? std::nullopt : std::optional<I>(last)));
	for (int x = -250; x <= 250; x += 25) assert(f.eval(x) == b.a[x + bound]);
}

template <class T, class Sum = T>
void check_large_coordinates() {
	constexpr T low = std::numeric_limits<T>::min(), high = std::numeric_limits<T>::max();
	SlopeTrick<T, Sum> f;
	for (int i = 0; i < 16; ++i) f.add_x_minus_a(high - 8);
	f.shift(-10);
	f.add_all(-300);
	assert(f.eval(high - 1) == -28);
	assert(f.eval(high - 18) == -300);
	f.clear();
	for (int i = 0; i < 16; ++i) f.add_a_minus_x(low + 8);
	f.shift(10);
	assert(f.eval(low + 1) == 272);
	assert(f.eval(low + 18) == 0);
}

template<class T, class Sum>
void check_unit_gap(T a) {
	T b = a + 1;
	SlopeTrick<T, Sum> f;
	f.add_abs(a);
	assert(f.eval(b) == 1);
	f.add_abs(b);
	assert(f.min() == 1);
	f.clear();
	f.add_x_minus_a(a);
	f.add_a_minus_x(b);
	assert(f.min() == 1);
	f.clear();
	f.add_a_minus_x(b);
	assert(f.eval(a) == 1);
	f.add_x_minus_a(a);
	assert(f.min() == 1);
	f.clear();
	f.add_abs(b);
	f.add_abs(a);
	assert(f.min() == 1);
}

int main() {
	std::mt19937 rng(613);
	for (int rep = 0; rep < 400; ++rep) {
		SlopeTrick<I> f;
		f.reserve(100);
		Brute brute;
		for (int step = 0; step < 80; ++step) {
			int x = int(rng() % 101) - 50;
			switch (rng() % 10) {
			case 0:
				f.add_a_minus_x(x);
				brute.hinge(x, true);
				break;
			case 1:
				f.add_x_minus_a(x);
				brute.hinge(x, false);
				break;
			case 2:
			case 3:
				f.add_abs(x);
				brute.hinge(x, true);
				brute.hinge(x, false);
				break;
			case 4:
				f.add_all(x);
				for (auto &v : brute.a) v += x;
				break;
			case 5: {
				int l = int(rng() % 5) - 2, r = int(rng() % 5) - 2;
				if (l > r) std::swap(l, r);
				f.shift(l, r);
				brute.shift(l, r);
				break;
			}
			case 6:
				f.shift(x / 25);
				brute.shift(x / 25, x / 25);
				break;
			case 7:
				f.clear_left();
				brute.clear_left();
				break;
			case 8:
				f.clear_right();
				brute.clear_right();
				break;
			default: {
				SlopeTrick<I> other;
				Brute other_brute;
				for (int j = 0; j < 7; ++j) {
					int a = int(rng() % 101) - 50;
					other.add_abs(a);
					other_brute.hinge(a, true);
					other_brute.hinge(a, false);
				}
				other.shift(-1, 2);
				other_brute.shift(-1, 2);
				f.merge(other);
				for (std::size_t i = 0; i < brute.a.size(); ++i) brute.a[i] += other_brute.a[i];
				assert(other.empty() && other.min() == 0 && other.eval(19) == 0);
			}
			}
			check(f, brute);
		}
		auto copy = f;
		auto moved = std::move(copy);
		check(moved, brute);
		assert(copy.empty() && copy.eval(0) == 0);
		copy = std::move(moved);
		check(copy, brute);
		assert(moved.empty() && moved.min() == 0);
		copy.merge(copy);
		for (auto &x : brute.a) x *= 2;
		check(copy, brute);
		copy.clear();
		assert(copy.empty() && copy.min() == 0 && !copy.argmin().first && !copy.argmin().second);
	}
	SlopeTrick<I, __int128_t> wide;
	wide.add_abs(std::numeric_limits<I>::min());
	wide.add_abs(std::numeric_limits<I>::max());
	assert(wide.min() == (__int128_t(1) << 64) - 1);
	assert(wide.eval(0) == wide.min());
	assert(wide.argmin().first == std::numeric_limits<I>::min() && wide.argmin().second == std::numeric_limits<I>::max());
	check_large_coordinates<I>();
	check_large_coordinates<I, int>();
	check_large_coordinates<__int128_t>();
	check_unit_gap<I, int>(std::numeric_limits<int>::max());
	check_unit_gap<I, double>(I(1) << 53);
	check_unit_gap<__int128_t, double>(__int128_t(1) << 110);
	check_unit_gap<double, float>(double(I(1) << 35));
	check_unit_gap<double, int>(-.5);
	SlopeTrick<I> extremes;
	extremes.add_all(std::numeric_limits<I>::min());
	extremes.add_abs(std::numeric_limits<I>::min());
	extremes.add_abs(std::numeric_limits<I>::max());
	assert(extremes.min() == std::numeric_limits<I>::max());
	SlopeTrick<> ordered;
	constexpr I n = 4096;
	for (I i = 0; i < n; ++i) ordered.add_abs(i);
	for (I x = 0; x < n; ++x)
		assert(ordered.eval(x) == x * (x + 1) / 2 + (n - x) * (n - x - 1) / 2);
	SlopeTrick<double> real;
	real.add_abs(1.25);
	real.shift(-.5, .25);
	real.add_x_minus_a(.5);
	assert(std::abs(real.min() - .25) < 1e-12);
	assert(std::abs(real.eval(2.) - 2.) < 1e-12);
	SlopeTrick<double, I> converted;
	converted.add_x_minus_a(.75);
	converted.add_x_minus_a(1.75);
	converted.shift(.5);
	assert(converted.eval(3.5) == 3);
	SlopeTrick<> constant;
	constant.add_all(-17);
	SlopeTrick<> point;
	point.add_abs(100);
	constant.merge(std::move(point));
	assert(constant.min() == -17 && constant.eval(102) == -15 && point.empty());
}

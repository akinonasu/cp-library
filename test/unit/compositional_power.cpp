#include "fps/compositional_power.hpp"
#include <cstdlib>
#include <random>

void require(bool ok) {
	if (!ok) std::abort();
}

void check(const fps &f, int k) {
	int n = f.size();
	std::vector<fps> powers(n, fps(n));
	powers[0][0] = 1;
	for (int i = 1; i < n; ++i)
		for (int j = i - 1; j < n; ++j)
			for (int l = 1; l < n - j; ++l) powers[i][j + l] += powers[i - 1][j] * f[l];
	auto [row, column] = compositional_power_with_column(f, k);
	require(row == compositional_power(f, k));
	require(int(column.size()) == n);
	fps x(n);
	x[1] = 1;
	for (int step = 0; step < k + n; ++step) {
		if (step == k) require(x == row);
		if (step >= k) require(x.back() == column[step - k]);
		fps next(n);
		for (int i = 1; i < n; ++i)
			for (int j = i; j < n; ++j) next[j] += x[i] * powers[i][j];
		x = std::move(next);
	}
}

int main() {
	check(fps{0, -1, 1, -1, 1, 0}, 2);
	std::mt19937 rng(3885);
	for (int n : {2, 3, 4, 7, 14, 23, 34, 50, 65, 97, 131}) {
		for (int q : {1, 2, 4, 7, 16, 998244352}) {
			fps f(n);
			f[1] = mint(3).pow((mint::mod() - 1) / q);
			for (int i = 2; i < n; ++i) f[i] = rng();
			check(f, rng() % 8);
			std::fill(f.begin() + 2, f.begin() + n / 2 + 1, mint(0));
			check(f, 3);
		}
	}
	for (int q : {2, 4, 7}) {
		mint a = mint(3).pow((mint::mod() - 1) / q);
		int g = 6 * q;
		for (int n : {g + 2, 2 * g, 2 * g + 1, 2 * g + 2, 3 * g + 5}) {
			fps f(n);
			f[1] = a;
			for (int i = 2; i <= g; ++i) f[i] = f[i - 1] * (1 - a);
			for (int i = g + 1; i < n; ++i) f[i] = rng();
			check(f, q + 3);
		}
	}
	for (int n : {2, 4, 37, 129}) {
		fps f(n);
		check(f, 0);
		for (int i = 2; i < n; ++i) f[i] = rng();
		for (int k : {0, 1, 2, 4, 9}) check(f, k);
	}
	for (int g : {1, 3, 8, 19, 35}) {
		fps f(107);
		f[1] = 1;
		for (int i = g + 1; i < int(f.size()); ++i) f[i] = rng();
		for (int k : {0, 1, 2, 9}) check(f, k);
	}
	constexpr std::uint64_t k = UINT64_MAX;
	for (int n : {2, 33, 256, 1025}) {
		fps f(n, 1);
		f[0] = 0;
		auto [row, column] = compositional_power_with_column(f, k);
		mint t = k % mint::mod();
		for (int i = 1; i < n; ++i) require(row[i] == t.pow(i - 1));
		for (int i = 0; i < n; ++i) require(column[i] == (t + i).pow(n - 2));
	}
	auto [row, column] = compositional_power_with_column(fps{0, 3}, k);
	mint x = mint(3).pow(k % (mint::mod() - 1));
	require(row == fps({0, x}) && column == fps({x, 3 * x}));
}

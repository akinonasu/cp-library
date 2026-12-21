#include "math/bigint_divmod.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <array>
#include <cassert>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

using Integer = boost::multiprecision::cpp_int;

void check_batch(std::string_view input, std::string_view expected) {
	std::string buffer(2 * input.size() + 2, '#');
	auto view = bigint_divmod_batch(input, std::span(buffer).subspan(1, 2 * input.size()), '/', ',');
	assert(view == expected);
	assert(buffer.front() == '#' && buffer.back() == '#');
	if (!input.empty()) assert(view.data() + view.size() == buffer.data() + buffer.size() - 1);
}

int main() {
	check_batch("", "");
	check_batch("  \t\r\n", "");
	check_batch("000 -3 -0012 5  -12 -5\n+12 -05", "0,0/-2,-2/2,-2/-2,2/");
	check_batch("99 10 99 10", "9,9/9,9/");
	std::string buffer(12, '#');
	assert(bigint_divmod_batch("-9 2", buffer) == "-4 -1\n");
	for (int i = 0; i < 3; ++i) {
		bool caught = false;
		try {
			if (!i) static_cast<void>(bigint_divmod("1", "-000"));
			else {
				std::string input(100, ' '), output(240, '#');
				input += i == 1 ? "1 00" : "1 +000";
				static_cast<void>(bigint_divmod_batch(input, output));
			}
		} catch (const std::domain_error &) { caught = true; }
		assert(caught);
	}
	std::mt19937_64 rng(773143);
	std::string input, expected;
	auto check = [&](const Integer &a, const Integer &b) {
		auto text = [&](const Integer &x) {
			auto s = x.str();
			if (x >= 0 && rng() % 3 == 0) s.insert(0, 1, '+');
			if (rng() % 4 == 0) s.insert(s[0] == '-' || s[0] == '+', 1 + rng() % 5, '0');
			return s;
		};
		const auto x = text(a), y = text(b);
		const auto quotient = Integer(a / b).str(), remainder = Integer(a % b).str();
		auto [q, r] = bigint_divmod(x, y);
		assert(q == quotient && r == remainder);
		input += x + (rng() % 7 == 0 ? "\t  " : " ") + y + (rng() % 5 == 0 ? "\r\n" : "\n");
		expected += quotient + "," + remainder + "/";
	};
	auto number = [&](int n) {
		Integer v = 0;
		for (int i = 0; i < n; ++i) v = v * 10 + rng() % 10;
		return rng() & 1 ? -v : v;
	};
	for (int i = 0; i < 5000; ++i) {
		const int n = i < 1000 ? 4 : i < 3500 ? 16 : i < 4700 ? 34 : 600;
		auto b = number(1 + rng() % n);
		check(number(1 + rng() % n), b ? b : Integer(1));
	}
	for (int n : {1, 3, 4, 7, 8, 9, 15, 16, 17, 18, 19, 23, 31, 32, 63, 64, 65, 287, 288, 1023, 1024, 1025, 2048, 4096}) {
		Integer x = 1;
		for (int i = 0; i < n; ++i) x *= 10;
		check(-x, 1);
		check(-x * x, -x);
		check(-(x * x + 7), x);
		check(x - 1, -x);
		check(x - 1, x - 1);
		check(-x, -x);
		check(-x * x, x + 1);
		check(x * x + x - 1, -x);
		check(x * x - 1, x + 1);
	}
	const Integer base = 100000000;
	auto power = [](int n) -> Integer { return Integer("1" + std::string(8 * n, '0')); };
	const Integer x = power(257);
	for (const auto &d : std::array<Integer, 7>{2, 3, base - 1, base, base + 1, base * base - 1, base * base + 1}) {
		check(d * x - 1, d);
		check(-(d * x + 1), -d);
	}
	for (int n : {79, 80, 81, 192, 200, 201, 511, 512, 513, 516, 517, 1028, 1029}) {
		const Integer d = power(n - 1) + 1;
		const int k = n <= 81 ? 257 : n < 512 ? 200 : 48;
		check(-(d * power(k) - 1), d);
		check(d * power(k) + d - 1, d);
	}
	for (int n : {16368 - 1, 16368, 16368 + 1, 24560, 24561, 49136, 49137}) {
		const auto divisor = "1" + std::string(n - 1, '0') + "1";
		const auto remainder = "1" + std::string(n, '0');
		for (int k : {n / 2, n, 4 * n}) {
			const std::string quotient(k, '9');
			auto [q, r] = bigint_divmod(remainder + quotient, divisor);
			assert(q == quotient && r == remainder);
		}
	}
	check_batch(input, expected);
}

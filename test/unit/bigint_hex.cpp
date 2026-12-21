#include "math/bigint_hex.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <array>
#include <cassert>
#include <cstdint>
#include <ios>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

using Integer = boost::multiprecision::cpp_int;

std::string hex_text(const Integer &x) {
	if (x < 0) return "-" + hex_text(-x);
	return x.str(0, std::ios_base::hex | std::ios_base::uppercase);
}

void check_batch(std::string_view input, std::string_view products, std::string_view quotients) {
	std::string m(input.size() + 2, '#'), d(2 * input.size() + 2, '#');
	auto a = bigint_multiply_hex_batch(input, std::span(m).subspan(1, input.size()), '/');
	auto b = bigint_divmod_hex_batch(input, std::span(d).subspan(1, 2 * input.size()), '/', ',');
	assert(a == products && b == quotients);
	assert(m.front() == '#' && m.back() == '#' && d.front() == '#' && d.back() == '#');
	if (!input.empty()) {
		assert(a.data() + a.size() == m.data() + m.size() - 1);
		assert(b.data() + b.size() == d.data() + d.size() - 1);
	}
}

int main() {
	assert(bigint_multiply_hex("-000000", "-000F") == "0");
	assert(bigint_multiply_hex("+00C", "-0E") == "-A8");
	check_batch("", "", "");
	check_batch(" \t\n", "", "");
	check_batch("FF 10  -12 5", "FF0/-5A/", "F,F/-3,-3/");
	check_batch("-FF 2", "-1FE/", "-7F,-1/");
	check_batch(std::string(150, ' ') + "FFFF C0 100 A F ABCD 0000 0FED", "BFFF40/A00/A1103/0/", "155,3F/19,6/0,F/0,0/");
	for (int i = 0; i < 3; ++i) {
		bool caught = false;
		try {
			if (i == 0) static_cast<void>(bigint_divmod_hex("1", "-00"));
			else {
				std::string input(150, ' '), buffer(400, '#');
				input += i == 1 ? "1 +00" : "1 0000";
				static_cast<void>(bigint_divmod_hex_batch(input, buffer));
			}
		} catch (const std::domain_error &) { caught = true; }
		assert(caught);
	}
	std::string input, products, quotients;
	std::mt19937_64 rng(20485377);
	auto check = [&](const Integer &a, const Integer &b) {
		auto text = [&](const Integer &x) {
			auto value = hex_text(x);
			if (x >= 0 && rng() % 4 == 0) value.insert(0, 1, '+');
			if (rng() % 5 == 0) value.insert(value[0] == '-' || value[0] == '+', rng() % 5 + 1, '0');
			return value;
		};
		const auto x = text(a), y = text(b);
		const auto product = hex_text(a * b), quotient = hex_text(a / b), remainder = hex_text(a % b);
		assert(bigint_multiply_hex(x, y) == product);
		auto [q, r] = bigint_divmod_hex(x, y);
		assert(q == quotient && r == remainder);
		input += x + (rng() % 7 == 0 ? "\t  " : " ") + y + (rng() % 5 == 0 ? "\r\n" : "\n");
		products += product + "/";
		quotients += quotient + "," + remainder + "/";
	};
	auto random = [&](int n) {
		Integer x = 0;
		for (int i = 0; i < n; i += 16) x = (x << 64) + rng();
		x &= (Integer(1) << (4 * n)) - 1;
		return rng() & 1 ? -x : x;
	};
	for (int i = 0; i < 5000; ++i) {
		const int n = i < 4700 ? 33 : 800;
		const auto b = random(1 + rng() % n);
		check(random(1 + rng() % n), b == 0 ? Integer(1) : b);
	}
	check(-(Integer(1) << (624 * 4)), (Integer(1) << (2500 * 4 - 1)) - 1);
	for (int n : {1, 6, 7, 12, 13, 14, 15, 16, 17, 30, 31, 32, 52, 55, 56, 104, 128, 624, 625, 832, 1651, 1664, 3328, 6656}) {
		Integer x = Integer(1) << (4 * n);
		check(-x, 1);
		check(-x * x, -x);
		check(-(x * x + 7), x);
		check(-x, -x);
		check(x - 1, -x);
		check(x - 1, x - 1);
		check(-x * x, x + 1);
		check(x * x + x - 1, -x);
		check(x * x - 1, x + 1);
	}
	const Integer base = 1 << 26;
	auto power = [](int n) -> Integer { return Integer(1) << (26 * n); };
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
	for (int n : {13299 - 1, 13299, 13299 + 1, 19955, 19956, 39923, 39924}) {
		const auto divisor = "1" + std::string(n - 1, '0') + "1";
		const auto remainder = "1" + std::string(n, '0');
		for (int k : {n / 2, n, 4 * n}) {
			const std::string quotient(k, 'F');
			auto [q, r] = bigint_divmod_hex(remainder + quotient, divisor);
			assert(q == quotient && r == remainder);
		}
	}
	check_batch(input, products, quotients);
}

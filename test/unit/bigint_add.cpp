#include "math/bigint_add.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cassert>
#include <ios>
#include <random>
#include <span>
#include <string>
#include <string_view>

using Integer = boost::multiprecision::cpp_int;

void check_batch(std::string_view input, std::string_view expected, char separator = '\n') {
	std::string buffer(input.size() + 2, '#');
	auto result = bigint_add_batch(input, std::span(buffer).subspan(1, input.size()), separator);
	assert(result == expected);
	assert(buffer.front() == '#' && buffer.back() == '#');
	if (!result.empty()) assert(result.data() + result.size() == buffer.data() + buffer.size() - 1);
}

std::string hex_text(const Integer &x) {
	if (x < 0) return "-" + hex_text(-x);
	return x.str(0, std::ios_base::hex | std::ios_base::uppercase);
}

void check_chains(char last, char previous, auto append) {
	for (int n = 2; n <= 129; ++n) {
		const std::string full(n, last), tail(n - 1, last);
		const auto a = previous + tail, b = "1" + std::string(n - 2, '0') + "1";
		const auto power = "1" + std::string(n, '0');
		append(full, full, "1" + tail + previous);
		append(a, b, power);
		append("-" + a, "-" + b, "-" + power);
		append(power, "-" + b, a);
		append("-" + power, a, "-" + b);
	}
	for (int n : {31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257}) {
		const std::string full(n, last), zeros(n, '0');
		append("1" + full, "1", "2" + zeros);
		append("2" + zeros, "-1", "1" + full);
		append("1" + zeros, "-" + full, "1");
		append("+" + full, "1", "1" + zeros);
		append("+" + full, "1" + zeros, "1" + full);
		append("-" + zeros + "1", "+" + zeros, "-1");
		append("+" + full, "-" + full, "0");
		append("-" + full, "-" + full, "-1" + full.substr(1) + previous);
		append("2" + zeros + "2" + full, "1", "2" + zeros + "3" + zeros);
		append("1" + zeros + "1" + zeros, "-1", "1" + zeros + "0" + full);
		append("1" + zeros + "4", "-1" + zeros + "5", "-1");
	}
}

void check_hex() {
	assert(bigint_add_hex("+0000A", "-B") == "-1");
	assert(bigint_add_hex("99", "1") == "9A");
	assert(bigint_add_hex("AB0", "-1") == "AAF");
	assert(bigint_add_hex_batch({}, {}).empty());
	std::string input, expected;
	auto append = [&](const std::string &a, const std::string &b, const std::string &sum) {
		assert(bigint_add_hex(a, b) == sum);
		assert(bigint_add_hex(b, a) == sum);
		input += a + " " + b + "\n";
		expected += sum + ",";
	};
	for (int n : {1, 2, 15, 16, 17, 28, 29, 30, 31, 32, 33, 63, 64, 65, 97, 1024, 100001}) {
		std::string power = "1" + std::string(n, '0'), full(n, 'F');
		append(full, "1", power);
		append("-" + full, "-1", "-" + power);
		append("1", "-" + power, "-" + full);
		append("-" + full, power, "1");
		append(full, "-" + full, "0");
	}
	check_chains('F', 'E', append);
	std::mt19937_64 rng(971230);
	auto generate = [&](int n) {
		Integer v = 0;
		for (int i = 0; i < n; ++i) v = (v << 4) + rng() % 16;
		return rng() & 1 ? -v : v;
	};
	for (int i = 0; i < 6000; ++i) {
		int limit = i < 5000 ? 32 : 520;
		auto a = generate(rng() % limit), b = generate(rng() % limit);
		if (i % 31 == 0) b = -a;
		append(hex_text(a), hex_text(b), hex_text(a + b));
	}
	input += "\t+A  -0\r\n-FF\t+001";
	expected += "A,-FE,";
	std::string buffer(input.size() + 2, '#');
	assert(bigint_add_hex_batch(input, std::span(buffer).subspan(1, input.size()), ',') == expected);
	assert(buffer.front() == '#' && buffer.back() == '#');
}

int main() {
	check_hex();
	assert(bigint_add("-0", "-0000") == "0");
	assert(bigint_add("+00004", "-18") == "-14");
	assert(bigint_add("-123", "+123") == "0");
	check_batch("", "");
	check_batch("  \n\t", "");
	check_batch(" 9 9\t-7 -8\n+00  -0\r\n9 9", "18\n-15\n0\n18\n");
	std::string input, expected;
	auto append = [&](const std::string &a, const std::string &b, const std::string &sum) {
		assert(bigint_add(a, b) == sum);
		assert(bigint_add(b, a) == sum);
		input += a + " " + b + "\n";
		expected += sum + "\n";
	};
	for (int n : {1, 2, 15, 16, 17, 28, 29, 30, 31, 32, 33, 62, 63, 64, 65, 95, 96, 97, 1024, 100001}) {
		std::string power = "1" + std::string(n, '0'), nines(n, '9');
		append(nines, "1", power);
		append("-" + nines, "-1", "-" + power);
		append("-1", power, nines);
		append("1", "-" + power, "-" + nines);
		append(nines, "-" + power, "-1");
		append(power, "-" + nines, "1");
		append(nines, "-" + nines, "0");
		append("-" + power, "-" + nines, "-1" + nines);
	}
	for (char x = '0'; x <= '9'; ++x) {
		for (char y = '0'; y <= '9'; ++y) {
			for (char carry : {'0', '1'}) {
				const auto a = "1" + std::string(64, x) + '9';
				const auto b = "2" + std::string(64, y) + carry;
				const auto sum = Integer(Integer(a) + Integer(b)).str();
				append(a, b, sum);
				append("-" + a, "-" + b, "-" + sum);
			}
		}
	}
	check_chains('9', '8', append);
	check_batch(input, expected);
	input.clear();
	expected.clear();
	std::mt19937_64 rng(978364);
	auto generate = [&](int n) {
		Integer x = 1 + rng() % 9;
		for (int i = 1; i < n; ++i) x = x * 10 + rng() % 10;
		return rng() & 1 ? -x : x;
	};
	for (int i = 0; i < 6000; ++i) {
		const int limit = i < 5000 ? 32 : 520;
		auto a = generate(1 + rng() % limit), b = generate(1 + rng() % limit);
		if (i % 17 == 0) b = -a;
		if (i % 19 == 0) a = 0;
		if (i % 23 == 0) b = 0;
		auto text = [&](const Integer &x) {
			std::string s = x.str();
			if (x >= 0 && rng() % 4 == 0) s.insert(0, 1, '+');
			if (rng() % 5 == 0) s.insert(s.front() == '-' || s.front() == '+', 1 + rng() % 5, '0');
			return s;
		};
		append(text(a), text(b), Integer(a + b).str());
	}
	check_batch(input, expected);
	for (char &c : expected) if (c == '\n') c = ',';
	check_batch(input, expected, ',');
	for (int i = 0; i <= 67; ++i) {
		std::string prefix(i, ' ');
		check_batch(prefix + "-0 -0\t\t7 -9\r\n+1  9\n3 -3", "0\n-2\n10\n0\n");
	}
}

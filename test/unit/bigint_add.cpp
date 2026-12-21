#include "math/bigint_add.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cassert>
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

int main() {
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

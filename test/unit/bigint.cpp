#include "math/bigint.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <algorithm>
#include <cassert>
#include <compare>
#include <cstdint>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using Oracle = boost::multiprecision::cpp_int;

Oracle parse_decimal(std::string_view text) {
	std::size_t first = !text.empty() && (text[0] == '+' || text[0] == '-');
	Oracle result = 0;
	for (std::size_t i = first; i < text.size(); ++i) result = result * 10 + (text[i] - '0');
	return !text.empty() && text[0] == '-' ? -result : result;
}

void equal(const BigInt &actual, const Oracle &expected) {
	assert(actual.to_string() == expected.str());
	std::string buffer(actual.decimal_capacity(), 0);
	auto end = actual.to_chars(buffer.data());
	assert(std::string_view(buffer.data(), end - buffer.data()) == expected.str());
	assert(actual.sign() == (expected > 0 ? 1 : expected < 0 ? -1 : 0));
	assert(bool(actual) == (expected != 0));
}

void check(const Oracle &a, const Oracle &b, bool alias = false) {
	BigInt x(a.str()), y(b.str());
	equal(x, a);
	equal(y, b);
	assert((x == y) == (a == b));
	assert((x != y) == (a != b));
	assert((x < y) == (a < b));
	assert((x <= y) == (a <= b));
	assert((x > y) == (a > b));
	assert((x >= y) == (a >= b));
	assert((x <=> y) == (a < b ? std::strong_ordering::less : a > b ? std::strong_ordering::greater : std::strong_ordering::equal));
	equal(+x, a);
	equal(-x, -a);
	equal(abs(x), a < 0 ? -a : a);
	equal(x + y, a + b);
	equal(x - y, a - b);
	equal(x * y, a * b);
	equal(y + x, a + b);
	BigInt modified = x;
	equal(modified += y, a + b);
	modified = x;
	equal(modified -= y, a - b);
	modified = x;
	equal(modified *= y, a * b);
	if (b != 0) {
		auto [q, r] = divmod(x, y);
		equal(q, a / b);
		equal(r, a % b);
		equal(q * y + r, a);
		assert(!r || r.sign() == x.sign());
		assert(abs(r) < abs(y));
		equal(x / y, a / b);
		equal(x % y, a % b);
		modified = x;
		equal(modified /= y, a / b);
		modified = x;
		equal(modified %= y, a % b);
	}
	if (alias) {
		modified = x;
		equal(modified += modified, a + a);
		modified = x;
		equal(modified -= modified, 0);
		modified = x;
		equal(modified *= modified, a * a);
		if (a != 0) {
			modified = x;
			equal(modified /= modified, 1);
			modified = x;
			equal(modified %= modified, 0);
		}
	}
	equal(x, a);
	equal(y, b);
}

std::string digits(std::mt19937_64 &random, int length) {
	std::string result(length, '0');
	if (!length) return "0";
	result[0] = char('1' + random() % 9);
	for (int i = 1; i < length; ++i) result[i] = char('0' + random() % 10);
	return result;
}

Oracle magnitude_value(const bigint_detail::Magnitude &digits) {
	assert(digits.empty() || digits.back());
	Oracle result = 0;
	for (std::size_t i = digits.size(); i--;) {
		assert(digits[i] < bigint_detail::base);
		result *= bigint_detail::base;
		result += digits[i];
	}
	return result;
}

void check_magnitudes(const bigint_detail::Magnitude &a, const bigint_detail::Magnitude &b) {
	Oracle x = magnitude_value(a), y = magnitude_value(b);
	auto sum = a, original_b = b;
	bigint_detail::add(sum, b);
	assert(magnitude_value(sum) == x + y && b == original_b);
	auto difference = x >= y ? a : b;
	bigint_detail::subtract(difference, x >= y ? b : a);
	Oracle expected = x - y;
	if (expected < 0) expected = -expected;
	assert(magnitude_value(difference) == expected);
	auto alias = a;
	bigint_detail::add(alias, alias);
	assert(magnitude_value(alias) == x + x);
	bigint_detail::subtract(alias, alias);
	assert(alias.empty());
}

void check_carry_blocks() {
	using bigint_detail::Magnitude;
	using bigint_detail::Word;
	constexpr Word base = bigint_detail::base;
	std::mt19937_64 random(748901283);
	check_magnitudes({}, {});
	check_magnitudes({base - 1}, {});
	for (int n : {31, 32, 33, 63, 64, 65, 95, 96, 97, 127, 128, 129}) {
		Magnitude a(n, base - 1), b(n);
		a.back() = base - 2;
		b.back() = 1;
		check_magnitudes(a, b);
		check_magnitudes(Magnitude(n, base - 1), Magnitude(n, base - 1));
		for (int position : {0, 7, 8, 15, 16, 23, 24, 30, 31, 32, 33, 62, 63, 64, 65, 94, 95, 96, 97, 126, 127, 128}) {
			if (position >= n) continue;
			++b[position];
			check_magnitudes(a, b);
			--b[position];
			Magnitude minuend(n + 1, 2), subtrahend(n, 2);
			minuend.back() = 1;
			minuend[position] = 1;
			check_magnitudes(minuend, subtrahend);
		}
		for (int trial = 0; trial < 48; ++trial) {
			Magnitude x(n), y(n), u(n + 1), v(n);
			for (int i = 0; i < n; ++i) {
				unsigned state = trial < 3 ? unsigned(trial) : unsigned(random() % 12);
				x[i] = state ? base - 1 : 0;
				y[i] = state == 2 ? 1 : 0;
				u[i] = state == 2 ? 1 : state == 0 ? 3 : 2;
				v[i] = 2;
			}
			x.back() = base - 2;
			y.back() = 1;
			u.back() = 1;
			check_magnitudes(x, y);
			check_magnitudes(u, v);
		}
	}
}

void check_division_boundaries() {
	using namespace bigint_detail;
	std::mt19937_64 random(83249);
	for (int n : {5, 15, 16, 17, 23, 24, 129, 513}) {
		Magnitude a(n, base - 1);
		for (int trial = 0; trial < 8; ++trial) {
			auto x = magnitude_value(a);
			for (Word b : {1u, 2u, 3u, 10u, 1u << 29, base - 1, Word(random() % (base - 1) + 1)}) {
				auto q = a;
				auto r = divide_word(q, b);
				assert(r == x % b && magnitude_value(q) == x / b);
				assert(remainder_word(a, b) == r);
				BigInt value(Oracle(-x).str());
				equal(value % -int(b), -(x % b));
				equal(value %= int(b), -(x % b));
			}
			for (auto &digit : a) digit = random() % base;
			a.back() |= 1;
		}
	}
	const std::uint64_t radix = base, square = radix * radix;
	for (std::uint64_t d : {radix, radix + 1, 2 * radix - 1, 2 * radix, square / 2, square / 2 + 1, square - 1}) {
		Magnitude b{Word(d % base), Word(d / base)};
		for (int n : {4, 5, 16, 33}) {
			Oracle x = 1;
			for (int i = 0; i < n; ++i) x *= base;
			for (int delta : {-1, 0, 1}) {
				Oracle a = x * d + delta;
				auto [q, r] = divmod(-BigInt(a.str()), BigInt(d));
				equal(q, -(a / d));
				equal(r, -(a % d));
			}
			auto [u, v] = divide_schoolbook(Magnitude(n + 1, base - 1), b);
			Oracle z = x * base - 1;
			assert(magnitude_value(u) == z / d && magnitude_value(v) == z % d);
		}
	}
	for (int n : {191, 192, 193}) {
		Oracle a = magnitude_value(Magnitude(n, base - 1));
		for (int m : {3, 4, 5}) {
			Oracle b = magnitude_value(Magnitude(m, 1));
			auto [q, r] = divmod(BigInt(a.str()), -BigInt(b.str()));
			equal(q, -(a / b));
			equal(r, a % b);
		}
	}
	for (int n : {128, 129, 130, 255, 256, 257, 511, 512, 513, 1024}) {
		Magnitude a(n);
		Oracle power = 1;
		for (int i = 0; i < n; ++i) power *= base;
		for (int kind = 0; kind < 4; ++kind) {
			if (kind == 0) a.back() = base / 2;
			if (kind == 1) a.front() = 1;
			if (kind == 2) std::fill(a.begin(), a.end(), base - 1);
			if (kind == 3) {
				for (auto &digit : a) digit = random() % base;
				a.back() = base / 2;
			}
			auto x = magnitude_value(a);
			Oracle expected = power * power / x;
			assert(magnitude_value(reciprocal(a)) == expected);
			auto lower = magnitude_value(reciprocal_lower_bound(a));
			assert(lower <= expected && lower + 1 >= expected);
			if (n < 512) continue;
			for (int delta : {-1, 0, 1}) {
				Oracle y = (power * power - 1) * x + delta;
				auto [q, r] = divmod(BigInt(y.str()), BigInt(x.str()));
				equal(q, y / x);
				equal(r, y % x);
			}
		}
	}
}

void check_sqrt() {
	bool caught = false;
	try {
		(void)sqrt(BigInt(-1));
	} catch (const std::domain_error &) { caught = true; }
	assert(caught);
	for (int i = 0, r = 0; i <= 10000; ++i) {
		if ((r + 1) * (r + 1) == i) ++r;
		assert(sqrt(BigInt(i)) == r);
	}
	auto boundary = [](const Oracle &r) {
		const Oracle square = r * r;
		equal(sqrt(BigInt(Oracle(square - 1).str())), r - 1);
		equal(sqrt(BigInt(square.str())), r);
		equal(sqrt(BigInt(Oracle(square + 1).str())), r);
	};
	for (int bit : {26, 32, 53, 59, 63, 64, 127}) {
		boundary(Oracle(1) << bit);
		boundary((Oracle(1) << bit) - 1);
	}
	std::mt19937_64 random(776321);
	for (int length : {9, 18, 19, 27, 36, 45, 54, 100, 500, 2400, 9300}) {
		boundary(parse_decimal("1" + std::string(length, '0')));
		boundary(parse_decimal(digits(random, length)));
	}
	for (int length = 1; length <= 500; ++length) {
		const auto text = digits(random, length);
		const BigInt x(text);
		equal(sqrt(x), sqrt(parse_decimal(text)));
		assert(x.to_string() == text);
	}
	const BigInt x(digits(random, 40000));
	const auto r = sqrt(x);
	assert(r * r <= x && x < (r + 1) * (r + 1));
}

void check_operations() {
	std::mt19937_64 rng(174751);
	for (int i = 0; i < 500; ++i) {
		Oracle a = parse_decimal(digits(rng, i % 2 ? 1 + rng() % 70 : 40 + rng() % 500));
		Oracle b = parse_decimal(digits(rng, 1 + rng() % 500));
		if (i == 0) a = b = 0;
		if (i == 1) a = 0;
		if (i == 2) b = 0;
		if (i % 4 == 0) b = a + 1;
		if (i % 5 == 0) a *= 9876543, b *= 9876543;
		if (i & 1) a = -a;
		if (i & 2) b = -b;
		BigInt x(a.str()), y(b.str());
		equal(gcd(x, y), gcd(a, b));
		equal(lcm(x, y), lcm(a, b));
		equal(x & y, a & b);
		equal(x | y, a | b);
		equal(x ^ y, a ^ b);
		unsigned shift = rng() % 2049;
		equal(x << shift, a << shift);
		equal(x >> shift, a >> shift);
		BigInt z = x;
		z <<= shift;
		z >>= shift;
		assert(z == x);
		z &= y;
		equal(z, a & b);
		z |= x;
		assert(z == x);
		z ^= z;
		assert(!z);
	}
	Oracle u = 1, v = 1;
	for (int i = 0; i < 5000; ++i) { u += v; std::swap(u, v); }
	assert(gcd(BigInt(u.str()), BigInt(v.str())) == 1);
	Oracle huge = parse_decimal(digits(rng, 6000));
	Oracle mask = (Oracle(1) << 9000) - 1;
	BigInt x(huge.str()), y(mask.str());
	equal(x & y, huge & mask);
	equal(-x | y, -huge | mask);
	equal(x ^ -y, huge ^ -mask);
	for (unsigned bits : {1, 64, 119}) {
		Oracle m = (Oracle(1) << bits) - 1;
		BigInt small(m.str());
		equal(small & -x, m & -huge);
		equal(-x | small, -huge | m);
		equal(x ^ small, huge ^ m);
	}
	assert((x >> UINT64_MAX) == 0 && (-x >> UINT64_MAX) == -1);
	for (unsigned k : {1, 2, 3, 4, 5, 7, 9, 16, 31, 64, 127, 1024}) {
		for (unsigned len : {1u, 9u, 10u, 19u, 37u, 100u}) {
			Oracle r = parse_decimal(digits(rng, len)) + 1;
			Oracle p = pow(r, k);
			BigInt a(p.str());
			equal(kth_root(a, k), r);
			equal(kth_root(a - 1, k), r - 1);
			equal(kth_root(a + 1, k), k == 1 ? Oracle(r + 1) : r);
			if (len * k > 5000) break;
		}
	}
	assert(kth_root(BigInt(0), 5) == 0 && kth_root(x, UINT64_MAX) == 1);
	for (int i = 0; i < 200; ++i) {
		Oracle a = parse_decimal(digits(rng, 160));
		if (i % 2) a = -a;
		Oracle m = parse_decimal(digits(rng, 1 + rng() % 125));
		Oracle e = i % 3 ? Oracle(rng()) : parse_decimal(digits(rng, 64));
		Oracle residue = (a % m + m) % m;
		equal(pow_mod(BigInt(a.str()), BigInt(e.str()), BigInt(m.str())), powm(residue, e, m));
	}
	assert(pow_mod(BigInt(0), 0, 1) == 0 && pow_mod(BigInt(0), 0, 7) == 1);
	assert(pow_mod(BigInt(-2), 5, 13) == 7);
	for (int k : {64, 65, 119, 127, 128, 129, 191, 192, 256, 511, 1024}) {
		for (int delta : {-2, -1, 0, 1, 2}) {
			Oracle m = (Oracle(1) << k) + delta;
			Oracle e = (Oracle(1) << 130) + 37;
			equal(pow_mod(BigInt(123456789), BigInt(e.str()), BigInt(m.str())), powm(Oracle(123456789), e, m));
		}
	}
	for (int bits : {100, 3200, 6400}) {
		Oracle m = (Oracle(1) << bits) - (bits == 3200 ? 2 : 1);
		Oracle a = m - 123;
		for (int e : {3, 65537}) {
			equal(pow_mod(BigInt(a.str()), e, BigInt(m.str())), powm(a, e, m));
		}
	}
	for (int i = -3; i <= 10000; ++i) {
		bool prime = i > 1;
		for (int j = 2; j * j <= i; ++j) if (i % j == 0) prime = false;
		assert(is_prime(BigInt(i)) == prime);
	}
	assert(is_prime(BigInt("18446744073709551557")));
	assert(!is_prime(BigInt("3825123056546413051")));
	assert(is_prime((BigInt(1) << 127) - 1));
	assert(is_prime((BigInt(1) << 521) - 1));
	assert(!is_prime((BigInt(1) << 127) + 1));
	assert(!is_prime(BigInt("318665857834031151167461")));
	assert(!is_prime(((BigInt(1) << 127) - 1) * ((BigInt(1) << 89) - 1)));
	auto invalid = [](auto fn) {
		bool caught = false;
		try { fn(); } catch (const std::logic_error &) { caught = true; }
		assert(caught);
	};
	invalid([] { (void)kth_root(BigInt(1), 0); });
	invalid([] { (void)kth_root(BigInt(-1), 3); });
	invalid([] { (void)pow_mod(BigInt(2), -1, 5); });
	invalid([] { (void)pow_mod(BigInt(2), 3, 0); });
	invalid([] { (void)is_prime(BigInt(17), 0); });
}

void check_decimal_product() {
	for (int length : {8, 13, 16, 17, 18, 37, 72, 109}) {
		for (int i = 0; i < length; ++i) for (int byte : {0, 32, 47, 58, 128, 255}) {
			std::string text(length, '3');
			text[i] = char(byte);
			bool caught = false;
			try { [[maybe_unused]] BigInt x(text); }
			catch (const std::invalid_argument &) { caught = true; }
			assert(caught);
		}
	}
	for (int n = 1; n <= 36; ++n) for (char first = '1'; first <= '9'; ++first) {
		const std::string text = first + std::string(n - 1, '0');
		assert(BigInt("+00" + text).to_string() == text);
		assert((BigInt("-" + text) * -1).to_string() == text);
	}
	auto repeated = [](int n, int m) {
		std::string a, b;
		a.reserve(4 * n);
		b.reserve(4 * m);
		for (int i = 0; i < n; ++i) a += "5000";
		for (int i = 0; i < m; ++i) b += "4999";
		std::string product(4 * (n + m), '0');
		std::uint64_t carry = 0;
		for (int i = 0; i < n + m; ++i) {
			carry += 5000ULL * 4999 * std::min({i + 1, n, m, n + m - 1 - i});
			for (int j = 0; j < 4; ++j) {
				product[product.size() - 1 - 4 * i - j] = char('0' + carry % 10);
				carry /= 10;
			}
		}
		assert(!carry);
		assert((BigInt(a) * BigInt(b)).to_string() == product);
	};
	repeated(670, 310);
	repeated(3000, 750);
	repeated(1001, 7086);
	repeated(524286, 524286);
	repeated(524287, 524287);
}

int main() {
	check_decimal_product();
	check_operations();
	check_sqrt();
	check_division_boundaries();
	check_carry_blocks();
#if defined(__x86_64__) || defined(__i386__)
	if (__builtin_cpu_supports("avx512dq")) {
		using namespace bigint_detail;
		for (Word digit : {Word(0), Word(1), base / 2, base - 1}) {
			Magnitude a(32), b(32);
			Word expected_carry = 0;
			for (std::size_t i = 0; i < a.size(); ++i) {
				b[i] = base - 13 - Word(7131 * i);
				a[i] = Word((std::uint64_t(digit) * b[i] + base - 1 + (i % 3)) % base);
			}
			auto expected = a;
			for (std::size_t i = 0; i < a.size(); ++i) {
				const auto product = std::uint64_t(digit) * b[i] + expected_carry;
				const auto low = Word(product % base);
				const bool borrow = expected[i] < low;
				expected[i] = expected[i] + (borrow ? base : 0) - low;
				expected_carry = Word(product / base) + borrow;
			}
			std::size_t offset = 0;
			assert(subtract_product_512(a.data(), b.data(), offset, a.size(), digit) == expected_carry);
			assert(offset == a.size() && a == expected);
		}
	}
#endif
	equal(BigInt(), 0);
	for (std::string_view text : {"0", "-0", "+0", "00000", "-00000", "+00001", "000123456789012345678901234567890", "-999999999999999999999999999999"})
		equal(BigInt(text), parse_decimal(text));
	for (const std::string &text : std::vector<std::string>{"", "+", "-", " 1", "1 ", "1x", "0x10", "--1", "+-1", "1_000", std::string("12\0" "3", 4)}) {
		bool caught = false;
		try { [[maybe_unused]] BigInt value(text); }
		catch (const std::invalid_argument &) { caught = true; }
		assert(caught);
	}
	for (int pos = 1; pos < 19; ++pos) for (int byte = 0; byte < 256; ++byte) {
		std::string text = "1234567890123456789";
		text[pos] = static_cast<char>(byte);
		bool caught = false;
		try { [[maybe_unused]] BigInt value(text); }
		catch (const std::invalid_argument &) { caught = true; }
		assert(caught == (byte < '0' || byte > '9'));
	}
	for (std::int64_t value : {std::numeric_limits<std::int64_t>::min(), std::int64_t(-1000000001), std::int64_t(-1), std::int64_t(0), std::int64_t(1), std::numeric_limits<std::int64_t>::max()})
		equal(BigInt(value), Oracle(value));
	for (std::uint64_t value : {std::uint64_t(0), std::uint64_t(1000000000), std::numeric_limits<std::uint64_t>::max()})
		equal(BigInt(value), Oracle(value));
	check(parse_decimal("6999999993000000008"), parse_decimal("999999999000000001"));
	check(parse_decimal("6999999993000000007"), parse_decimal("999999999000000001"));
	__uint128_t unsigned_max = ~__uint128_t(0);
	__int128_t signed_max = __int128_t(unsigned_max >> 1), signed_min = -signed_max - 1;
	equal(BigInt(unsigned_max), parse_decimal("340282366920938463463374607431768211455"));
	equal(BigInt(signed_max), parse_decimal("170141183460469231731687303715884105727"));
	equal(BigInt(signed_min), parse_decimal("-170141183460469231731687303715884105728"));
	for (int a = -16; a <= 16; ++a) for (int b = -16; b <= 16; ++b) check(Oracle(a), Oracle(b), true);
	{
		const auto boundary = parse_decimal("1" + std::string(36, '0'));
		for (int sign : {-1, 1}) {
			check(sign * (boundary - 1), sign * 999999937, true);
			check(sign * boundary, -sign * (boundary - 1), true);
			check(sign * (boundary + 1), sign * 999999937, true);
			BigInt x(Oracle(sign * (boundary - 1)).str());
			if (sign > 0) ++x;
			else --x;
			equal(x, sign * boundary);
			if (sign > 0) --x;
			else ++x;
			equal(x, sign * (boundary - 1));
		}
	}
	for (int sign : {-1, 1}) for (int limbs : {1, 2, 3, 7, 31, 64, 127, 128, 129}) {
		Oracle power = parse_decimal("1" + std::string(9 * limbs, '0'));
		for (int delta : {-1, 0, 1}) check(sign * (power + delta), Oracle(sign * 999999999), true);
	}
	for (int a : {-1, 0, 1}) {
		BigInt value(a);
		equal(value++, a);
		equal(value, a + 1);
		equal(++value, a + 2);
		equal(value--, a + 2);
		equal(--value, a);
		equal(value + 3, a + 3);
		equal(3 + value, a + 3);
		equal(3 - value, 3 - a);
		equal(3 * value, 3 * a);
	}
	for (int operation = 0; operation < 5; ++operation) {
		BigInt value(-17), original = value;
		bool caught = false;
		try {
			if (operation == 0) value /= 0;
			if (operation == 1) value %= 0;
			if (operation == 2) static_cast<void>(value / 0);
			if (operation == 3) static_cast<void>(value % 0);
			if (operation == 4) static_cast<void>(divmod(value, BigInt(0)));
		} catch (const std::domain_error &) { caught = true; }
		assert(caught && value == original);
	}
	for (int sign : {-1, 1}) {
		const Oracle boundary = parse_decimal("1" + std::string(90, '0'));
		BigInt value(Oracle(sign * boundary).str());
		if (sign > 0) --value;
		else ++value;
		equal(value, sign * (boundary - 1));
		if (sign > 0) ++value;
		else --value;
		equal(value, sign * boundary);
	}
	{
		BigInt original("-123456789012345678901234567890"), copy(original);
		BigInt moved(std::move(copy));
		assert(moved == original && copy == 0);
		copy = original;
		BigInt target(99);
		target = std::move(copy);
		assert(target == original && copy == 0);
		BigInt *same = &target;
		target = std::move(*same);
		assert(target == original);
		target = *same;
		assert(target == original);
		std::ostringstream out;
		out << original << ' ' << BigInt(0) << ' ' << BigInt(999999999);
		assert(out.str() == "-123456789012345678901234567890 0 999999999");
		std::istringstream in("  -000123 +000456 0");
		BigInt a, b, c;
		in >> a >> b >> c;
		assert(!in.fail() && a == -123 && b == 456 && c == 0);
		for (std::string text : {"", "abc", "12x", "+", "--7"}) {
			BigInt value(91);
			std::istringstream invalid(text);
			invalid >> value;
			assert(invalid.fail() && value == 91);
		}
	}
	std::mt19937_64 random(238798532);
	for (int trial = 0; trial < 400; ++trial) {
		Oracle a = parse_decimal(digits(random, random() % 150));
		Oracle b = parse_decimal(digits(random, random() % 150));
		if (random() & 1) a = -a;
		if (random() & 1) b = -b;
		check(a, b, true);
	}
	for (int trial = 0; trial < 45; ++trial) {
		int a_length = 200 + random() % 2200, b_length = 100 + random() % 1300;
		Oracle a = parse_decimal(digits(random, a_length));
		Oracle b = parse_decimal(digits(random, b_length));
		if (trial & 1) a = -a;
		if (trial & 2) b = -b;
		check(a, b);
	}
	for (int limbs : {63, 64, 65, 127, 128, 129, 255, 256, 257}) {
		Oracle a = parse_decimal(digits(random, 9 * limbs));
		Oracle b = parse_decimal(digits(random, 9 * limbs - 1));
		check(a, b, true);
		check(a * b + 7, -b);
	}
	for (int limbs : {17, 18, 128}) {
		const auto nines = parse_decimal(std::string(9 * limbs, '9'));
		check(nines, nines, true);
	}
	for (std::string leading : {"1", "499999999", "500000000", "999999999"}) {
		Oracle divisor = parse_decimal(leading + std::string(9 * 129, '0') + "1");
		Oracle quotient = parse_decimal(std::string(9 * 131, '9'));
		check(divisor * quotient, divisor);
		check(-divisor * quotient - divisor + 1, divisor);
	}
	{
		Oracle divisor = parse_decimal(std::string(9 * 261, '9'));
		Oracle quotient = parse_decimal("1" + std::string(9 * 66, '0'));
		const auto a = BigInt(Oracle(divisor * quotient - 1).str()), b = BigInt(divisor.str());
		auto [q, r] = divmod(a, b);
		equal(q, quotient - 1);
		equal(r, divisor - 1);
	}
	for (int n : {35, 36, 64, 82, 99, 127, 128, 129, 254, 255, 256, 512}) {
		const Oracle divisor = parse_decimal("1" + std::string(8 * (n - 1) - 1, '0') + "1");
		for (int length : {12, 129, 2 * n + 7}) {
			const Oracle quotient = parse_decimal(std::string(8 * length, '9'));
			for (int sign : {-1, 1}) {
				const Oracle remainder = sign < 0 ? Oracle(divisor - 1) : Oracle(0);
				const Oracle dividend = sign * (quotient * divisor + remainder);
				const auto [q, r] = divmod(BigInt(dividend.str()), -BigInt(divisor.str()));
				equal(q, -sign * quotient);
				equal(r, sign * remainder);
			}
		}
	}
	for (int length : {4096, 10000}) {
		Oracle a = parse_decimal(digits(random, length));
		Oracle b = parse_decimal(digits(random, length / 2));
		check(a, -b, true);
		check(-a * b + 999999999, b);
		Oracle nines = parse_decimal(std::string(length, '9'));
		check(nines, parse_decimal("1" + std::string(length / 2, '0') + "1"));
	}
}

#include "components/fast_io_u64.hpp"
#include <cassert>
#include <random>
#include <string>
#include <vector>

using U = std::uint64_t;
using fast_io_detail::read_u64;

void input_test(const std::vector<U> &a, std::size_t split, bool irregular = false) {
	std::string text = "#42\n";
	for (std::size_t i = 0; i < a.size(); ++i) {
		if (irregular && i % 17033 == 6000) text += "\r\n   \t" + std::string(90, '0');
		text += std::to_string(a[i]) + (i % 151 == 0 ? '\n' : ' ');
	}
	text += "37";
	auto run = [&](FILE *file) {
		assert(file && std::fseek(file, 1, SEEK_SET) == 0);
		fast_io_detail::ResidueInput input(file);
		std::vector<U> b(a.size() + 1, 1);
		U x;
		assert(input.read(x) && x == 42);
		read_u64(input, std::span(b).first(split));
		assert(b[split] == 1);
		read_u64(input, std::span(b).subspan(split, a.size() - split));
		assert(b.back() == 1);
		b.pop_back();
		assert(b == a && input.read(x) && x == 37 && !input.read(x));
	};
	FILE *file = std::tmpfile();
	assert(file && std::fwrite(text.data(), 1, text.size(), file) == text.size());
	run(file);
	std::fclose(file);
#if defined(__linux__)
	file = fmemopen(text.data(), text.size(), "r");
	run(file);
	std::fclose(file);
#endif
}

void output_test(const std::vector<U> &a) {
	FILE *file = std::tmpfile();
	assert(file);
	std::vector<std::size_t> sizes{0, 1, 127, 128, 129, 136, 8191, 8192, 8193, 16384, a.size()};
	{
		FastOutput out(file);
		fast_io_detail::U64Output writer(out);
		for (auto n : sizes) writer.write(std::span(a).first(n));
		writer.write(std::span(a).first(8192), false);
		writer.write(std::span(a).subspan(8192));
		assert(out.flush());
	}
	std::rewind(file);
	sizes.push_back(a.size());
	for (auto n : sizes) {
		for (std::size_t i = 0; i < n; ++i) {
			int c;
			do c = std::fgetc(file); while (c == ' ');
			const auto expected = std::to_string(a[i]);
			for (char d : expected) {
				assert(c == d);
				c = std::fgetc(file);
			}
			assert(c == (i + 1 == n ? '\n' : ' '));
		}
		if (!n) assert(std::fgetc(file) == '\n');
	}
	assert(std::fgetc(file) == EOF);
	std::fclose(file);
}

int main() {
	std::mt19937_64 rng(1812);
	std::vector<U> a(49157);
	for (auto &x : a) x = rng();
	for (std::size_t n : {0, 1023, 1024, 32768}) input_test(a, n);
	input_test(a, 6553, true);
	for (auto &x : a) x = rng() % 10;
	input_test(a, 1);
	output_test(a);
	std::size_t i = 0;
	for (U k = 1, j = 0; j < 20; ++j, k *= 10)
		for (U x : {k - 1, k, k + 1, ~U(0)}) a[i++] = x;
	for (; i < a.size(); ++i) {
		const U d = i % 2 ? 1000000000000ULL : 100000000ULL;
		a[i] = i % 3 ? rng() / d * d - (i % 5 == 0) : rng();
	}
	input_test(a, 8192);
	output_test(a);
}

#include "components/fast_io_residues.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>

int main() {
	std::vector<unsigned> values;
	for (int i = 0; i < 25600; ++i) values.push_back(i % 10);
	for (int i = 0; i < 25600; ++i) values.push_back(i % 2 ? 998244353 : 999999999);
	for (unsigned i = 1000000000; i <= 1000000006; ++i) values.push_back(i);
	values.push_back(UINT32_MAX);
	for (std::size_t n : {0, 1, 63, 64, 65, 255, 256, 257, 1023, 1024, 1025, 25599, 25600, 25601, 51199, 51200, 51208}) {
		auto *file = std::tmpfile();
		assert(file);
		{
			FastOutput out(file);
			out.println(21u);
			fast_io_detail::write_residues(out, {values.data(), n});
			if (n <= 1025) {
				fast_io_detail::write_residues(out, {values.data() + 25600, n});
				fast_io_detail::write_residues(out, {values.data() + values.size() - n, n});
			}
			out.println(42u);
		}
		std::rewind(file);
		{
			FastInput in(file);
			unsigned x;
			assert(in.read(x) && x == 21);
			for (std::size_t i = 0; i < n; ++i) assert(in.read(x) && x == values[i]);
			if (n <= 1025) {
				for (std::size_t i = 0; i < n; ++i) assert(in.read(x) && x == values[25600 + i]);
				for (std::size_t i = 0; i < n; ++i) assert(in.read(x) && x == values[values.size() - n + i]);
			}
			assert(in.read(x) && x == 42);
			assert(!in.read(x));
		}
		std::fclose(file);
	}
}

#define PROBLEM "https://judge.yosupo.jp/problem/bell_number"
#include "math/bell_number.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n; input.read(n);
#if CP_GCC_LINUX64
	if (bell_number_detail::use_native(n)) {
		using namespace bell_number_detail;
		const std::size_t size = n + 1;
		Arena arena(Arena::footprint(size) + scratch_words(size));
		const auto result = arena.take(size);
		compute<false>(arena, result.data(), size);
		fps_detail::write_coefficients_native(output, result.data(), size);
		return 0;
	}
#endif
	const auto result = bell_number(n);
	fps_detail::write_coefficients(output, result.data(), result.size());
}

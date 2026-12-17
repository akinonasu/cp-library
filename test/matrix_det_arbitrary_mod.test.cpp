#define PROBLEM "https://judge.yosupo.jp/problem/matrix_det_arbitrary_mod"
#include "../math/determinant_mod.hpp"
#include "../math/matrix_light.hpp"
#include "../components/fast_io_bulk.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	std::uint32_t mod = 0;
	in.read(n); in.read(mod);
	Matrix<std::uint32_t> a(n);
	read_unsigned(in, {a.data(), std::size_t(n) * n});
	out.println(determinant_mod(a, mod));
}

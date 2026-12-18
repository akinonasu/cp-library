#define PROBLEM "https://yukicoder.me/problems/no/3869"
#include "components/fast_io.hpp"
#include "convolution/symmetric_group_convolution.hpp"
#include "math/matrix.hpp"
#include "math/mint.hpp"
#include <algorithm>
#include <vector>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	SymmetricGroupFFT<> fft(n);
	std::vector<mint> laplacian(fft.size());
	mint degree = 0;
	for (auto &x : laplacian) {
		int weight = 0;
		in.read(weight);
		degree += weight;
		x = -mint(weight);
	}
	laplacian[0] = degree;
	auto transformed = fft.forward(laplacian);
	mint answer = 1;
	for (const auto &block : fft.blocks()) {
		if (block.partition.size() == 1) continue;
		int d = block.dimension;
		Matrix<mint> matrix(d);
		std::copy_n(transformed.data() + block.offset, d * d, matrix.data());
		answer *= matrix.det().pow(d);
	}
	answer /= fft.size();
	if (n <= 4) {
		const int m = fft.size() - 1;
		Matrix<mint> minor(m);
		std::vector<mint> basis(fft.size());
		for (int i = 0; i < m; ++i) {
			basis[i] = 1;
			auto row = symmetric_group_convolution(fft, basis, laplacian);
			std::copy_n(row.begin(), m, minor.data() + i * m);
			basis[i] = 0;
		}
		if (minor.det() != answer) return 1;
	}
	out.println(answer.val());
}

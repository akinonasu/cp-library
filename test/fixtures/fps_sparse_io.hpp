#ifndef TEST_FPS_SPARSE_IO_HPP
#define TEST_FPS_SPARSE_IO_HPP

#include "fps_bulk_io.hpp"
#include <algorithm>
#include <utility>
#include <vector>

inline fps read_sparse_fps(FastInput &input, int count, int size = 0) {
	std::vector<std::pair<int, unsigned>> terms(count);
	for (auto &[degree, value] : terms) {
		input.read(degree);
		input.read(value);
		size = std::max(size, degree + 1);
	}
	fps result;
#if CP_GCC_LINUX64
	if (fps_detail::NTT::vectorized()) fps_detail::prepare_fps_output(result, size);
#endif
	result.resize(size);
	for (auto [degree, value] : terms) result[degree] = mint::raw(value);
	return result;
}

#endif

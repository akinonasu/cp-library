#ifndef CP_COMPONENTS_FAST_IO_RESIDUES_HPP
#define CP_COMPONENTS_FAST_IO_RESIDUES_HPP

#include "fps_write.hpp"
#include <span>

namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
template <std::size_t block = fps_io_fields::kBlock>
inline void write_fields(FastOutput &output, std::span<const unsigned> values) {
	static_assert(block > 0);
	alignas(32) char text[11 * block];
	while (!values.empty()) {
		const auto n = std::min(values.size(), block);
		const auto *p = values.data();
		unsigned largest = 0;
		for (std::size_t i = 0; i < n; ++i) largest = std::max(largest, p[i]);
		char *end = text;
		std::size_t i = 0;
		if (largest < 10) {
			for (; i < n; ++i) text[i * 2] = char('0' + p[i]), text[i * 2 + 1] = ' ';
			end += 2 * n;
		} else if (largest < 1000000000 && n >= 16) {
			i = n / 16 * 16;
			fps_io_fields::detail::format(end, p, i, fps_io_fields::detail::kConstants);
			end += 10 * i;
		}
		for (; i < n; ++i) {
			end = BulkOutput::number(end, p[i]);
			*end++ = ' ';
		}
		values = values.subspan(n);
		if (values.empty()) end[-1] = '\n';
		BulkOutput::write(output, {text, std::size_t(end - text)});
	}
}
#pragma GCC pop_options
#endif
inline void write_residues(FastOutput &output, std::span<const unsigned> values) {
#if CP_GCC_LINUX64
	if (values.size() >= 64 && __builtin_cpu_supports("avx2")) {
		if (values.size() <= 1024) return write_fields<1024>(output, values);
		return write_fields(output, values);
	}
#endif
	for (std::size_t i = 0; i < values.size(); ++i) {
		output.write(values[i]);
		output.write(i + 1 == values.size() ? '\n' : ' ');
	}
}
}
#endif

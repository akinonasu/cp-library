#ifndef TEST_FPS_COMPOSE_IO_HPP
#define TEST_FPS_COMPOSE_IO_HPP

#include "components/fast_io_residue_input.hpp"
#include "components/fps_write.hpp"
#include "components/fps_compose_blocked.hpp"
#include "fps/compose_light.hpp"
#include <charconv>
#include <cstdio>

inline void solve_composition() {
	fast_io_detail::ResidueInput input;
	int n = 0;
	input.read(n);
#if CP_GCC_LINUX64
	if (mint_detail::Ops::vectorized()) {
		using namespace fps_detail::composition_poly;
		constexpr std::size_t base = detail::kComposeBase;
		if (n <= int(base)) {
			Word a[base], b[base], c[base];
			const std::size_t size = n;
			read_unsigned(input, Words(a, size));
			read_unsigned(input, Words(b, size));
			detail::compose_direct(ConstWords(a, size), ConstWords(b, size), Words(c, size));
			char text[10 * base], *p = text;
			for (int i = 0; i < n; ++i) {
				p = std::to_chars(p, p + 9, c[i]).ptr;
				*p++ = i + 1 == n ? '\n' : ' ';
			}
			std::fwrite(text, 1, p - text, stdout);
			return;
		}
		ComposeWorkspace work(n);
		auto f = work.outer(), g = work.inner();
		read_unsigned(input, f);
		read_unsigned(input, g);
		work.run(ConstWords(f), n);
		FastOutput output;
		fps_detail::write_coefficients_native(output, g.data(), n);
		return;
	}
#endif
	fps f(n), g(n);
	for (auto *a : {&f, &g}) for (auto &x : *a) {
		unsigned v = 0;
		input.read(v);
		x = mint::raw(v);
	}
	FastOutput output;
	for (auto x : compose(f, g)) {
		output.write(x.val());
		output.write(' ');
	}
	output.write('\n');
}

#endif

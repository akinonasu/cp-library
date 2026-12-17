#ifndef TEST_FPS_COMPOSE_IO_HPP
#define TEST_FPS_COMPOSE_IO_HPP

#include "components/fast_io_residue_input.hpp"
#include "components/fps_write.hpp"
#include "components/fps_compose_blocked.hpp"
#include "fps/compose_light.hpp"

inline void solve_composition() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	int n = 0;
	input.read(n);
#if CP_GCC_LINUX64
	if (n > int(fps_detail::composition_poly::detail::kComposeBase) && mint_detail::Ops::vectorized()) {
		using namespace fps_detail::composition_poly;
		Arena arena(workspace_words(n) + Arena::footprint(n));
		auto f = arena.take(n), g = arena.take(n);
		read_unsigned(input, f);
		read_unsigned(input, g);
		compose_inplace(arena, ConstWords(f), g, n);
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
	for (auto x : compose(f, g)) {
		output.write(x.val());
		output.write(' ');
	}
	output.write('\n');
}

#endif

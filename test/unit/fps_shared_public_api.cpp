#include "fps/fps.hpp"
#include "fps/taylor_shift.hpp"
#include "fps/bostan_mori.hpp"
#include "fps/linear_recurrence.hpp"
#include "fps/multipoint_eval.hpp"
#include "fps/interpolate.hpp"
#include "fps/compose.hpp"
#include "fps/compositional_inverse.hpp"
#include "fps/polynomial_gcd.hpp"
#include "fps/power_projection.hpp"
#include "fps/rational_fps_coefficients.hpp"
#include "fps/fps_light.hpp"
#include "fps/fps_light_algorithms.hpp"
#include "fps/compose_light.hpp"
#include "fps/compositional_inverse_light.hpp"
#include "fps/polynomial_gcd_light.hpp"
#include "fps/power_projection_light.hpp"
#include "fps/rational_fps_coefficients_light.hpp"
#include "test/fixtures/fps_public_api.hpp"

static_assert(!std::is_same_v<fps, light_fps>);

template <class F>
void check_pow() {
	using fps_public_api_test::require;
	require(F{}.pow(0).empty());
	require(F{}.pow(0, 3) == F{1, 0, 0});
	require(F{}.pow(9, 3) == F(3));
	require(F{1, 1}.pow(3, 4) == F{1, 3, 3, 1});
	require(F{0, 0, 2}.pow(3, 6) == F(6));
	require(F{0, 0, 2}.pow(3, 7) == F{0, 0, 0, 0, 0, 0, 8});
	require(F{0, 1}.pow(9223372036854775807LL, 3) == F(3));
	for (int n : {1024, 1281, 2048}) {
		F a(n);
		for (int i = 0; i < n; ++i) a[i] = 7 + 19 * i;
		F expected = a;
		for (int e = 2; e <= 4; ++e) {
			expected = (expected * a).pre(n);
			require(a.pow(e) == expected);
			require(a.pow(mint::mod() + e) == expected * a[0]);
			F shifted = a;
			shifted.insert(shifted.begin(), 3, 0);
			F want = expected;
			want.insert(want.begin(), 3 * e, 0);
			require(shifted.pow(e, n + 3 * e) == want);
		}
	}
	for (int first : {0, 2}) {
		F a(37);
		for (int i = first; i < 37; ++i) a[i] = 3 * i + 7;
		for (int n : {0, 1, 19, 37, 89, 313}) {
			F expected(n);
			if (n) expected[0] = 1;
			for (int k = 0; k <= 5; ++k) {
				require(a.pow(k, n) == expected);
				if (k <= 1) require(a.pow(2LL * mint::mod() + k, n) == expected * (a[0] * a[0]));
				F next(n);
				for (int i = 0; i < n; ++i)
					for (int j = 0; j < 37 && i + j < n; ++j) next[i + j] += expected[i] * a[j];
				expected.swap(next);
			}
		}
	}
}

int main() {
	fps_public_api_test::check();
	check_pow<fps>();
	check_pow<light_fps>();
}

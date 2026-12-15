#ifndef CONVOLUTION_MOD_HPP
#define CONVOLUTION_MOD_HPP

#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
namespace convolution_mod_detail {
struct MixedBackend;
using DefaultBackend = MixedBackend;
}
#endif

#include "../components/convolution_mod_backend.hpp"
#include "../components/convolution_mod_mixed.hpp"

namespace convolution_mod_detail {
struct MixedBackend : FullBackend {
#if CP_GCC_LINUX64
	using Dense = DenseProduct<mixed::Product>;
#endif
};
}

#endif

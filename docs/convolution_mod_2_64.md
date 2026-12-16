---
title: "mod 2^64 の畳み込み"
documentation_of: //convolution/convolution_mod_2_64.hpp
library_category: convolution
---

符号なし 64 bit 整数列の畳み込みを求めます。積や和が 64 bit に収まらないときも、下位 64 bit を正確に返します。

```cpp
#include "lib/convolution/convolution_mod_2_64.hpp"
#include <cassert>
#include <cstdint>
#include <vector>

int main() {
	using T = std::uint64_t;
	std::vector<T> a{UINT64_MAX, 1}, b{2, 2};
	assert((convolution_mod_2_64(a, b) == std::vector<T>{UINT64_MAX - 1, 0, 2}));
}
```

同じ符号なし 64 bit 整数型 `T` の `std::vector<T>` を 2 個、定数項から順に並べて渡します。入力は変更しません。どちらかが空なら空配列を返します。

両方が非空のとき、入力長を $$N,M$$ とし、$$N+M-1 \le 2^{22}$$ とします。返り値の長さは $$N+M-1$$ で、$$0 \le k < N+M-1$$ に対して $$\displaystyle c_k=\left(\sum_{i+j=k} a_i b_j\right)\bmod 2^{64}$$ です。

$$L=N+M$$ とします。

| 操作 | 返り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `convolution_mod_2_64(a,b)` | 積の係数列 `std::vector<T>` | $$O(L\log L)$$ | $$O(L)$$ |

大きな一般の入力では 5 つの素数で NTT を行い、中国剰余定理で復元します。時間は $$O(L\log L)$$、追加空間は $$O(L)$$ です。変換の表は呼び出しごとに作り、共有する定数は $$O(1)$$ 空間です。空入力は定数時間です。

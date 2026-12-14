---
title: 行列累乗和（Matrix Power Sum）
documentation_of: //math/matrix_power_sum.hpp
library_category: math/linear_algebra
---

```cpp
#include "lib/math/matrix_power_sum.hpp"
#include "lib/math/mint.hpp"
#include <cassert>

int main() {
	Matrix<mint> a = { {1, 1}, {0, 1} };
	auto s = matrix_power_sum(a, 4);
	assert(s == Matrix<mint>({ {4, 6}, {0, 4} }));
}
```

`matrix_power_sum(const M& a, std::uint64_t k)` は正方行列 $$A$$ に対して、指数の範囲を $$0\le i<k$$ とする和 $$\displaystyle\sum_{i=0}^{k-1} A^i$$ を同じ型 `M` で返します。入力は変更しません。

- `k = 0` では零行列、`k = 1` では単位行列を返します。空の正方行列では常に空の正方行列を返します。
- [行列](matrix.md) の `Matrix<T>` に加え、`math/matrix_light.hpp` の `LightMatrix<T>`、`math/matrix_mod2.hpp` の [MatrixMod2](matrix_mod2.md) も使えます。各型の行列加算・行列積の条件を満たし、整数型では途中の計算も型の範囲に収まる必要があります。
- $$A-I$$ が正則でない場合にも使えます。

## 計算量

行列の次数を $$n$$ とします。前計算や共有表は不要です。

| 型 | 時間 | 追加空間 |
| --- | --- | --- |
| `Matrix<T>` | 最悪 $$O(n^3\log k)$$、固定素数法でフロベニウス標準形への分解に成功した場合は $$O(n^3+n^2\log k)$$ | $$O(n^2)$$ |
| `LightMatrix<T>` | 最悪 $$O(n^3\log k)$$ | $$O(n^2)$$ |
| `MatrixMod2` | 1 行の 64 ビット語数を $$w=\lceil n/64\rceil$$ として最悪 $$O(n^2 w\log k)$$ | $$O(nw)$$ |

`k <= 2` では行列積を行わず、通常版・軽量版は $$O(n^2)$$ 時間、`MatrixMod2` は $$O(nw)$$ 時間です。通常版の高速化は [行列累乗](matrix_power.md) と同じ modint が対象です。小さい行列や指数、分解に失敗した場合は二分法で計算します。

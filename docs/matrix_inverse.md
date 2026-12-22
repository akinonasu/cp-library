---
title: 逆行列（mod 998244353）
documentation_of: //math/matrix_inverse.hpp
library_category: math/linear_algebra
---

[行列](matrix.md) の要素型が [mint](mint.md) のときに使える逆行列の計算です。大きな正方行列に向きます。ほかの要素型では `a.inverse()` を使います。

```cpp
#include "lib/math/matrix_inverse.hpp"
#include <cassert>

int main() {
	Matrix<mint> a = { {1, 2}, {3, 5} };
	auto b = matrix_inverse(a);
	assert(b && *b == Matrix<mint>({ {-5, 2}, {3, -1} }));
	Matrix<mint> c = { {1, 2}, {2, 4} };
	assert(!matrix_inverse(c));
}
```

`matrix_inverse(a)` は $$n$$ 次正方行列を `const Matrix<mint>&` で受け取り、入力を変更しません。既定引数はありません。行番号・列番号はともに 0 始まりの `[0,n)` です。

返り値は `std::optional<Matrix<mint>>` です。$$998244353$$ を法として、左右どちらから $$a$$ に掛けても単位行列になる逆行列を返します。特異行列なら `std::nullopt` を返します。例えば同じ行が 2 行あれば特異です。0 行 0 列の逆行列は 0 行 0 列の行列です。

## 計算量

Linux x86-64 の GCC で AVX2 が使える場合、大きさに応じて [Strassen–Winograd 法によるブロック逆行列](matrix_winograd_inverse.md) を使います。部分行列の逆行列をすべて計算できる場合、この方法の時間は $$O(n^{\log_2 7})$$ です。部分行列が特異な場合は、元の行列全体が特異かどうかを確認し、必要なら `a.inverse()` で計算します。

最悪時間は $$O(n^3)$$、結果を含む追加空間は $$O(n^2)$$ です。各行・各列に非零成分がちょうど 1 個ずつある場合は $$O(n^2)$$ 時間です。呼び出しをまたいで保持する表はありません。

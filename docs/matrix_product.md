---
title: 行列積（mod 998244353）
documentation_of: //math/matrix_product.hpp
library_category: math/linear_algebra
---

[行列](matrix.md) の要素型が [mint](mint.md) のときに使える行列積です。大きくて正方形に近い行列に向きます。ほかの要素型では `a * b` を使います。

```cpp
#include "lib/math/matrix_product.hpp"
#include <cassert>

int main() {
	Matrix<mint> a = { {1, 2, 3}, {4, 5, 6} };
	Matrix<mint> b = { {7, 8}, {9, 10}, {11, 12} };
	auto c = matrix_product(a, b);
	assert(c == Matrix<mint>({ {58, 64}, {139, 154} }));
}
```

`matrix_product(a, b)` は左の行列 `a` の列数と右の行列 `b` の行数が等しいとき、積を `Matrix<mint>` で返します。いずれも `const Matrix<mint>&` で受け取り、変更しません。同じ行列を両方に指定できます。既定引数はありません。

`a` が $$n\times k$$、`b` が $$k\times m$$ のとき、結果は $$n\times m$$ です。行・列は 0 始まりで、$$0\le i<n,\ 0\le j<m$$ に対して成分は $$\displaystyle\sum_{t=0}^{k-1} a(i,t)b(t,j)$$ を $$998244353$$ で割った余りです。行数・列数が 0 でも使えます。$$k=0$$ なら零行列を返します。

## 計算量

Strassen–Winograd 法でゼロ埋め後の 3 辺が同じ長さ $$s$$ になる場合、[部分積の計算順](matrix_winograd.md)を調整し、入力のコピーと部分積に合計 $$5s^2/2$$ 要素分の領域を使います。例えば $$s=1024$$ なら、結果の行列とは別にこの領域が 10 MiB です。

$$N=\max(n,k,m)$$ とします。Linux x86-64 の GCC で AVX2 が使え、各辺が十分に大きく最長辺が最短辺の 4 倍以下のとき、Strassen–Winograd 法を使う場合があります。この場合は時間 $$O(N^{\log_2 7})$$、それ以外は通常の行列積を使い時間 $$O(nkm)$$ です。結果を含む追加空間はどちらも $$O(nk+km+nm)$$ です。$$k=0$$ のときは結果の構築に $$O(nm)$$ 時間と空間を使います。保持する前計算表はありません。

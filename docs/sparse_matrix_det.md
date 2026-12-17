---
title: 疎行列の行列式（Wiedemann 法）
documentation_of: //math/sparse_matrix_det.hpp
library_category: math/linear_algebra
---

[疎行列](sparse_matrix.md) の行列式を素数 mod で求めます。密行列を作るメモリがない場合は `try_sparse_matrix_det` を使います。

```cpp
#include "lib/math/sparse_matrix_det.hpp"
#include "lib/math/mint.hpp"
#include <cassert>

int main() {
	SparseMatrix<mint> a(3, 3, { {0, 2, 2}, {1, 0, 3}, {2, 1, 4} });
	assert(sparse_matrix_det(a) == mint(24));
	auto value = try_sparse_matrix_det(a, 123);
	assert(value && *value == mint(24));
}
```

`a` は $$n$$ 次の正方行列 `SparseMatrix<T>` で、`0 <= n && n < INT_MAX / 2` とします。重複する位置は構築時に加算されます。`T` は `mint` など、32 ビット符号なし整数に収まる素数を `T::mod()` で返す modint です。整数からの構築・等値比較と正確な四則演算ができる型を使います。`seed` は `std::uint64_t` の擬似乱数の種です。

- `try_sparse_matrix_det(a,seed = 0)` は 1 回試行し、値を確定できたら行列式を `std::optional<T>` で返します。確定できなければ `std::nullopt` を返します。別の `seed` で再試行できます。
- `sparse_matrix_det(a,seed = 0)` は行列式を `T` で返します。最大 3 回試行し、それでも確定できないときだけ残った部分を密行列にして掃き出します。小さな素数を法にすると、この処理が必要になることがあります。

どちらも入力を変更せず、空行列には 1 を返します。特異行列の行列式は 0 です。`std::nullopt` は特異であることを意味しません。乱数は値を確定できるかどうかにだけ影響します。

非零成分が 1 個の行または列を順に余因子展開し、零行・零列が見つかれば 0 を返します。残った行列にランダムな正則対角行列を掛け、行列の累乗をベクトルで挟んで得た数列に [Berlekamp–Massey 法](berlekamp_massey.md) を適用します。最小の漸化式の位数が行列の次数に等しければ行列式が求まり、正の位数で最後の係数が 0 なら特異と分かります。

非零成分の個数を $$s$$ とし、要素の演算を定数時間とします。`try_sparse_matrix_det` は最悪時間 $$O(n(n+s))$$、追加空間 $$O(n+s)$$ です。`sparse_matrix_det` も疎行列のまま確定すれば時間 $$O(n(n+s))$$、追加空間 $$O(n+s)$$ です。密行列を使うときは特異行列の場合も含めて最悪時間 $$O(n^3)$$、追加空間 $$O(n^2)$$ です。

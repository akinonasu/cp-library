---
title: 任意 mod の行列式
documentation_of: //math/determinant_mod.hpp
library_category: math/linear_algebra
---

正方行列の行列式を指定した法で求めます。行の消去にユークリッドの互除法を使うので、合成数を法にする場合や、ピボットの逆元が存在しない場合にも使えます。

```cpp
#include "lib/math/determinant_mod.hpp"
#include "lib/math/matrix.hpp"
#include "lib/math/modint.hpp"
#include <cassert>

int main() {
	Matrix<int> a = { {6, 5}, {4, 3} };
	assert(determinant_mod(a, 12) == 10);
	using F = StaticModint<12>;
	Matrix<F> b = { {6, 5}, {4, 3} };
	assert(determinant_mod(b) == F(10));
}
```

`a` は `Matrix<T>` または `std::vector<std::vector<T>>` で表す $$n\times n$$ 行列です。$$n$$ は非負の `int` で、行・列の添字は 0 始まりです。入力を変更しません。

- `determinant_mod(a,m)` は $$\det(a)$$ を正整数 `m` で割った余りを `std::uint32_t` で返します。`m` は `std::uint32_t`、`T` は 64 ビット以下の符号付きまたは符号なし整数型です。負の成分も渡せます。
- `determinant_mod(a)` は modint の行列について行列式を `T` で返します。`T::mod()` が正の 32 ビット符号なし整数の法を返し、`x.val()` が非負の最小剰余を返し、`T::raw(r)` でその剰余から値を構築できる型を使います。

どちらも空行列の行列式は 1 としてから剰余を取ります。法が 1 なら常に 0 です。

32 ビットの法に対して、両操作とも最悪時間 $$O(n^3)$$、追加空間 $$O(n^2)$$ です。各列で次の行を消去するときは、それまでの行で得た最大公約数をピボットとして引き継ぎます。

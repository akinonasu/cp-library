---
title: パフィアン
documentation_of: //math/pfaffian.hpp
library_category: math/linear_algebra
---

`pfaffian(a)` は交代行列のパフィアンを要素型 `T` で返します。$$2\times2$$ なら右上の成分、$$4\times4$$ なら $$a_{01}a_{23}-a_{02}a_{13}+a_{03}a_{12}$$ です。パフィアンの二乗は行列式に等しくなります。

```cpp
#include "lib/math/pfaffian.hpp"
#include "lib/math/mint.hpp"
#include <cassert>
#include <vector>

int main() {
	std::vector<std::vector<mint>> a = {
		{0, 1, 2, 3}, {-1, 0, 4, 5},
		{-2, -4, 0, 6}, {-3, -5, -6, 0}
	};
	assert(pfaffian(a) == mint(8));
}
```

`a` は `Matrix<T>` または `std::vector<std::vector<T>>` で表す $$n\times n$$ 行列です。$$n$$ は非負の `int`、添字は 0 始まりで、$$a_{ii}=0$$、$$a_{ij}=-a_{ji}$$ とします。計算には対角より上の成分だけを使い、入力は値渡しです。空行列なら 1、奇数次または特異な行列なら 0 を返します。

`T` には素数 mod の modint など、正確な四則演算と 0 判定ができる体を使います。普通の整数型や合成数 mod の modint は使えません。

2 行 2 列ずつ消去します。要素の演算を定数時間として、時間 $$O(n^3)$$、引数のコピーを含む追加空間 $$O(n^2)$$ です。コピーを除く作業領域は $$O(1)$$ です。

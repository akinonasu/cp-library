---
title: ハフニアン
documentation_of: //math/hafnian.hpp
library_category: math/linear_algebra
---

`hafnian(a)` は対称行列のハフニアンを要素型 `T` で返します。成分を無向辺の重みとみて、完全マッチングごとに辺の重みの積を求め、それらを足した値です。辺の有無を 1 と 0 で表せば、完全マッチングの個数になります。

```cpp
#include "lib/math/hafnian.hpp"
#include <cassert>
#include <vector>

int main() {
	std::vector<std::vector<long long>> a = {
		{0, 1, 2, 3}, {1, 0, 4, 5},
		{2, 4, 0, 6}, {3, 5, 6, 0}
	};
	assert(hafnian(a) == 28);
}
```

`a` は `Matrix<T>` または `std::vector<std::vector<T>>` で表す $$n\times n$$ 対称行列です。$$n$$ は非負の `int` で、行・列の添字は 0 始まりです。対角成分は無視し、入力は変更しません。空行列なら 1、奇数次なら 0 を返します。例では $$1\cdot6+2\cdot5+3\cdot4=28$$ です。

`T` は整数から構築でき、等値比較・加減算・乗算ができる可換環の型です。除算は使いません。整数型では途中の値も型の範囲に収まるようにします。偶数次では $$n2^{n/2}$$ が `std::vector<T>` の最大要素数以下で、作業用のメモリを確保できる必要があります。

固定した頂点対とマッチングの辺が作る交互閉路を数え、[集合冪級数](set_power_series.md) の指数で閉路の組み合わせを集計します。要素の演算を定数時間として、時間 $$O(n^2 2^{n/2})$$、追加空間 $$O(n2^{n/2})$$ です。

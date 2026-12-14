---
title: 第1種 Stirling 数の単項計算
documentation_of: //math/single_stirling_first.hpp
library_category: math/special_numbers
---

`single_stirling_first(int n, int k, bool signed_values = true)` は第1種 Stirling 数を 998244353 で割った余りを `mint` で返します。

$$n,k\ge 0$$ かつ $$d=n-k<2^{22}$$ とします。既定では $$\displaystyle\prod_{i=0}^{n-1}(x-i)$$ の $$x^k$$ の係数を返します。`signed_values = false` では長さ $$n$$ の順列でサイクル数が $$k$$ のものの個数を返します。$$n=k$$ なら 1、$$k>n$$ または $$n>k=0$$ なら 0 です。

```cpp
#include "lib/math/single_stirling_first.hpp"
#include <cassert>

int main() {
	assert(single_stirling_first(4, 3) == -6);
	assert(single_stirling_first(4, 3, false) == 6);
}
```

まとめて求める場合は [stirling_number_first](stirling_number_first.md) を使えます。

一般の場合は積を左右に分けて必要な係数だけを合成し、時間計算量 $$O(n\log n)$$、追加空間 $$O(n)$$ です。$$d\le n/8$$ または $$n\ge 2^{22}$$ では $$d$$ 次までの形式的冪級数を使い、$$O(d\log d+\log k)$$ 時間、$$O(d)$$ 追加空間です。$$d\le 1$$ または $$k=0$$ では定数時間・定数空間です。 NTT の表と作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

---
title: 第1種 Stirling 数の列挙（固定 N・固定 K）
documentation_of: //math/stirling_number_first.hpp
library_category: math/special_numbers
---

符号付き第1種 Stirling 数 $$s(i,j)$$ は下降階乗 $$\displaystyle\prod_{t=0}^{i-1}(x-t)$$ の $$x^j$$ の係数です。`signed_values` を `false` にすると、符号なしの値 $$(-1)^{i-j}s(i,j)$$（サイクル数が $$j$$ の長さ $$i$$ の順列の個数）を返します。

- `stirling_number_first(int n, bool signed_values = true)` は $$0\le j\le n$$ に対して添字 $$j$$ に $$s(n,j)$$ を格納します。
- `stirling_number_first_fixed_k(int n, int k, bool signed_values = true)` は $$0\le i\le n$$ に対して添字 $$i$$ に $$s(i,k)$$ を格納します。$$k\ge 0$$ とし、$$i<k$$ の要素は 0 です。$$k>n$$ では全要素が 0 です。

いずれも長さ $$n+1$$ の `std::vector<mint>` を返し、$$s(0,0)=1$$ とします。

法は 998244353 です。上限 $$n$$ は 0 以上 $$2^{22}$$ 未満とします。

1 項だけ求める場合は [single_stirling_first](single_stirling_first.md) も使えます。

```cpp
#include "lib/math/stirling_number_first.hpp"
#include <cassert>

int main() {
	auto row = stirling_number_first(4);
	auto col = stirling_number_first_fixed_k(6, 3);
	assert(row[3] == col[4] && row[3] == -6);
	assert(stirling_number_first(4, false)[3] == 6);
}
```

両関数とも時間計算量は $$O(n\log n)$$、返り値を含む使用空間は $$O(n)$$ です。 [FPS](fps.md) の NTT 表・作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

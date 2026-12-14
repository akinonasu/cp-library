---
title: 第2種 Stirling 数の列挙（固定 N・固定 K）
documentation_of: //math/stirling_number_second.hpp
library_category: math/special_numbers
---

第2種 Stirling 数 $$S(i,j)$$ は相異なる $$i$$ 個の要素を、空でない $$j$$ 個の部分集合に分割する方法の個数です。部分集合どうしの順序を区別しません。

- `stirling_number_second(int n)` は $$0\le j\le n$$ に対して添字 $$j$$ に $$S(n,j)$$ を格納します。
- `stirling_number_second_fixed_k(int n, int k)` は $$0\le i\le n$$ に対して添字 $$i$$ に $$S(i,k)$$ を格納します。$$k\ge 0$$ とし、$$i<k$$ の要素は 0 です。$$k>n$$ では全要素が 0 です。

いずれも長さ $$n+1$$ の `std::vector<mint>` を返し、$$S(0,0)=1$$ とします。

法は 998244353 です。上限 $$n$$ は 0 以上 $$2^{22}$$ 未満とします。

1 項だけ求める場合は [single_stirling_second](single_stirling_second.md) も使えます。

```cpp
#include "lib/math/stirling_number_second.hpp"
#include <cassert>

int main() {
	auto row = stirling_number_second(4);
	auto col = stirling_number_second_fixed_k(6, 3);
	assert(row[3] == col[4] && row[3] == 6);
}
```

両関数とも時間計算量は $$O(n\log n)$$、返り値を含む使用空間は $$O(n)$$ です。 [FPS](fps.md) の NTT 表・作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

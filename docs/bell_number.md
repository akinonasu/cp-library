---
title: Bell 数の列挙
documentation_of: //math/bell_number.hpp
library_category: math/special_numbers
---

`bell_number(int n)` は $$0\le i\le n$$ の各値を添字 $$i$$ に格納した長さ $$n+1$$ の `std::vector<mint>` を返します。相異なる $$i$$ 個の要素を空でない部分集合に分割する方法を数えます。部分集合どうしの順序は区別しません。空集合の分割は 1 通りです。

法は 998244353 です。上限 $$n$$ は 0 以上 $$2^{22}$$ 未満とします。

1 項だけ求める場合は [single_bell](single_bell.md) も使えます。

```cpp
#include "lib/math/bell_number.hpp"
#include <cassert>

int main() {
	auto a = bell_number(5);
	assert(a[0] == 1 && a[5] == 52);
}
```

時間計算量は $$O(n\log n)$$、返り値を含む使用空間は $$O(n)$$ です。 [FPS](fps.md) の NTT 表・作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

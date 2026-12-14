---
title: 分割数の列挙
documentation_of: //math/partition_number.hpp
library_category: math/special_numbers
---

`partition_number(int n)` は $$0\le i\le n$$ の各値を添字 $$i$$ に格納した長さ $$n+1$$ の `std::vector<mint>` を返します。正整数の和で $$i$$ を表す方法を順序を区別せずに数えます。同じ整数を何回でも使えます。空の和は 1 通りです。

法は 998244353 です。上限 $$n$$ は 0 以上 $$2^{22}$$ 未満とします。

1 項だけ求める場合は [single_partition](single_partition.md) も使えます。

```cpp
#include "lib/math/partition_number.hpp"
#include <cassert>

int main() {
	auto a = partition_number(5);
	assert(a[0] == 1 && a[5] == 7);
}
```

時間計算量は $$O(n\log n)$$、返り値を含む使用空間は $$O(n)$$ です。 [FPS](fps.md) の NTT 表・作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

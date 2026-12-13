---
title: 1 の個数を指定した均等な 0-1 行列の構築
documentation_of: //construction/binary_matrix_with_k_ones.hpp
library_category: construction
---

`binary_matrix_with_k_ones(int h, int w, long long k)` の返り値は `std::optional<std::vector<std::vector<int>>>` です。

行数 $$h$$、列数 $$w$$、1 の総数 $$k$$ を指定します。各行の和の最大値と最小値の差、各列の和の最大値と最小値の差がそれぞれ 1 以下の 0-1 行列を返します。添字は 0 始まりです。$$h,w\ge 0$$ かつ $$0\le k\le hw$$ が必要十分で、それ以外では `std::nullopt` を返します。行数 0 なら空、列数 0 なら各行が空です。

```cpp
#include "lib/construction/binary_matrix_with_k_ones.hpp"
#include <cassert>

int main() {
	const auto result = binary_matrix_with_k_ones(3, 5, 7);
	assert(result && result->size() == 3 && result->front().size() == 5);
}
```

時間計算量と返り値を含む使用空間は $$O(hw)$$、追加空間は $$O(1)$$ です。列数 0 では時間・使用空間ともに $$O(h)$$ です。

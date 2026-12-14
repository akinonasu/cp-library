---
title: 部分和ごとの作り方の個数
documentation_of: //math/subset_sum_count.hpp
library_category: math/combinatorics
---

`subset_sum_count(const std::vector<int>& a, int limit)` は長さ $$n$$ の非負整数列と上限 $$S=\text{limit}$$ を受け取ります。和が $$s$$ になる添字の部分集合の個数を $$0\le s\le S$$ について添字 $$s$$ に格納し、長さ $$S+1$$ の `std::vector<mint>` を返します。

各添字は高々 1 回使えます。同じ値でも添字が違えば区別し、空集合も数えます。0 が $$z$$ 個なら和 0 の作り方は $$2^z$$ 通りです。空入力では和 0 が 1 通りで他は 0 通りです。

法は 998244353 です。上限 $$S$$ は 0 以上 $$2^{22}$$ 未満とします。

1 項だけ求める場合は [single_subset_sum_count](single_subset_sum_count.md) も使えます。

```cpp
#include "lib/math/subset_sum_count.hpp"
#include <cassert>

int main() {
	auto a = subset_sum_count({0, 1, 1, 3}, 4);
	assert(a[0] == 2 && a[1] == 4 && a[4] == 4);
}
```

時間計算量は $$O(n+S\log S)$$、返り値を含む使用空間は $$O(S)$$ です。 [FPS](fps.md) の NTT 表・作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

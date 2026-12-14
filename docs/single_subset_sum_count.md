---
title: 指定した部分和の作り方の個数
documentation_of: //math/single_subset_sum_count.hpp
library_category: math/combinatorics
---

`single_subset_sum_count(const std::vector<int>& a, long long target)` は、和が `target` となる添字の部分集合の個数を 998244353 で割った余りを `mint` で返します。

長さ $$n$$ の非負整数列を渡します。各添字は高々 1 回使い、重複値は区別します。空集合も数え、空入力では和 0 だけが 1 通りです。総和 $$A$$ は `long long` に収まるものとします。

目標値 $$t$$ が $$0\le t\le A$$ の範囲外なら 0 です。補集合を使って $$s=\min(t,A-t)$$ とし、$$s=0$$ なら 0 の要素の選び方を返します。$$s$$ 以下の正の要素がない場合や、それらの最大公約数 $$g$$ で $$s$$ が割り切れない場合は 0 です。残る場合は $$u=s/g<2^{22}$$ が必要です。

```cpp
#include "lib/math/single_subset_sum_count.hpp"
#include <cassert>

int main() {
	std::vector<int> a{0, 4, 4, 8};
	assert(single_subset_sum_count(a, 12) == 4);
	assert(single_subset_sum_count(a, 3) == 0);
}
```

まとめて求める場合は [subset_sum_count](subset_sum_count.md) を使えます。

固定幅整数の最大公約数を定数時間として、時間計算量は $$O(n+u\log u)$$、追加空間は $$O(n+u)$$ です。最大公約数が 1 なら追加空間は $$O(u)$$ です。部分和の列挙が不要な場合は $$O(n)$$ 時間、$$O(1)$$ 追加空間です。 NTT の表と作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

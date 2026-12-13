---
title: 転倒数を指定した順列の構築
documentation_of: //construction/permutation_with_k_inversions.hpp
library_category: construction
---

`permutation_with_k_inversions(int n, long long k)` の返り値は `std::optional<std::vector<int>>` です。

整数 $$n$$ に対し、$$0$$ 以上 $$n$$ 未満の値を 1 回ずつ使う長さ $$n$$ の順列を返します。転倒数（$$i<j$$ かつ $$p_i>p_j$$ となる組の個数）を $$k$$ にします。$$n\ge 0$$ かつ $$0\le k\le n(n-1)/2$$ でなければ `std::nullopt` です。$$n=k=0$$ では空列です。

```cpp
#include "lib/construction/permutation_with_k_inversions.hpp"
#include <cassert>

int main() {
	const auto result = permutation_with_k_inversions(5, 7);
	assert(result && result->size() == 5);
}
```

時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、返り値を除く追加空間は $$O(1)$$ です。

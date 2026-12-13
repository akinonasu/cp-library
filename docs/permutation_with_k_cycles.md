---
title: サイクル数を指定した順列の構築
documentation_of: //construction/permutation_with_k_cycles.hpp
library_category: construction
---

`permutation_with_k_cycles(int n, int k)` の返り値は `std::optional<std::vector<int>>` です。

整数 $$n$$ に対し、$$0$$ 以上 $$n$$ 未満の値を 1 回ずつ使う長さ $$n$$ の順列を返します。写像 $$i\mapsto p_i$$ のサイクル数を、固定点を含めて $$k$$ にします。$$1\le k\le n$$ では長さ $$n-k+1$$ のサイクルと $$k-1$$ 個の固定点を作ります。$$n=k=0$$ では空列、他の場合は `std::nullopt` です。

```cpp
#include "lib/construction/permutation_with_k_cycles.hpp"
#include <cassert>

int main() {
	const auto result = permutation_with_k_cycles(6, 3);
	assert(result && result->size() == 6);
}
```

時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、返り値を除く追加空間は $$O(1)$$ です。

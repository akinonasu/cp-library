---
title: ゴロム定規の構築
documentation_of: //construction/golomb_ruler.hpp
library_category: construction
---

`golomb_ruler(int n)` の返り値は `std::optional<std::vector<unsigned long long>>` です。

長さ $$n$$ を指定し、0 から始まる狭義単調増加列を返します。添字 $$0\le i<j<n$$ の組について距離 $$a_j-a_i$$ がすべて異なります。[Sidon 数列](sidon_sequence.md)を使います。定規の長さの最小性は保証しません。長さ 0 は空列、負の長さは `std::nullopt` です。$$n$$ 以上の最小の奇素数を $$p$$ とすると、$$a_i=2pi+(i^2\bmod p)$$ です。

```cpp
#include "lib/construction/golomb_ruler.hpp"
#include <cassert>

int main() {
	const auto result = golomb_ruler(8);
	assert(result && result->size() == 8 && result->front() == 0);
}
```

固定幅整数の素数判定を定数時間として、時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、追加空間は $$O(1)$$ です。

---
title: 完全順列の構築
documentation_of: //construction/derangement.hpp
library_category: construction
---

`derangement(int n)` の返り値は `std::optional<std::vector<int>>` です。

整数 $$n$$ に対し、$$0$$ 以上 $$n$$ 未満の値を 1 回ずつ使う長さ $$n$$ の順列を返します。全添字で $$p_i\ne i$$ を満たします。長さ 0 では空列、負の長さまたは長さ 1 では `std::nullopt` を返します。

```cpp
#include "lib/construction/derangement.hpp"
#include <cassert>

int main() {
	const auto result = derangement(4);
	assert(result && result->size() == 4);
}
```

時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、返り値を除く追加空間は $$O(1)$$ です。

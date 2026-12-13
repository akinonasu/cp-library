---
title: Steiner Triple System の構築
documentation_of: //construction/steiner_triple_system.hpp
library_category: construction
---

`steiner_triple_system(int n)` の返り値は `std::optional<std::vector<std::array<int, 3>>>` です。

点数 $$n$$ を指定すると、0 以上 $$n$$ 未満の相異なる 3 点の組を返します。異なる任意の 2 点はちょうど 1 組に含まれ、組の個数は $$n(n-1)/6$$ です。$$n>0$$ かつ $$n\bmod 6$$ が 1 または 3 の場合に対応し、他は `std::nullopt` です。1 点では空の列です。

```cpp
#include "lib/construction/steiner_triple_system.hpp"
#include <cassert>

int main() {
	const auto result = steiner_triple_system(7);
	assert(result && result->size() == 7);
}
```

時間計算量と返り値を含む使用空間は $$O(n^2)$$ です。

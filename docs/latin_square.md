---
title: ラテン方陣の構築
documentation_of: //construction/latin_square.hpp
library_category: construction
---

`latin_square(int n)` の返り値は `std::optional<std::vector<std::vector<int>>>` です。

次数 $$n$$ のラテン方陣を返します。$$0\le i,j<n$$ に対し成分は $$(i+j)\bmod n$$ で、各行と各列が 0 以上 $$n$$ 未満の順列です。次数 0 なら空の行列、負なら `std::nullopt` を返します。

```cpp
#include "lib/construction/latin_square.hpp"
#include <cassert>

int main() {
	const auto result = latin_square(5);
	assert(result && (*result)[2][4] == 1);
}
```

時間計算量と返り値を含む使用空間は $$O(n^2)$$ です。

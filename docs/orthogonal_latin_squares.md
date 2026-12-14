---
title: 直交ラテン方陣の構築
documentation_of: //construction/orthogonal_latin_squares.hpp
library_category: construction
---

`orthogonal_latin_squares(int n)` の返り値は `std::optional<std::pair<std::vector<std::vector<int>>, std::vector<std::vector<int>>>>` です。

次数 $$n$$ のラテン方陣の組 $$(A,B)$$ を返します。各行・各列は 0 以上 $$n$$ 未満の順列で、$$0\le i,j<n$$ に対する $$(A_{ij},B_{ij})$$ はすべて異なります。奇数次数と 4 の倍数に対応し、次数 0 では空の行列の組を返します。負の次数と $$n\equiv 2\pmod 4$$ では `std::nullopt` を返します。例えば次数 10 は解が存在してもこの構築法の対象外です。

```cpp
#include "lib/construction/orthogonal_latin_squares.hpp"
#include <cassert>

int main() {
	const auto result = orthogonal_latin_squares(12);
	assert(result && result->first.size() == 12 && result->second.size() == 12);
}
```

時間計算量と返り値を含む使用空間は $$O(n^2)$$ です。

---
title: Gale–Ryser の定理による行和・列和を指定した 0-1 行列の構築
documentation_of: //construction/gale_ryser.hpp
library_category: construction
---

`gale_ryser(const std::vector<int> &rows, const std::vector<int> &cols)` の返り値は `std::optional<std::vector<std::vector<int>>>` です。

長さ $$h$$ の行和 `rows` と長さ $$w$$ の列和 `cols` をこの順で渡します。返す $$h\times w$$ の 0-1 行列の第 $$i$$ 行の和は `rows[i]`、第 $$j$$ 列の和は `cols[j]` です。添字は 0 始まりで、入力の順番を保ちます。負の和を含む場合など実現できなければ `std::nullopt` を返します。一方が空なら他方の和がすべて 0 のときだけ構築できます。

```cpp
#include "lib/construction/gale_ryser.hpp"
#include <cassert>

int main() {
	const auto result = gale_ryser({2, 1}, {1, 1, 1});
	assert(result && result->size() == 2 && result->front().size() == 3);
}
```

時間計算量と返り値を含む使用空間は $$O(hw)$$、追加空間は $$O(h+w)$$ です。片方の次元が 0 のときは時間・使用空間ともに $$O(h+w)$$ です。列を残りの和で降順に並べます。各行の更新前に残りの和が等しかった列のうち、更新する列としない列が混在する区間だけを並べ替えます。

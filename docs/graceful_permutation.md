---
title: Graceful Permutation の構築
documentation_of: //construction/graceful_permutation.hpp
library_category: construction
---

`graceful_permutation(int n)` の返り値は `std::optional<std::vector<int>>` です。

整数 $$n$$ に対し、$$0$$ 以上 $$n$$ 未満の値を 1 回ずつ使う長さ $$n$$ の順列を返します。隣り合う要素の差の絶対値が 1 から $$n-1$$ まで一度ずつ現れます。長さ 0 なら空列、負なら `std::nullopt` です。

```cpp
#include "lib/construction/graceful_permutation.hpp"
#include <cassert>

int main() {
	const auto result = graceful_permutation(5);
	assert(result && result->size() == 5);
}
```

時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、返り値を除く追加空間は $$O(1)$$ です。

---
title: Sidon 数列の構築
documentation_of: //construction/sidon_sequence.hpp
library_category: construction
---

`sidon_sequence(int n)` の返り値は `std::optional<std::vector<unsigned long long>>` です。

長さ $$n$$ を指定し、0 から始まる狭義単調増加列を返します。添字 $$0\le i\le j<n$$ の組について和 $$a_i+a_j$$ がすべて異なります。同じ要素を 2 回使う和も含みます。長さ 0 は空列、負の長さは `std::nullopt` です。$$n$$ 以上の最小の奇素数を $$p$$ とすると、$$a_i=2pi+(i^2\bmod p)$$ です。

この列はゴロム定規にもなります。$$0\le i<j<n$$ に対する距離 $$a_j-a_i$$ はすべて異なります。定規の長さが最小とは限りません。

```cpp
#include "lib/construction/sidon_sequence.hpp"
#include <cassert>

int main() {
	const auto result = sidon_sequence(8);
	assert(result && result->size() == 8 && result->front() == 0);
}
```

固定幅整数の素数判定を定数時間として、時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、追加空間は $$O(1)$$ です。

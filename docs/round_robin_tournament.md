---
title: 総当たり戦の日程の構築
documentation_of: //construction/round_robin_tournament.hpp
library_category: construction
---

`round_robin_tournament(int n)` の返り値は `std::optional<std::vector<std::vector<std::pair<int, int>>>>` です。

参加者数 $$n$$ を渡し、各ラウンドの対戦を参加者番号の組の列で返します。番号は 0 以上 $$n$$ 未満で、各 2 人がちょうど 1 回対戦します。組の順序は先攻・後攻を表しません。偶数なら $$n-1$$ ラウンド、奇数なら $$n$$ ラウンドで毎回 1 人が休みます。0 人と 1 人では空の日程、負なら `std::nullopt` を返します。

```cpp
#include "lib/construction/round_robin_tournament.hpp"
#include <cassert>

int main() {
	const auto result = round_robin_tournament(5);
	assert(result && result->size() == 5 && result->front().size() == 2);
}
```

時間計算量と返り値を含む使用空間は $$O(n^2)$$ です。

---
title: Havel–Hakimi 法による単純無向グラフの構築
documentation_of: //construction/havel_hakimi.hpp
library_category: construction
---

`havel_hakimi(const std::vector<int> &degree)` の返り値は `std::optional<std::vector<std::pair<int, int>>>` です。

長さ $$n$$ の次数列 `degree` に対し、頂点 $$i$$ の次数が `degree[i]` である単純無向グラフの辺を頂点対で返します。頂点番号は 0 以上 $$n$$ 未満で、各辺を一度だけ含みます。孤立点も指定できます。負の次数、自己ループや多重辺が必要な場合など、実現できない入力では `std::nullopt`、空入力では空の辺列を返します。長さは `int` の範囲内とします。

```cpp
#include "lib/construction/havel_hakimi.hpp"
#include <cassert>

int main() {
	const auto result = havel_hakimi({2, 1, 1, 0});
	assert(result && result->size() == 2);
}
```

有効な次数の総和を $$s$$ とすると、時間計算量と返り値を含む使用空間は $$O(n+s)$$、追加空間は $$O(n)$$ です。最大残余次数が $$d$$ の頂点を処理するとき、次数別のバケットを高い方から最大 $$d$$ 段走査します。範囲外の次数は $$O(n)$$ 時間以内に検出します。

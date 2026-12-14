---
title: 組合せの Universal Cycle の構築
documentation_of: //construction/universal_cycle.hpp
library_category: construction
---

`universal_cycle(int n, int k, std::size_t max_steps = 0)` の返り値は `std::optional<std::vector<int>>` です。

整数 $$n,k$$ が $$1\le k<n$$ を満たすとき、0 以上 $$n$$ 未満の整数からなる長さ $$L=\binom{n}{k}$$ の巡回列を構築します。各位置から末尾をまたいで連続する $$k$$ 項を集合とみなすと、すべての $$k$$ 要素部分集合がちょうど一度現れます。末尾には先頭の繰り返しを付けません。範囲外、または解がない場合は `std::nullopt` を返します。特に $$L$$ が $$n$$ の倍数であることが必要です。

$$k=1,n-1$$ では昇順列を使います。$$k=2$$ と、$$n\ge 8$$ かつ $$k=3$$ の場合は有向グラフのオイラー閉路を使います。長さが `std::vector<int>::max_size()` を超える場合や、オイラー閉路を使う場合に長さが `INT_MAX / 2` を超えると `std::length_error` を送出します。

その他は小規模入力向けのバックトラックです。$$n,k$$ が互いに素なら、まず短い列を平行移動して繰り返す構成を試します。探索の反復回数を第 3 引数 `max_steps` で制限できます。既定値 0 は無制限で、指定した上限を超えると `std::runtime_error` を送出します。

```cpp
#include "lib/construction/universal_cycle.hpp"
#include <cassert>

int main() {
	const auto result = universal_cycle(7, 3);
	assert(result && result->size() == 35);
}
```

直接構築とオイラー閉路による構築は時間計算量・使用空間ともに $$O(L)$$ です。探索の反復回数を $$T$$ とすると、探索時の時間計算量は $$O(L+Tnk(k+\log L))$$、使用空間は $$O(kL)$$ です。$$T$$ は最悪で指数的に増えます。

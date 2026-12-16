---
title: 素数を法とする最小原始根
documentation_of: //math/primitive_root.hpp
library_category: math/number_theory
---

素数 $$p$$ を法として、乗法位数が $$p-1$$ となる最小の正整数を求めます。

```cpp
#include "lib/math/primitive_root.hpp"
#include <cassert>

int main() {
    assert(primitive_root(2) == 1);
    assert(primitive_root(7) == 3);
    assert(primitive_root(998244353) == 3);
}
```

引数と返り値は `std::uint64_t` です。$$2\le p<2^{64}$$ の素数を渡してください。素数判定は行いません。答えを $$g$$ とします。

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `primitive_root(p)` | $$1\le g<p$$ を満たす最小原始根 | 期待 $$O(p^{1/4}\log p+g\log^2 p)$$ | $$O(\log p)$$ |

$$p=2$$ では 1 を返します。奇素数では、$$p-1$$ の各素因数 $$q$$ に対して $$g^{(p-1)/q}\not\equiv 1\pmod p$$ を満たすことが原始根の条件です。

64 bit と 128 bit の整数演算を定数時間として、[素因数分解](factorize.md)に期待 $$O(p^{1/4}\log p)$$ 時間、候補の確認に合計 $$O(g\log^2 p)$$ 時間、追加空間は $$O(\log p)$$ です。事前の初期化は不要です。素因数分解が使う固定表は $$O(1)$$ 空間です。

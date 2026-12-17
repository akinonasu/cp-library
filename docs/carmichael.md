---
title: Carmichael 関数
documentation_of: //math/carmichael.hpp
library_category: math/number_theory
---

$$n$$ と互いに素なすべての整数 $$a$$ について $$a^k\equiv 1\pmod n$$ が成り立つ最小の正整数 $$k$$ を求めます。

```cpp
#include "lib/math/carmichael.hpp"
#include <cassert>

int main() {
    assert(carmichael(1) == 1);
    assert(carmichael(8) == 2);
    assert(carmichael(15) == 4);
}
```

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `carmichael(n)` | Carmichael 関数の値 $$\lambda(n)$$ | 期待 $$O(n^{1/4}\log n)$$ | $$O(\log n)$$ |

引数と返り値は `std::uint64_t` です。$$1\le n<2^{64}$$ が条件で、$$\lambda(1)=1$$ とします。特定の整数について最小の指数を求める場合は[乗法位数](multiplicative_order.md)を使います。

64 bit と 128 bit の整数演算を定数時間として、[素因数分解](factorize.md)を含めて期待 $$O(n^{1/4}\log n)$$ 時間、追加空間は $$O(\log n)$$ です。$$n=1$$ は定数時間・空間です。前計算の呼び出しは不要で、素数の固定表が占める共有空間は $$O(1)$$ です。

---
title: 乗法位数
documentation_of: //math/multiplicative_order.hpp
library_category: math/number_theory
---

$$a^k\equiv 1\pmod m$$ を満たす最小の正整数 $$k$$ を求めます。合成数の法も扱えます。

```cpp
#include "lib/math/multiplicative_order.hpp"
#include <cassert>

int main() {
    assert(multiplicative_order(2, 7) == 3);
    assert(multiplicative_order(3, 8) == 2);
    assert(!multiplicative_order(6, 15));
}
```

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `multiplicative_order(a, m)` | 乗法位数を `std::optional<std::uint64_t>` で返す | 期待 $$O(m^{1/4}\log m)$$ | $$O(\log m)$$ |

引数はともに `std::uint64_t` です。$$1\le m<2^{64}$$ が条件で、$$a\ge m$$ でも使えます。$$\gcd(a,m)\ne 1$$ なら `std::nullopt` を返します。$$m=1$$ では $$a=0$$ も含めて常に 1 を返します。

64 bit と 128 bit の整数演算を定数時間として、[Carmichael 関数](carmichael.md)の計算とその値の[素因数分解](factorize.md)を含めて期待 $$O(m^{1/4}\log m)$$ 時間、追加空間は $$O(\log m)$$ です。$$m=1$$ では定数時間・空間です。前計算の呼び出しは不要で、素数の固定表が占める共有空間は $$O(1)$$ です。

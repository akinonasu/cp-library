---
title: 64 bit 整数の剰余累乗
documentation_of: //components/modular_power64.hpp
library_category: components/math
---

[乗法位数](multiplicative_order.md)と[テトレーション](tetration_mod.md)で使う部品です。偶数の法も扱えます。

```cpp
#include "lib/components/modular_power64.hpp"
#include <cassert>

int main() {
    assert(modular_power_detail::power(3, 4, 10) == 1);
    assert(modular_power_detail::power(0, 0, 1) == 0);
}
```

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `modular_power_detail::power(a, e, m)` | $$a^e$$ を $$m$$ で割った余り | $$O(\log e)$$ | $$O(1)$$ |

引数と返り値はすべて `std::uint64_t` です。法 $$m$$ は正とし、返り値は $$0$$ 以上 $$m$$ 未満です。$$0^0=1$$ とします。法が 1 なら常に 0 を返します。

64 bit と 128 bit の整数演算を定数時間として、時間は $$O(\log e)$$、追加空間は $$O(1)$$ です。$$e=0,1$$ では定数時間です。前計算や共有表はありません。

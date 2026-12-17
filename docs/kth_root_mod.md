---
title: 素数 mod の k 乗根
documentation_of: //math/kth_root_mod.hpp
library_category: math/number_theory
---

素数 $$p$$ を法として $$x^k\equiv a\pmod p$$ を満たす $$0\le x<p$$ を一つ求めます。

```cpp
#include "lib/math/kth_root_mod.hpp"
#include <cassert>

int main() {
    auto x = kth_root_mod(8, 3, 13);
    assert(x && *x * *x * *x % 13 == 8);
    assert(!kth_root_mod(2, 3, 13));
    assert(kth_root_mod(0, 5, 13) == 0);
}
```

引数 `a`、`k`、`prime` はすべて `std::uint64_t` です。法 $$p$$ は `prime` で指定し、$$2\le p<2^{64}$$ の素数を渡してください。素数判定は行いません。$$a\ge p$$ の場合は $$p$$ で割った余りを使います。

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `kth_root_mod(a, k, prime)` | `std::optional<std::uint64_t>`。解がなければ `std::nullopt` | 期待 $$O(p^{1/4}+\log^2 p)$$ | $$O(p^{1/4})$$ |

複数の解がある場合、どの解を返すかは指定できません。$$0^0=1$$ とし、$$k=0$$ では $$a\equiv 1\pmod p$$ なら 1、そうでなければ `std::nullopt` を返します。$$k>0$$ で $$a\equiv 0\pmod p$$ なら解は 0 です。

$$a\not\equiv 0\pmod p$$ のとき、$$g=\gcd(k,p-1)$$、$$d=(p-1)/g$$ とすると、解が存在する条件は $$a^d\equiv 1\pmod p$$ です。$$g$$ と $$d$$ が互いに素なら、逆元と累乗だけで解を求められます。

共通の素因数がある場合は $$\gcd(g,d)\le\sqrt p$$ だけを試し割りで素因数分解します。共通の素因数 $$q$$ ごとに、$$p-1$$ を割り切る $$q$$ の最大の冪を $$q^t$$ とすると、$$t\ge 2$$ です。位数 $$q$$ の群で baby-step giant-step 法を最大 $$t-1$$ 回使います。非剰余の探索を期待定数回、ハッシュ表の操作を期待定数時間として、全体で期待 $$O(p^{1/4}+\log^2 p)$$ 時間、追加空間は $$O(p^{1/4})$$ です。呼び出し間で表は保持しません。

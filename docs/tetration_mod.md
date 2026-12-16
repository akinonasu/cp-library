---
title: テトレーションの剰余
documentation_of: //math/tetration_mod.hpp
library_category: math/number_theory
---

底 $$a$$、高さ $$b$$ のテトレーションを $$T(a,0)=1$$、$$T(a,b+1)=a^{T(a,b)}$$ と定め、$$T(a,b)$$ を $$m$$ で割った余りを求めます。底と法が互いに素でない場合にも使えます。

```cpp
#include "lib/math/tetration_mod.hpp"
#include <cassert>

int main() {
    assert(tetration_mod(2, 3, 10) == 6); // 2^(2^2) = 16
    assert(tetration_mod(2, 4, 100) == 36);
    assert(tetration_mod(0, 2, 7) == 1);
}
```

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `tetration_mod(a, b, m)` | $$T(a,b)\bmod m$$ | 期待 $$O(m^{1/4}\log m)$$ | $$O(\log m)$$ |

引数と返り値はすべて `std::uint64_t` です。法は $$1\le m<2^{64}$$ とし、返り値は $$0$$ 以上 $$m$$ 未満です。$$0^0=1$$ とするため、底が 0 の場合の値は高さが偶数なら 1、奇数なら 0 です。法が 1 なら常に 0 を返します。

指数の計算では法のうち底と互いに素な部分に[Carmichael 関数](carmichael.md)を適用します。法は高々 2 段ごとに半分以下になり、高さが大きくても再帰の深さは $$O(\log m)$$ です。

64 bit と 128 bit の整数演算を定数時間として、素因数分解を含めて合計で期待 $$O(m^{1/4}\log m)$$ 時間、追加空間は $$O(\log m)$$ です。$$m=1$$ では定数時間・空間です。前計算の呼び出しは不要で、素数の固定表が占める共有空間は $$O(1)$$ です。

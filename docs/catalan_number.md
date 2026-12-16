---
title: Catalan 数と Fuss–Catalan 数
documentation_of: //math/catalan_number.hpp
library_category: math/special_numbers
---

通常の Catalan 数の列、または一般化した Fuss–Catalan 数の指定した項を求めます。

```cpp
#include "lib/math/catalan_number.hpp"
#include <cassert>

int main() {
    assert(catalan_number(4) == mint(14));
    assert(catalan_number(3, 3) == mint(12));
    auto c = catalan_numbers(5);
    assert(c[0] == mint(1) && c[5] == mint(42));
}
```

引数 `n` と `k` は `int` で、$$n\ge 0$$、$$k\ge 1$$ とします。

- `catalan_number<Mint = mint>(n, k = 2)` は $$\displaystyle\frac{1}{(k-1)n+1}\binom{kn}{n}$$ を `Mint` で返します。$$k=2$$ が通常の Catalan 数です。$$n\le 1$$ または $$k=1$$ なら 1 です。
- `catalan_numbers<Mint = mint>(n)` は通常の Catalan 数を第 0 項から第 $$n$$ 項まで順に収めた長さ $$n+1$$ の `std::vector<Mint>` を返します。$$n=0$$ の場合も第 0 項の 1 を含みます。

`Mint` は整数から構築でき、乗算・乗算代入・除算に対応する体の型とします。単独の項では $$n!$$、列では $$(n+1)!$$ が可逆である必要があります。単独の項では分子から $$(k-1)n+1$$ をあらかじめ除くため、この値自体の逆元は不要です。

| 操作 | 時間計算量 | 返り値を除く追加空間 |
| --- | --- | --- |
| `catalan_number(n, k)` | $$O(n)$$ | $$O(1)$$ |
| `catalan_numbers(n)` | $$O(n)$$ | $$O(1)$$ |

列の構築では返り値の領域に分子の累積積を格納し、一度の除算から逆向きに階乗の逆元を求めます。`Mint` の演算は定数時間とし、共有表は保持しません。

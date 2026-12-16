---
title: 二平方和の列挙
documentation_of: //math/two_square_sum.hpp
library_category: math/number_theory
---

```cpp
#include "lib/math/two_square_sum.hpp"
#include <algorithm>
#include <cassert>

int main() {
    auto pairs = two_square_sum(25);
    std::sort(pairs.begin(), pairs.end());
    // (0,5), (3,4), (4,3), (5,0)
    assert(pairs.size() == 4 && pairs[1].first == 3 && pairs[1].second == 4);
    assert(two_square_sum(3).empty());
}
```

非負整数 $$n$$ に対して、$$x^2+y^2=n$$ を満たす非負整数の順序対の個数を $$L$$ とします。

| 関数 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `two_square_sum(n)` | すべての順序対 $$(x,y)$$ を重複なく列挙 | 期待 $$O(n^{1/4}\log n+L)$$ |

引数は `std::uint64_t` で、$$0\le n<2^{64}$$ の全範囲を扱えます。返り値は `std::vector<std::pair<std::uint64_t, std::uint64_t>>` です。$$x\ne y$$ のときは $$(x,y)$$ と $$(y,x)$$ を両方含みます。列挙順は保証しません。解がなければ空配列、$$n=0$$ なら $$(0,0)$$ の 1 組だけを返します。

正の整数 $$n$$ の素因数分解で、4 で割って 3 余る素数の指数が 1 つでも奇数なら解はありません。それ以外では、4 で割って 1 余る各素因数の指数に 1 を足してすべて掛け合わせ、さらに $$n$$ が平方数なら 1 を加えた値が $$L$$ です。該当する素因数がない場合の積は 1 です。

事前の初期化は不要です。内部で使う [素数 mod の平方根](mod_sqrt.md) などが保持する補助表は 64 bit 入力に対して $$O(1)$$ 空間です。64 bit 整数と 128 bit 整数の演算を定数時間として、[素因数分解](factorize.md) を含めて期待 $$O(n^{1/4}\log n+L)$$ 時間、返り値を含めて $$O(\log n+L)$$ 空間です。$$n=0,1$$ では $$O(1)$$ 時間・空間です。

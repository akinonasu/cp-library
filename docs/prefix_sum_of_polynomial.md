---
title: 多項式の不定和
documentation_of: //fps/prefix_sum_of_polynomial.hpp
library_category: fps
---

多項式 $$f$$ に対して $$g(0)=0$$ かつ $$g(x+1)-g(x)=f(x)$$ を満たす多項式を求めます。非負整数 $$x$$ では $$\displaystyle g(x)=\sum_{i=0}^{x-1} f(i)$$ です。

```cpp
#include "lib/fps/prefix_sum_of_polynomial.hpp"
#include <cassert>

int main() {
    fps f = {1, 2};
    fps g = prefix_sum_of_polynomial(f);
    assert(g == fps({0, 0, 1}));
    assert(g.eval(5) == mint(25));
}
```

`prefix_sum_of_polynomial(f)` の引数は `const std::vector<T>&` です。`fps` も渡せます。長さを $$0\le n\le 2^{22}$$ として、添字 $$0\le i<n$$ に $$x^i$$ の係数を入れます。返り値は長さ $$n+1$$ の `FormalPowerSeries<T>` で、定数項から昇べき順に係数を並べます。末尾の 0 は取り除きません。空入力では 0 だけを含む長さ 1 の列を返します。

`T` は法 998244353 の `mint` または同じ法の `FormalPowerSeries` に対応した静的 modint です。`val()` で標準剰余を取り出し、`T::raw(x)` で標準剰余から構築できるものとします。

| 操作 | 時間計算量 | 追加空間 |
| --- | --- | --- |
| `prefix_sum_of_polynomial(f)` | $$O(n\log n)$$ | $$O(n)$$ |

各係数にその次数の階乗を掛け、降べき順にすると、差分の計算は形式的冪級数 $$\displaystyle\frac{\exp(t)-1}{t}$$ との積で表せます。そこで逆にこの級数で割り、定数項を補ってから昇べき順に戻し、階乗の逆元を掛けます。階乗表は呼び出しごとに作ります。NTT の共有表は過去最大の変換長を $$L$$ として $$O(L)$$ 空間を使います。

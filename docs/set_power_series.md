---
title: "集合冪級数"
documentation_of: //fps/set_power_series.hpp
library_category: fps
---

変数の個数を $$n$$ とします。集合冪級数を長さ $$2^n$$ の `std::vector<T>` で表し、集合 $$S$$ を表す bitmask の位置に $$\displaystyle\prod_{i\in S}x_i$$ の係数を置きます。各変数について $$x_i^2=0$$ とするので、積は [Subset 畳み込み](subset_convolution.md) になります。

```cpp
#include "lib/fps/set_power_series.hpp"
#include <cassert>
#include <vector>

int main() {
    using V = std::vector<long long>;
    V s{0, 2, 3, 4}, f{1, 2, 3}, w{1, 1, 1, 1};
    auto e = sps_exp(s);
    assert(e == V({1, 2, 3, 10}));
    assert(sps_log(e) == s);
    assert(sps_compose(f, s) == V({1, 4, 6, 44}));
    assert(sps_power_projection(s, w) == V({1, 9, 12, 0}));
}
```

例の `s` は $$2x_0+3x_1+4x_0x_1$$ です。二乗は $$12x_0x_1$$ で、三乗以降は 0 です。`w` を全て 1 にすると、各冪の係数の総和が得られます。

全ての操作は入力を変更せず、`std::vector<T>` を返します。`s` と `w` は長さ $$2^n$$ とし、空列は渡せません。添字 0 は定数項で、$$n=0$$ なら定数項だけの長さ 1 の列を使います。`T` は整数から構築でき、等値比較・加減算・乗算のできる可換環の型を使います。除算は不要です。整数型では中間結果を含めてオーバーフローしないようにします。

合成では `f` の長さ、Power Projection では返す要素数を $$m$$ とします。$$(s^k)_S$$ は $$s^k$$ の添字 $$S$$ の係数です。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `sps_exp(s)` | `s[0] == 0` のとき $$\exp(s)$$ を返す | $$O(n^2 2^n)$$ |
| `sps_log(s)` | `s[0] == 1` のとき $$\log(s)$$ を返す | $$O(n^2 2^n)$$ |
| `sps_compose(f,s)` | $$\displaystyle f(s)=\sum_{k=0}^{m-1}f_k s^k$$ を返す | $$O(n^2 2^n+nm)$$ |
| `sps_power_projection(s,w,deg = -1)` | $$\displaystyle\sum_S w_S(s^k)_S$$ を $$0\le k<m$$ の順に返す | $$O(n^2 2^n+nm)$$ |

指数・対数・合成の返り値は長さ $$2^n$$ です。$$\exp(s)$$ の添字 $$S$$ の係数は、$$S$$ の各集合分割について、各ブロック $$B$$ の係数 $$s_B$$ を掛け合わせた値の総和です。空集合では 1 です。$$\log$$ はこの操作の逆で、定数項は 0 になります。

合成と Power Projection では `s[0]` は任意で、$$s^0=1$$ とします。`f` は通常の多項式の係数を定数項から順に渡し、空列なら零多項式とします。`deg` は非負の `int` または -1 で、-1 なら `w.size()` 個、0 なら空列を返します。

係数の演算を定数時間として、指数と対数の時間は $$O(n^2 2^n)$$、合成と Power Projection の時間は $$O(n^2 2^n+nm)$$ です。返り値を含む追加空間は Power Projection で $$O(n2^n+m)$$、他の操作で $$O(n2^n)$$ です。$$n=0$$ では指数と対数は定数時間、合成と Power Projection は時間 $$O(m)$$ で、返り値以外の追加空間はいずれも定数です。

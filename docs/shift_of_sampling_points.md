---
title: 多項式の標本点シフト
documentation_of: //fps/shift_of_sampling_points.hpp
library_category: fps
---

次数が $$n$$ 未満の多項式 $$f$$ について、$$0,1,\ldots,n-1$$ での値から、別の連続する点での値を求めます。

```cpp
#include "lib/fps/shift_of_sampling_points.hpp"
#include <cassert>

int main() {
    fps y = {1, 2, 5};
    assert(shift_of_sampling_points(y, 3, 4) == fps({10, 17, 26, 37}));
    assert(shift_of_sampling_points(y, -1) == fps({2, 1, 2}));
}
```

`shift_of_sampling_points(values, c, m = -1)` の `values` は `const std::vector<T>&` で、長さを $$n$$ とします。`values[i]` は $$f(i)$$ です。開始点 `c` は `T`、点数 `m` は `int` です。`m` を省略するか -1 を指定すると $$m=n$$ です。返り値は長さ $$m$$ の `FormalPowerSeries<T>` で、添字 $$0\le i<m$$ に $$f(c+i)$$ が入ります。値が重複しても、点が法をまたいでも構いません。

`T` は法 998244353 の `mint` または同じ法の `FormalPowerSeries` に対応した静的 modint です。`val()` で標準剰余を取り出し、`T::raw(x)` で標準剰余から構築できるものとします。`fps` も入力できます。

$$0\le n\le 2^{23}$$ とします。$$m=0$$ なら空列を返し、入力も空で構いません。$$m>0$$ なら $$n>0$$ かつ $$n+m-1\le 2^{23}$$ が必要です。

| 操作 | 時間計算量 | 追加空間 |
| --- | --- | --- |
| `shift_of_sampling_points(values, c, m)` | $$O((n+m)\log(n+m))$$ | $$O(n+m)$$ |

入力と重なる点はコピーし、残りを Lagrange 補間で求めます。各区間では、階乗の逆元で重み付けした入力と連続した整数の逆元列の畳み込みの中央部分だけを使います。NTT の共有表は過去最大の変換長を $$L$$ として $$O(L)$$ 空間を使います。階乗表は呼び出しごとに作ります。

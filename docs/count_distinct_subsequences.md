---
title: 異なる部分列の個数
documentation_of: //math/count_distinct_subsequences.hpp
library_category: math/combinatorics
---

長さ $$n$$ の列から、順序を保って 1 個以上の要素を取り出してできる相異なる列の個数を返します。同じ列を作る添字の選び方は区別しません。空入力なら 0 です。

- `count_distinct_subsequences<T = mint>(const std::vector<Value>& a)` は値を座標圧縮します。`Value` はコピー可能で、大小比較と等値比較が整合し、異なる値の個数が `int` に収まる必要があります。
- `count_distinct_subsequences<T = mint>(const std::vector<int>& a, int alphabet_size)` は $$\sigma=\text{alphabet_size}\ge 0$$ として各値が 0 以上 $$\sigma$$ 未満のときに使えます。

返り値は `T` で、既定は 998244353 を法とする `mint` です。0 と 1 からの構築、加減算が必要です。整数型は空列を含む個数も表せる型を使ってください。

```cpp
#include "lib/math/count_distinct_subsequences.hpp"
#include <cassert>

int main() {
	std::vector<int> a{0, 1, 0};
	assert(count_distinct_subsequences(a) == 6);
	assert(count_distinct_subsequences<long long>(a, 2) == 6);
}
```

1 引数版の時間計算量は、`Value` が 64 ビット以下の整数型なら $$O(n)$$、それ以外なら $$O(n\log n)$$ です。追加空間は $$O(n)$$ です。2 引数版は時間計算量 $$O(n+\sigma)$$、追加空間 $$O(\sigma)$$ です。比較・コピー・算術演算は定数時間とします。

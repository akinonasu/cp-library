---
title: 第2種 Stirling 数の単項計算
documentation_of: //math/single_stirling_second.hpp
library_category: math/special_numbers
---

`single_stirling_second(long long n, int k)` は第2種 Stirling 数を 998244353 で割った余りを `mint` で返します。

$$n\ge 0$$、$$0\le k<998244353$$ とします。相異なる $$n$$ 個の要素を空でない $$k$$ 個の部分集合に分割する方法を、部分集合どうしの順序を区別せずに数えます。$$n=k$$ なら 1、$$k>n$$ または $$n>k=0$$ なら 0 です。

```cpp
#include "lib/math/single_stirling_second.hpp"
#include <cassert>

int main() {
	assert(single_stirling_second(5, 2) == 15);
	assert(single_stirling_second(0, 0) == 1);
}
```

まとめて求める場合は [stirling_number_second](stirling_number_second.md) を使えます。

$$k$$ 以下の素数の個数を $$\pi(k)$$ とします。包除公式を使う場合は $$O(k+\pi(k)\log n)$$ 時間、$$O(k)$$ 追加空間で、特に $$k$$ が $$n$$ に比例するときは $$O(n)$$ 時間です。$$d=n-k$$ が $$2\le d\le k/16$$ かつ $$d<2^{22}$$ の場合は、形式的冪級数により $$O(d\log d+\log k)$$ 時間、$$O(d)$$ 追加空間です。$$d\le 1$$ または $$k\le 1$$ では定数時間・定数空間です。 NTT の表と作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

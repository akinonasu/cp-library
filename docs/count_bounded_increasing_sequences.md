---
title: 各項に上下限がある広義単調増加列の個数
documentation_of: //math/count_bounded_increasing_sequences.hpp
library_category: math/combinatorics
---

`count_bounded_increasing_sequences(std::vector<int> lower, std::vector<int> upper)` は、各項が指定した半開区間に入る広義単調増加の整数列の個数を、998244353 で割った余りとして `mint` で返します。

長さを $$n$$ とすると、数えるのは $$x_0\le x_1\le\cdots\le x_{n-1}$$ かつ全ての $$0\le i<n$$ で $$\mathrm{lower}_i\le x_i<\mathrm{upper}_i$$ を満たす列です。上下限には負の値を使え、整列も不要です。等しい値が連続する列も数えます。

```cpp
#include "lib/math/count_bounded_increasing_sequences.hpp"
#include <cassert>

int main() {
	assert(count_bounded_increasing_sequences({0, 1}, {3, 3}) == 5);
	assert(count_bounded_increasing_sequences({3, 0}, {4, 3}) == 0);
	assert(count_bounded_increasing_sequences({}, {}) == 1);
}
```

上下限の長さが異なるときは `std::invalid_argument` を送出します。両方が空なら 1、条件を満たす列がなければ 0 を返します。それ以外では $$w=\mathrm{upper}_{n-1}-\mathrm{lower}_0$$ として、格子路の長さ $$L=n+w-1$$ が $$2^{23}$$ 以下である必要があります。超過すると `std::length_error` を送出します。

時間計算量は $$O(L\log^2 L)$$、追加空間は $$O(L)$$ です。NTT の表はこれまでに使った最大変換長を $$D$$ として $$O(D)$$ 空間を保持します。空入力は定数時間・定数空間、条件を満たす列がない場合は $$O(n)$$ 時間・空間です。

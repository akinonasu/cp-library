---
title: Bernoulli 数の列挙
documentation_of: //math/bernoulli_number.hpp
library_category: math/special_numbers
---

`bernoulli_number(int n)` は $$0\le i\le n$$ の各値を添字 $$i$$ に格納した長さ $$n+1$$ の `std::vector<mint>` を返します。Bernoulli 数の指数型母関数は $$x/(e^x-1)$$ で、$$B_0=1$$、$$B_1=-1/2$$ の規約です。

法は 998244353 です。上限 $$n$$ は 0 以上 $$2^{22}$$ 未満とします。

第 $$n$$ 項だけが必要な場合は [single_bernoulli](single_bernoulli.md) を使うと線形時間で求められます。

```cpp
#include "lib/math/bernoulli_number.hpp"
#include <cassert>

int main() {
	auto a = bernoulli_number(5);
	assert(a[0] == 1 && 2 * a[1] == -1 && 30 * a[4] == -1);
}
```

時間計算量は $$O(n\log n)$$、返り値を含む使用空間は $$O(n)$$ です。 [FPS](fps.md) の NTT 表・作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。

---
title: 小さな素数を法とする第1種・第2種 Stirling 数
documentation_of: //math/stirling_number_small_prime.hpp
library_category: math/special_numbers
---

`StirlingNumberSmallPrime(int prime)` は小さな素数 $$p=\mathrm{prime}$$ を固定し、大きな $$n,k$$ に対する Stirling 数を求める表を作ります。$$2\le p\le 65535$$ とします。この範囲外では `std::invalid_argument` を送出します。素数判定は行いません。

```cpp
#include "lib/math/stirling_number_small_prime.hpp"
#include <cassert>

int main() {
	StirlingNumberSmallPrime s(7);
	assert(s.first(4, 3) == 1);
	assert(s.first(4, 3, false) == 6);
	assert(s.second(4, 2) == 0);
	assert(s.second(1000000000000000000LL, 1) == 1);
}
```

- `mod() const` は $$p$$ を `int` で返します。
- `first(std::int64_t n, std::int64_t k, bool signed_values = true) const` は第1種 Stirling 数を求めます。既定では $$\displaystyle\prod_{i=0}^{n-1}(x-i)$$ の $$x^k$$ の係数です。`signed_values = false` なら、長さ $$n$$ の順列でサイクル数が $$k$$ のものの個数です。
- `second(std::int64_t n, std::int64_t k) const` は第2種 Stirling 数を求めます。相異なる $$n$$ 個の要素を、空でない $$k$$ 個の集合に分ける方法の数です。集合間の順序は区別しません。

`first` と `second` はいずれも $$p$$ で割った余りを $$[0,p)$$ の `int` で返します。$$n<0$$、$$k<0$$、$$k>n$$ または $$n>k=0$$ なら 0、$$n=k\ge 0$$ なら 1 です。

構築は $$O(p^2)$$ 時間、保持空間は各オブジェクトにつき $$O(p^2)$$ です。第1種と第2種で共通の三角表が $$\displaystyle\frac{p(p+1)}2$$ 個の `std::uint16_t` を使い、別に二項係数の表が $$O(p)$$ 空間を使います。`mod` は $$O(1)$$ 時間、`first` と `second` は $$n<p$$ なら $$O(1)$$ 時間、それ以外は $$O(\log_p n)$$ 時間です。問い合わせの追加空間は $$O(1)$$ です。

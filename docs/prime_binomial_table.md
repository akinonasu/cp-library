---
title: 素数を法とする二項係数の前計算
documentation_of: //components/prime_binomial_table.hpp
library_category: components/math
---

`prime_binomial_detail::Table(std::uint32_t prime, std::uint64_t max_n)` は素数 $$p=\mathrm{prime}$$ と上限 $$N=\mathrm{max\_n}$$ を受け取り、$$L=\min(N,p-1)$$ までの階乗と逆階乗を保持します。

`comb(std::uint64_t n, std::uint64_t k) const` は $$\displaystyle\binom{n}{k}\bmod p$$ を $$[0,p)$$ の `std::uint32_t` で返します。$$L<p-1$$ のときは $$n\le L$$ とします。$$L=p-1$$ なら $$n$$ の全範囲を扱えます。$$k>n$$ なら 0、$$k=0$$ または $$k=n$$ なら 1 です。

```cpp
#include "lib/components/prime_binomial_table.hpp"
#include <cassert>

int main() {
	prime_binomial_detail::Table choose(5, 4);
	assert(choose.comb(12, 5) == 2);
	assert(choose.comb(0, 0) == 1);
}
```

構築は $$O(L+\log p)$$ 時間、保持空間は $$O(L)$$ です。各オブジェクトが独立した表を持ちます。`comb` は $$n<p$$ または $$p=2$$ なら $$O(1)$$ 時間、それ以外は Lucas の定理を使って $$O(\log_p n)$$ 時間です。問い合わせの追加空間は $$O(1)$$ です。

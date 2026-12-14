---
title: 指数関数と多項式の積の総和
documentation_of: //math/sum_of_exponential_times_polynomial.hpp
library_category: math/combinatorics
---

$$k$$ 次以下の多項式 $$f$$ について、答えを 998244353 を法とする `mint` で返します。$$0\le k<998244352$$、$$n\ge 0$$ とします。

- `sum_of_exponential_times_polynomial(mint r, std::vector<mint> values, long long n)` は $$\displaystyle\sum_{i=0}^{n-1}r^i f(i)$$ を返します。第 2 引数は **関数値の列** $$f(0),\ldots,f(k)$$ です。空列は零多項式として扱います。$$n=0$$ なら 0 です。
- `sum_of_exponential_times_polynomial(mint r, int k, long long n)` は $$f(i)=i^k$$ の場合です。$$0^0=1$$ とします。
- `sum_of_exponential_times_polynomial_limit(mint r, std::vector<mint> values)` と `sum_of_exponential_times_polynomial_limit(mint r, int k)` は、同じ多項式の母関数 $$\displaystyle\sum_{i=0}^{\infty}f(i)x^i$$ を有理関数として $$x=r$$ で評価します。$$r\ne 1$$ が必要です。

整数の冪和 $$\displaystyle\sum_{i=1}^{n}i^k$$ では、$$k=0$$ なら `mint(n)`、$$k>0$$ なら `sum_of_exponential_times_polynomial(1, k, n % mint::mod() + 1)` を使えます。上の指数範囲では法と同じ長さの区間の和は 0 なので、先に剰余を取ると `n == LLONG_MAX` でも加算があふれません。時間計算量と追加空間は $$O(k)$$ です。

```cpp
#include "lib/math/sum_of_exponential_times_polynomial.hpp"
#include <cassert>

int main() {
	assert(sum_of_exponential_times_polynomial(1, 2, 6) == 55);
	assert(sum_of_exponential_times_polynomial(2, 2, 3) == 18);
	std::vector<mint> values{1, 3};
	assert(sum_of_exponential_times_polynomial(2, values, 3) == 27);
	assert(sum_of_exponential_times_polynomial_limit(2, 0) == -1);
}
```

有限和は $$O(k+\log n)$$ 時間、母関数の評価は $$O(k)$$ 時間です。追加空間は各関数とも $$O(k)$$ です。共有する階乗表の準備は不要です。

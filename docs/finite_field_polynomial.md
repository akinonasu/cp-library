---
title: 有限体上の多項式の除算とべき乗
documentation_of: //components/finite_field_polynomial.hpp
library_category: components/fps
---

```cpp
#include "lib/components/finite_field_polynomial.hpp"
#include "lib/math/modint.hpp"
#include <cassert>

int main() {
    using A = polynomial_detail::FiniteFieldPolynomial<StaticModint<5>>;
    A::P a{1, 0, 2}, f{1, 1};
    assert(A::divide(a, f) == A::P{3});
    assert(A::divide<true>(a, f) == A::P({3, 2}));
}
```

`polynomial_detail::FiniteFieldPolynomial<T>` は有限体上の多項式の因数分解に使う内部部品です。`T` は素数 $$p$$ を法とする modint、`P` は定数項から係数を並べた `std::vector<T>` です。零多項式は空列で表し、返り値からは不要な末尾の 0 を除きます。法多項式または除数 `f` の最高次係数は 1 とします。

入力の最大係数数を $$n$$ とし、加減乗算は定数時間、逆元は $$O(\log p)$$ 時間とします。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `trim(a)` | `a` の末尾の 0 を除く。返り値なし | $$O(n)$$ |
| `normalize(a)` | `trim(a)` の後、非零なら全係数を最高次係数で割る。返り値なし | $$O(n+\log p)$$ |
| `divide<quotient>(a,f)` | `quotient=false`（既定）で余り、`true` で商を `P` で返す | $$O(n^2)$$ |
| `gcd(a,b)` | 最高次係数を 1 にした最大公約多項式を `P` で返す。両方が 0 なら空列 | $$O(n^2+n\log p)$$ |
| `multiply_mod(a,b,f)` | $$ab$$ を `f` で割った余りを `P` で返す | $$O(n^2)$$ |
| `power_mod(a,k,f)` | 非負の 32 ビット整数 $$k$$ に対し $$a^k$$ を `f` で割った余りを `P` で返す | $$O(n^2\log k)$$ |

$$k=0$$ のときは底にかかわらず 1 の余りを返し、引数のコピーを含めて $$O(n)$$ 時間です。`trim` と `normalize` は引数を直接変更し、追加空間は $$O(1)$$ です。ほかの操作は入力を変更せず、追加空間は $$O(n)$$ です。

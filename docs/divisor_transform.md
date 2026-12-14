---
title: 約数包除（約数・倍数のゼータ変換・メビウス変換）
documentation_of: //math/divisor_transform.hpp
library_category: math/number_theory
---

## 正整数を添字とする配列

正整数の添字に対して、約数和・倍数和を求めるゼータ変換と、それぞれの逆変換であるメビウス変換を行います。例えば、`a[d]` に最大公約数が `d` の倍数である組の個数を入れて倍数のメビウス変換を行うと、`a[d]` に最大公約数がちょうど `d` である組の個数を得られます。

```cpp
#include "lib/math/divisor_transform.hpp"
#include <cassert>
#include <vector>

int main() {
	std::vector<long long> a{0, 1, 2, 3, 4};
	auto primes = prime_sieve(a.size());
	divisor_zeta_transform(a, primes);
	assert((a == std::vector<long long>{0, 1, 3, 4, 7}));
	divisor_mobius_transform(a, primes);
	multiple_zeta_transform(a, primes);
	assert((a == std::vector<long long>{0, 10, 6, 3, 4}));
	multiple_mobius_transform(a, primes);
	assert((a == std::vector<long long>{0, 1, 2, 3, 4}));
}
```

配列の長さを $$n$$ とし、要素の加減算を定数時間とします。各関数は `std::vector<T>& a` をその場で書き換え、戻り値は `void` です。

| 関数 | 内容 | 時間 |
| --- | --- | --- |
| `divisor_zeta_transform(a)` | `a[i]` を元の `a[d]` の約数和（`d` は `i` の約数）にする | $$O(n\log\log n)$$ |
| `divisor_mobius_transform(a)` | `divisor_zeta_transform` の逆変換 | $$O(n\log\log n)$$ |
| `multiple_zeta_transform(a)` | `a[i]` を元の `a[d]` の倍数和（`d` は `i` の倍数）にする | $$O(n\log\log n)$$ |
| `multiple_mobius_transform(a)` | `multiple_zeta_transform` の逆変換 | $$O(n\log\log n)$$ |

処理する添字は `1 <= i < a.size()` です。添字 0 はそのまま残します。空配列も渡せます。`T` の加算は可換とし、ゼータ変換には `+=`、メビウス変換にはその逆演算である `-=` を使います。整数で使う場合、途中の値も型に収まる必要があります。

どの関数にも第 2 引数 `const std::vector<std::size_t>& primes` として `prime_sieve(a.size())` の返り値を渡せます。省略時は呼び出しごとに素数列を求めます。

長さ $$n$$ の配列に対し、各関数は $$O(n\log\log n)$$ 時間です。追加空間は素数列を渡す場合 $$O(1)$$、省略時は $$O(n)$$ です。事前計算に使う `prime_sieve(n)` の計算量と返り値の空間は [素数列挙](prime_sieve.md) を参照してください。

## 一つの整数の約数を添字とする配列

正整数 $$N$$ の約数だけで値が定義されているときは `DivisorTransform` を使えます。各約数 $$k$$ について $$f(k)=\displaystyle\sum_{i\mid k}g(i)$$ が成り立つとき、`zeta_transform` は $$g$$ から $$f$$ を求め、`mobius_transform` は $$f$$ から $$g$$ を復元します。

```cpp
#include "lib/math/divisor_transform.hpp"
#include <iostream>
#include <vector>

int main() {
	DivisorTransform transform(12);
	const auto &ds = transform.divisors();
	std::vector<long long> values(ds.begin(), ds.end());
	transform.mobius_transform(values);
	for (std::size_t i = 0; i < ds.size(); ++i)
		std::cout << ds[i] << ' ' << values[i] << '\n';
}
```

この例は $$f(d)=d$$ を渡すので、約数 `d` ごとにオイラー関数 $$\varphi(d)$$ が得られます。例えば `6 2` と `12 4` が出力されます。

$$D$$ を $$N$$ の正の約数の個数、$$K$$ を異なる素因数の個数とします。

| 操作 | 内容・返り値 | 時間 |
| --- | --- | --- |
| `DivisorTransform(n)` | 正整数 `n` を素因数分解し、約数列を構築 | 期待 $$O(N^{1/4}\log N+D)$$ |
| `DivisorTransform(factors)` | `{素数, 指数}` の列から約数列を構築 | $$O(D)$$ |
| `divisors()` | 約数列への `const std::vector<std::uint64_t>&` | $$O(1)$$ |
| `zeta_transform(a)` | `a` を約数和で上書き | $$O(DK)$$ |
| `mobius_transform(a)` | `zeta_transform` の逆変換で `a` を上書き | $$O(DK)$$ |

`n` は `std::uint64_t` の正整数です。`factors` は `std::vector<std::pair<std::uint64_t, int>>` で、異なる素数と正の指数の組を任意の順序で渡せます。素数冪の積は `std::uint64_t` に収まる必要があります。`n == 1` または空の `factors` では約数列は `[1]` となり、変換は値をそのまま残します。

約数列の順序は `divisors()` から取得してください。`a` は長さ $$D$$ の `std::vector<T>&` で、変換の前後とも `a[j]` が `divisors()[j]` の値に対応します。全ての約数に値が必要で、変換の戻り値は `void` です。要素型の演算の条件は配列版と共通です。

構築後の保持空間は $$O(D)$$ です。整数から構築する場合、さらに素因数分解に $$O(\log N)$$ の作業空間を使います。加減算を定数時間とすると、各変換は $$O(DK)$$ 時間、追加空間は $$O(1)$$ です。

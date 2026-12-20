---
title: 一括素数判定
documentation_of: //math/is_prime_batch.hpp
library_category: math/number_theory
---

```cpp
#include "lib/math/is_prime_batch.hpp"

std::uint64_t a[] = {1, 2, 9, 4294967311ULL, 2};
auto prime = is_prime_batch(a); // {0, 1, 0, 1, 1}
```

入力の要素数を $$Q$$、入力値と 2 の最大値を $$M$$ とします。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `is_prime_batch(a)` | 入力順に素数なら 1、それ以外なら 0 を格納した `std::vector<std::uint8_t>` を返す | $$O(Q \log M)$$ | 返り値を含めて $$O(Q)$$ |

引数は `std::span<const std::uint64_t>` です。配列や `std::vector<std::uint64_t>` をそのまま渡せます。入力は変更しません。返り値の長さは $$Q$$ で、$$0 \le i < Q$$ に対し要素 `i` が `a[i]` の判定結果です。空入力では空の列を返し、重複は各位置に結果を返します。0 と 1 は素数ではありません。

64 bit 符号なし整数の全域を決定的に判定します。$$2^{32} \le n < 2^{60}$$ では、底 2 と[一括判定用の表](is_prime_batch_bases.md)から選んだ底で Miller–Rabin 法を使います。範囲外の値には [単体の素数判定](is_prime.md)を使います。単体版の基数表に付属する著作権表示と利用許諾は再配布時にも残してください。

多数の整数、特に上記の範囲の大きな素数をまとめて判定するときに使います。1 個ずつ判定する場合は `is_prime(n)`、提出サイズを 64 KiB 以内に抑える場合は[軽量版](is_prime_light.md)を選べます。

時間は $$O(Q \log M)$$、返り値は $$O(Q)$$、それ以外の作業領域は $$O(1)$$ です。一括判定用に 139,777 バイト、単体判定用に 33,280 バイトの定数表を共有します。実行時の前計算はありません。

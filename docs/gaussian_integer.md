---
title: ガウス整数と最大公約数
documentation_of: //math/gaussian_integer.hpp
library_category: math/number_theory
---

```cpp
#include "lib/math/gaussian_integer.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
    using G = GaussianInteger;
    G a{5, 0}, b{2, 1};
    assert((a / b == G{2, -1}));
    assert(a % b == G{});
    assert((gaussian_gcd(a, b) == G{2, 1}));
    std::vector<std::pair<G, G>> queries{ {a, b}, {a, G{}} };
    auto g = gaussian_gcd(queries); // (2+i), 5 の順
    assert(g[0] == b && g[1] == a);
}
```

`GaussianInteger{x, y}` は虚数単位を $$i$$ として $$x+yi$$ を表します。実部 `x` と虚部 `y` は `std::int64_t` で、省略した成分は 0 です。以下では `G` を `GaussianInteger`、`a` と `b` を `G` の値、$$M$$ を入力成分の絶対値の最大値、$$Q$$ を一括で渡す組の数とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `a == b`, `a != b` | 両成分が一致するか、その否定を `bool` で返す | $$O(1)$$ |
| `-a`, `a + b`, `a - b`, `a * b` | 符号反転、和、差、積を `G` で返す | $$O(1)$$ |
| `a / b`, `a % b` | 商、余りを `G` で返す。除数は 0 以外 | $$O(1)$$ |
| `a += b`, `a -= b`, `a *= b`, `a /= b`, `a %= b` | 演算結果を `a` に代入し、`a` を `G&` で返す | $$O(1)$$ |
| `a.conj()` | 共役 $$x-yi$$ を `G` で返す | $$O(1)$$ |
| `a.norm()` | ノルム $$x^2+y^2$$ を `__int128_t` で返す | $$O(1)$$ |
| `a.canonical()` | 単数倍の代表元を `G` で返す | $$O(1)$$ |
| `gaussian_gcd(a, b)` | 最大公約数の代表元を `G` で返す | $$O(\log M)$$ |
| `gaussian_gcd(queries)` | 各組の最大公約数の代表元を入力順に `std::vector<G>` で返す | $$O(Q\log M)$$ |

入力と加減乗算の結果は、各成分の絶対値が $$2^{63}-1$$ 以下であることが必要です。`G::Int` は `std::int64_t`、`G::Wide` は `__int128_t` です。

除算では複素数としての商の実部と虚部をそれぞれ最も近い整数に丸め、中間の場合は絶対値が大きい方を取ります。商を $$q$$ とすると余りは $$a-bq$$ で、そのノルムは除数のノルムの半分以下です。

0 の代表元は 0 です。0 以外は $$1,-1,i,-i$$ のいずれかを掛けて実部が正、虚部が非負になるようにします。最大公約数は片方が 0 ならもう片方の代表元、両方が 0 なら 0 です。`queries` は `std::span<const std::pair<G, G>>` で受け取り、重複はそのまま残し、空なら空配列を返します。

事前の初期化や共有表は不要です。最大公約数は 1 組あたり $$O(\log M)$$ 時間・$$O(1)$$ 空間、一括では $$O(Q\log M)$$ 時間・返り値を含めて $$O(Q)$$ 空間です。$$M\le 1$$ なら 1 組あたり定数時間です。他の操作はすべて $$O(1)$$ 時間・空間です。

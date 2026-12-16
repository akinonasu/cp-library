---
title: Pólya の数え上げ
documentation_of: //math/polya.hpp
library_category: math/combinatorics
---

置換で一致する彩色を同一視して数えます。同じ群作用に対して、色数を変えたり、色ごとの重みを指定したりできます。

```cpp
#include "lib/math/polya.hpp"
#include <cassert>

int main() {
    PolyaEnumeration triangle({ {0, 1, 2}, {1, 2, 0}, {2, 0, 1} });
    assert(triangle.count(2) == mint(4));
    assert(triangle.count<int>(3) == 11);
    std::vector<mint> weights = {1 + 2, 1 + 4, 1 + 8};
    assert(triangle.cycle_index(weights) == mint(15));
}
```

`PolyaEnumeration(group)` に `const std::vector<std::vector<int>>&` で群の全要素の置換を渡します。群の位数を $$G>0$$、作用する位置の数を $$0\le n<\mathrm{INT\_MAX}$$ とします。各行 `p` は長さ $$n$$ の置換で、位置 `i` を `p[i]` に移します。位置は 0 始まりです。作用が同じ群要素も省略せずに渡します。群の公理は検査しません。構築後に入力を保持する必要はありません。

- `count<T = mint>(colors)` は `std::uint64_t` の色数を受け取り、彩色の軌道数を `T` で返します。位置がなければ 1 通り、位置があって 0 色なら 0 通りです。
- `cycle_index(weights)` は長さ $$n$$ の `const std::vector<T>&` を受け取ります。各置換の長さ $$j$$ の巡回ごとに `weights[j - 1]` を掛け、積の群全体での平均を `T` で返します。空積は 1 です。色ごとの重みを $$a_i$$ として $$\displaystyle\sum_i a_i^j$$ を渡すと、各位置の重みの積を軌道ごとに一度ずつ足した値が得られます。

`T` は使用する整数値から構築でき、加算、乗算、除算と加算・乗算の複合代入に対応する型です。途中の値が収まり、群の位数で正確に割れることが必要です。剰余を扱う場合は群の位数が可逆である必要があります。

| 操作 | 時間計算量 | 追加空間 |
| --- | --- | --- |
| 構築 | $$O(Gn)$$ | 保持分を含め $$O(n+G\sqrt n)$$ |
| `count(colors)` | $$O(n)$$ | $$O(1)$$ |
| `cycle_index(weights)` | $$O(Gn)$$ | $$O(1)$$ |

各置換について長さ別の巡回数を、出現する長さだけ保存します。異なる長さが $$d$$ 種類あれば $$d(d+1)/2\le n$$ です。巡回の総数別に置換の個数も保存し、`count` では Horner 法で評価します。$$n=0$$ のときは構築の時間・空間と `cycle_index` の時間が $$O(G)$$、`count` は定数時間です。`T` の演算は定数時間とし、インスタンス間で共有する表はありません。

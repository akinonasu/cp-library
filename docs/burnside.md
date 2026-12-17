---
title: Burnside の補題
documentation_of: //math/burnside.hpp
library_category: math/combinatorics
---

有限群の作用で互いに移り合う要素をまとめ、軌道の個数を求めます。例えば正三角形の各頂点を 2 色で塗り、回転で一致する塗り方を同一視します。恒等変換は 8 通りすべてを保ち、残りの回転は単色の 2 通りだけを保ちます。

```cpp
#include "lib/math/burnside.hpp"
#include <cassert>

int main() {
    int rotations[] = {0, 1, 2};
    auto fixed = [](int r) { return r == 0 ? 8 : 2; };
    assert(burnside<int>(rotations, fixed) == 4);
    assert(burnside(rotations, fixed) == mint(4));
}
```

`burnside<T = mint>(group, fixed)` は各群要素 `g` に対して `fixed(g)` を一度ずつ呼び、不動点数の平均を `T` で返します。`group` は `std::size` を使える空でない範囲で、定数参照から要素を列挙できるものとします。群の全要素を一度ずつ渡します。作用が同じでも別の群要素なら両方を含めます。群の公理や作用の整合性は検査しません。

`T` は 0、不動点数、群の位数から構築でき、加算代入と除算ができる型です。整数型では途中の和も型に収まる必要があります。剰余を扱う場合は群の位数が可逆であることが必要です。

群の位数を $$G$$ とします。`T` の演算と要素の取り出しを定数時間とし、`fixed` 内の処理を除きます。

| 操作 | 時間計算量 | 追加空間 |
| --- | --- | --- |
| `burnside(group, fixed)` | $$O(G)$$ | $$O(1)$$ |

事前計算や呼び出し間で共有する表はありません。

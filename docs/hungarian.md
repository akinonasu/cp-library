---
title: Hungarian Algorithm（ハンガリアン法）
documentation_of: //graph/hungarian.hpp
redirect_from:
- /graph/matching/hungarian.hpp.html
- /lightweight/graph/matching/hungarian.hpp.html
library_category: graph/matching
---

```cpp
#include "lib/graph/hungarian.hpp"

std::vector<std::vector<int>> a = { {4, 1, 3}, {2, 0, 5} };
Hungarian result(a);
auto cost = result.cost;
auto match = result.row_to_col;
Hungarian maximum(a, true);
```

行数を $$n$$、列数を $$m$$ として、$$0\le n\le m$$ の費用行列の各行を異なる列へ割り当てます。行数と列数は `int` の範囲とし、各行の長さは $$m$$ にそろえます。行番号は `[0,n)`、列番号は `[0,m)` です。費用に重複があっても構いません。最適解が複数あるときはその一つを返します。

| 操作 | 内容・返り値 | 最悪時間計算量 |
| --- | --- | --- |
| `Hungarian(a,maximize = false)` | 費用行列から最小費用割当を計算。`true` は最大化 | $$O(n^2m)$$ |
| `Hungarian(n,m,a,stride = -1,maximize = false)` | 平坦な配列から計算。`stride` は行間隔、省略時は `m` | $$O(n^2m)$$ |
| `cost` | 割当の総費用を `Cost` で保持 | $$O(1)$$ |
| `row_to_col[i]` / `col_to_row[j]` | 行の割当先／列の割当元を `int` で参照。未使用の列は `-1` | $$O(1)$$ |

`Hungarian<Cost = long long>` は整数を扱います。`Cost` は符号付き整数型とし、費用・途中の加減算・総費用が全て収まる型を選びます。最大化では費用を符号反転します。広い計算型が必要な場合は `Hungarian<__int128_t>` や `Hungarian<boost::multiprecision::cpp_int>` を指定できます。多倍長整数を使う場合、計算量は整数 1 個の演算・コピー・保持を定数としたものです。

各行の要素が連続する配列・`vector<array<T,m>>` なども渡せます。平坦な配列は `Hungarian(n, m, a.data(), stride = -1, maximize = false)` で渡し、`stride` は隣の行までの要素数（省略時 `m`）です。明示する `stride` は `m` 以上にし、各行の `m` 要素を読み取れる領域を用意します。入力は変更しません。

空の行列は費用 0、空の割当配列を返します。平坦な配列で `n=0`、`m>0` を指定した場合は、`row_to_col` が空、`col_to_row` が全て `-1` となり、$$O(m)$$ 時間・空間です。

$$n>0$$ の場合の最悪時間は $$O(n^2m)$$、割当配列を含む追加空間は $$O(m)$$ です。共有する前計算はありません。

全ての隣り合う 2 行・2 列について `a[i][j] + a[i+1][j+1] <= a[i][j+1] + a[i+1][j]` が成り立つ行列を Monge 行列、不等号を全て逆向きにして成り立つ行列を逆 Monge 行列とします。最小化・最大化のどちらでも以下の時間で処理します。

- 正方の Monge 行列・逆 Monge 行列は $$O(n^2)$$ 時間です。要素が 64 bit 以下の整数型なら、行と列をそれぞれ並べ替えると Monge 行列になる場合も $$O(n^2)$$ 時間です。
- $$n<m$$ で要素が 64 bit 以下の整数型のとき、Monge 行列・逆 Monge 行列は $$O(nm)$$ 時間です。

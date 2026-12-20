---
title: 区間アフィン変換・区間和
documentation_of: //data_structure/range_affine_range_sum.hpp
library_category: data_structure/segment_tree
redirect_from:
- /data_structure/segment_tree/range_affine_range_sum.hpp.html
- /lightweight/data_structure/segment_tree/range_affine_range_sum.hpp.html
---

区間の各値を `a*x+b` に変更し、区間和を求めます。

```cpp
#include "lib/data_structure/range_affine_range_sum.hpp"

RangeAffineRangeSum<> values(std::vector<mint>{1, 2, 3});
values.apply(0, 2, mint(2), mint(1)); // {3,5,3}
auto sum = values.prod(0, 3);       // 11
values.set(1, mint(7));
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `RangeAffineRangeSum<Mint=mint>()` | 空の構造を作成 | $$O(1)$$ |
| `RangeAffineRangeSum(values)` | `vector<Mint>` から構築 | $$O(n)$$ |
| `RangeAffineRangeSum(n,value=Mint(0))` | 長さ `n`、全要素 `value` で構築 | $$O(n)$$ |
| `size()` | 要素数 | $$O(1)$$ |
| `apply(l,r,a,b)` / `apply(p,a,b)` | `[l,r)`／位置 `p` を `a*x+b` に変換 | $$O(\log n)$$ |
| `prod(l,r)` / `sum(l,r)` | `[l,r)` の和。空区間なら 0 | $$O(\log n)$$ |
| `all_prod()` / `all_sum()` | 全要素の和。空なら 0 | $$O(1)$$ |
| `get(p)` / `operator[](p)` | 位置 `p` の値 | $$O(\log n)$$ |
| `set(p,value)` | 位置 `p` へ代入 | $$O(\log n)$$ |
| `swap(other)` | 内容を交換 | $$O(1)$$ |

区間は `0 <= l <= r <= size()`、位置は `0 <= p < size()` とします。長さは `INT_MAX` 以下です。コピーは独立した構造を作り、移動元は再利用できる空の構造になります。取得操作は `const` オブジェクトから呼べます。

`Mint` には [一点取得版](range_affine_point_get.md) と同じ演算に加えて、区間の長さを表す `int` からの構築が必要です。既定の `mint` や `atcoder::modint1000000007` などの modint を使えます。法を実行中に変更しないでください。`mod()` や `val()` がない型も使えます。

符号付き整数では区間の長さ・和・変換の合成も含めて計算結果が型の範囲に収まるようにします。符号なし整数では型のビット数を $$w$$ として $$2^w$$ を法に計算します。

構築・コピーの時間と使用空間は $$O(n)$$、更新と区間の取得は $$O(\log n)$$ 時間です。`Mint` の演算を定数時間とします。

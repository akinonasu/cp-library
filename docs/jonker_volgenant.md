---
title: Jonker–Volgenant 法（正方行列の最小費用割当）
documentation_of: //graph/jonker_volgenant.hpp
library_category: graph/matching
---

非負整数の正方行列から、各行に異なる列を割り当てる費用の総和を最小化します。列削減と行削減で部分割当を作り、未割当の行を最短増加路で補います。

```cpp
#include "lib/graph/jonker_volgenant.hpp"
#include <cassert>
#include <vector>

int main() {
	std::vector<std::vector<int>> a{ {4, 1, 3}, {2, 0, 5}, {3, 2, 2} };
	JonkerVolgenant result(a);
	assert(result.cost == 5);
	assert((result.row_to_col == std::vector<int>{1, 0, 2}));
}
```

`row_to_col[i]` は行 `i` に割り当てた列です。これが最適な順列で、`col_to_row[j]` は逆順列です。行・列の番号は `[0,n)` です。重複する費用を使えます。最適解が複数ある場合はいずれか一つを返します。空の行列の費用は 0 で、両方の順列は空です。

`n` は非負で `int` に収まる値とし、各行にちょうど `n` 個の要素を用意します。要素は 64 bit 以下の整数型の非負値です。各行の要素が連続する `vector<vector<T>>` や `array<array<T,n>,n>` などを渡せます。平坦な配列を渡す場合は、`stride` を隣接する行の先頭間の要素数とし、`n` 以上にします。`stride = -1` では `n` として扱います。入力は変更しません。

`JonkerVolgenant<Cost = __int128_t>` の `Cost` は、総費用を返す符号付き整数型です。既定型で 64 bit 符号なし整数の入力を扱えます。別の `Cost` を指定する場合は最小費用がその型に収まるようにしてください。

行列の一辺の長さを $$n$$ とします。固定幅整数の演算を定数時間として、最悪時間と返り値を含む追加空間を示します。

| 操作 | 内容 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `JonkerVolgenant(a)` | 正方行列 `a` から最小費用割当を計算 | $$O(n^3)$$ | $$O(n)$$ |
| `JonkerVolgenant(n,a,stride = -1)` | 平坦な配列の先頭ポインタ `a` から最小費用割当を計算 | $$O(n^3)$$ | $$O(n)$$ |
| `cost` | 最小費用を `Cost` で保持 | $$O(1)$$ | $$O(1)$$ |
| `row_to_col[i]` / `col_to_row[j]` | 順列／逆順列の要素を `int` で参照 | $$O(1)$$ | $$O(1)$$ |

行と列をそれぞれ並べ替えると [Monge 行列](hungarian.md) になる場合は、構築が $$O(n^2)$$ 時間です。既に Monge 行列・逆 Monge 行列のときも含みます。空の行列は $$O(1)$$ 時間・空間です。保持空間は $$O(n)$$ で、共有する前計算はありません。

参考文献は Jonker and Volgenant, *A shortest augmenting path algorithm for dense and sparse linear assignment problems* です。列・行の削減と最短増加路の実装は po167_library も参考にしています。[論文](https://doi.org/10.1007/BF02278710) · [po167_library](https://github.com/potato167/po167_library/blob/b16641a37c84a6b538aff79ceeedff869bf98a3a/graph/MinCostPerfectMatching.hpp)

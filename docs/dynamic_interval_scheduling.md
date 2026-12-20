---
title: 動的区間スケジューリング
documentation_of: //data_structure/dynamic_interval_scheduling.hpp
library_category: data_structure
library_advanced: true
---

`DynamicIntervalScheduling` は、区間の追加・削除のたびに、1 台の機械で実行できる仕事の最大本数を厳密に求めます。仕事は重みのない半開区間 $$[l,r)$$ で、ある仕事の終了時刻に次の仕事を開始できます。端点の事前登録は不要です。

```cpp
#include "lib/data_structure/dynamic_interval_scheduling.hpp"

DynamicIntervalScheduling s;
int id = s.insert(1, 4);
s.insert(4, 6);
s.insert(2, 5);
int before = s.maximum_size(); // 2
s.erase(id);
int after = s.maximum_size();  // 1
```

端点には `std::int64_t` の全範囲を使えます。$$l<r$$ が必要です。同一区間を複数回追加すると別々の ID が付き、削除は指定した 1 件だけに作用します。ID は 0 から追加順に割り当て、削除後も再利用しません。`clear()` で採番が 0 に戻るため、以前の ID は破棄してください。初期化から次の初期化までの追加は `INT_MAX` 回までです。

通常版と軽量版は共通です。直近の初期化以降の累計追加数を $$n$$ とし、端点と ID のビット幅を定数として扱います。追加空間はその操作中に新たに必要となる領域の上界です。

| 操作 | 返り値・動作 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `DynamicIntervalScheduling()` | 空で構築 | $$O(1)$$ | $$O(1)$$ |
| `insert(l, r)` | `int` 新しい ID | 償却 $$O(\log n)$$ | 最悪 $$O(n)$$ |
| `erase(int id)` | `bool` 削除できれば true。範囲外または削除済みなら変更せず false | 償却 $$O(\log n)$$ | 最悪 $$O(n\log n)$$ |
| `maximum_size() const` | `int` 互いに重ならない区間の最大本数。空なら 0 | $$O(1)$$ | $$O(1)$$ |
| `size() const` | `int` 登録中の本数。重複を含む | $$O(1)$$ | $$O(1)$$ |
| `empty() const` | `bool` 空なら true | $$O(1)$$ | $$O(1)$$ |
| `clear()` | `void` 全区間と履歴を破棄 | $$O(n\log n)$$ | $$O(1)$$ |

[Exact dynamic interval scheduling with polylogarithmic update time](https://github.com/iwiwi/algorithm-proofs/tree/main/07-Exact-dynamic-interval-scheduling-with-polylogarithmic-update-time) の区間の終了順に貪欲法を合成する手法を参考にしています。本実装は圧縮二分木を使い、追加数の二進表現に応じて複数の版を保持します。まとめて再構築する追加では時間がかかる場合があります。

通常版・軽量版ともに構築は $$O(1)$$、追加・削除は償却 $$O(\log n)$$、本数の取得と空判定は $$O(1)$$、全消去は $$O(n\log n)$$ 時間です。終了時刻と ID の木は最大 96 段、開始可能時刻の木は最大 64 段で、この深さは定数に含めています。全体の使用空間は $$O(n\log n)$$ です。参考資料の線形空間版とは異なり、削除済みの ID にも領域を使います。前計算・共有表はありません。

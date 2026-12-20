---
title: 動的最長増加部分列（Dynamic LIS）
documentation_of: //data_structure/dynamic_lis.hpp
library_category: data_structure/sequence
library_advanced: true
---

`DynamicLIS<T, Compare = std::less<>>` は任意の位置への挿入・削除・置換を受け付け、更新後の列全体の最長増加部分列（LIS）の長さを返します。値の事前登録は不要です。狭義単調増加を扱い、等しい値を連続して選ぶことはできません。空列の答えは 0 です。

```cpp
#include "lib/data_structure/dynamic_lis.hpp"
#include <vector>

std::vector<int> a{3, 1, 2, 2, 4};
DynamicLIS<int> d(a, 10);
int initial = d.length();      // 3
int inserted = d.insert(4, 3); // 4
int replaced = d.set(1, 5);    // 3
int erased = d.erase(4);       // 2
int value = d.get(1);          // 5
```

位置は 0 始まりです。現在の要素数を $$n$$、確保した容量を $$N$$ とします。容量は構築時の要素数と引数 `capacity` の大きい方で、どちらも 0 以上 `INT_MAX` 以下です。挿入で容量を超えると 0 からは 1、それ以外では原則 2 倍に拡張します。上限は `INT_MAX` です。削除で容量は縮みません。最大要素数が分かっている場合は構築時に指定すると拡張を避けられます。

`T` はコピー・移動・代入可能な型、`compare` は狭義弱順序を与える比較関数です。`compare(x, y)` が true のときに限り、値 `x` の次に `y` を選べます。`DynamicLIS<int, std::greater<>>` では最長減少部分列の長さを求めます。比較と要素の操作を定数時間とします。

通常版と軽量版は共通です。更新時の追加空間には、新たに保持する木のノードを含みます。

| 操作 | 返り値・範囲 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `DynamicLIS(int capacity = 0, Compare compare = {})` | 空列で構築 | $$O(\sqrt N)$$ | $$O(\sqrt N)$$ |
| `DynamicLIS(const std::vector<T>& a, int capacity = 0, Compare compare = {})` | 列 `a` で構築 | $$O(N\log^2 N)$$ | $$O(N\log N)$$ |
| `insert(int pos, T value)` | $$0\le pos\le n$$ の位置に挿入。末尾は $$n$$。更新後の LIS の長さを `int` で返す | 容量内で $$O(\sqrt N\log^2 N)$$ | 容量内で $$O(\sqrt N\log N)$$ |
| `erase(int pos)` | $$0\le pos<n$$ の要素を削除。更新後の LIS の長さを `int` で返す | $$O(\sqrt N\log^2 N)$$ | $$O(\sqrt N\log N)$$ |
| `set(int pos, T value)` | $$0\le pos<n$$ の要素を置換。更新後の LIS の長さを `int` で返す | $$O(\sqrt N\log^2 N)$$ | $$O(\sqrt N\log N)$$ |
| `length() const` | LIS の長さを `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `size() const` / `empty() const` | 列の要素数を `int`、空判定を `bool` で返す | $$O(1)$$ | $$O(1)$$ |
| `get(int pos) const` | $$0\le pos<n$$ の要素を `T` で返す | $$O(\sqrt N)$$ | $$O(1)$$ |
| `clear()` | `void`。全要素と容量を破棄 | $$O(N\log N)$$ | $$O(1)$$ |

更新が少ない場合や部分列を復元する場合には [静的な LIS](lis.md) も利用できます。動的版はブロック境界ごとに末尾候補の集合を保持するため、静的な方法よりメモリを多く使います。

参考文献は [Fully dynamic longest increasing subsequences with near-square-root update time](https://github.com/iwiwi/algorithm-proofs/tree/main/08-Fully-dynamic-longest-increasing-subsequences-with-near-square-root-update-time) です。

通常版・軽量版とも、初期列からの構築と容量拡張を伴う挿入は $$O(N\log^2 N)$$ 時間、容量内での挿入・削除・置換は最悪 $$O(\sqrt N\log^2 N)$$ 時間です。LIS の長さの取得は $$O(1)$$ 時間です。拡張時の追加空間と全体の使用空間は $$O(N\log N)$$ です。外部の前計算や共有表は不要です。

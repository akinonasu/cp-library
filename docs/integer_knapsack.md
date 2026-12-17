---
title: 単一制約の整数ナップサック
documentation_of: //components/integer_knapsack.hpp
library_category: components/math
---

[整数線形計画](integer_programming.md)の内部部品です。通常は `IntegerProgramming` を使います。

`knapsack(model, out)` は単一の不等式を持つモデルを個数制限付きナップサックに変換します。利益と重さの比で整列し、分数ナップサックの上界を使って探索します。必要に応じて個数を二進分割した DP を使います。`true` のとき `out` は最大化した解、または実行不可能を表す `std::nullopt` です。`false` のときは汎用探索が必要です。

変数数を $$n$$、分枝限定法の作業上限を $$B$$、縮約後の容量を $$C$$、二進分割した品物数を $$G$$、実際に対象とする DP の状態数を $$H$$ とします。計算時間は $$O(n\log n+B+G+H)$$、追加空間は $$O(n+C+G)$$ ワードと復元用の $$H$$ ビットです。DP を使わなければ $$O(n)$$ 追加空間です。

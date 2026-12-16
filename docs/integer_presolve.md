---
title: 整数線形計画の前処理と成分分解
documentation_of: //components/integer_presolve.hpp
library_category: components/math
---

[整数線形計画](integer_programming.md)の内部部品です。通常は `IntegerProgramming` を使います。

変数数を $$n$$、不等式の行数を $$m$$、非零項の総数を $$k$$ とします。`simplify(model)` は係数の最大公約数で各行を割り、整数範囲を狭め、値が確定した変数と常に成立する制約を取り除きます。矛盾を検出した場合に `false` を返します。前処理は $$O(nk+n+m)$$ 時間・$$O(n+m+k)$$ 追加空間です。

`optimize(model)` は引数を作業領域として使い、同じ制約に含まれる変数をまとめ、成分ごとに最大化して `std::optional<Result>` を返します。実行不可能なら `std::nullopt` です。全変数の範囲の大きさの積を $$B$$ とすると、探索を含む最悪時間は $$O(B(n+m)^3)$$、最悪追加空間は $$O((n+m)^3)$$ です。

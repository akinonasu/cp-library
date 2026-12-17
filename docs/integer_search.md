---
title: 整数線形計画の分枝限定法
documentation_of: //components/integer_search.hpp
library_category: components/math
---

[整数線形計画](integer_programming.md)の内部部品です。通常は `IntegerProgramming` を使います。

変数数を $$n$$、不等式の行数を $$m$$、非零項の総数を $$k$$ とします。`Domains` は変数ごとに関連する行を記録し、境界を変えたときにそれらの行の最小値を更新します。構築は $$O(n+m+k)$$ 時間・空間です。

`Search(model).run()` は最大化した解を `std::optional<Result>` で返します。実行不可能なら `std::nullopt` です。参照するモデルは探索中に変更できません。探索する節点数を $$T$$、最大の深さを $$D$$ とすると、LP 緩和を含む最悪時間は $$O(T(n+m)^3)$$、作業空間は $$O(nm+n+m+D(n+k))$$ です。各節点で記録した変更を逆順に取り消して次の枝を探索します。

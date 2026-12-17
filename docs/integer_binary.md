---
title: 0–1 整数計画の探索
documentation_of: //components/integer_binary.hpp
library_category: components/math
---

[整数線形計画](integer_programming.md)の内部部品です。通常は `IntegerProgramming` を使います。

変数数を $$n$$、不等式の行数を $$m$$、非零項の総数を $$k$$ とします。専用の探索を完了できなければ `false` を返し、呼び出し側は他の解法を使います。

- `set_packing(model, out)` は同時に選べない変数をビット集合で管理し、クリークに分けて利益の上界を求めます。最大 64 変数で、最悪 $$O(m+k+n^2 2^n)$$ 時間、$$O(n)$$ 追加空間です。
- `small_binary(model, out)` は最大 25 変数・32 行で、不等式ごとの余裕を持ちながら探索します。訪れる節点数を $$T$$ として $$O(n\log n+m+k+T)$$ 時間・$$O(n)$$ 追加空間です。どちらも完了時に最大化した解を `out` に格納し、解なしは空の `std::optional<Result>` で表します。
- `PackingSearch(model, lp)` は係数が非負で最大 512 変数・8 行の場合に、LP 緩和の上界と現時点の解の差から調べる組を絞ります。構築は $$O(n+m+k)$$ 時間、保持空間は $$O(n)$$ です。`run(lo, hi, bound, solution)` は上下限、上界の分子、現在の実行可能解を受け取り、改善できたときに解を書き換えます。訪れる節点数を $$T$$ として $$O(n\log n+nT)$$ 時間・$$O(n)$$ 追加空間です。

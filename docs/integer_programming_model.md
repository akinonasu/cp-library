---
title: 整数線形計画のモデルと解
documentation_of: //components/integer_programming_model.hpp
library_category: components/math
---

[整数線形計画](integer_programming.md)の内部部品です。通常は `IntegerProgramming` を使います。

変数数を $$n$$、不等式の行数を $$m$$、非零項の総数を $$k$$ とします。`Model` は変数番号順の下限 `lower`、上限 `upper`、最大化する目的関数の係数 `cost` と制約列 `rows` を持ちます。`Row` の `terms` は 0 始まりの変数番号と係数の組を番号順に並べたもので、左辺が `rhs` 以下という制約を表します。等式は向きの異なる 2 行で表現します。

`Result` の `x` は変数番号順の解、`value` はその目的値です。変数は符号付き 64 bit、係数と右辺、目的値は符号付き 128 bit で保持します。モデルの複製は $$O(n+m+k)$$ 時間・空間、解の複製は $$O(n)$$ 時間・空間です。

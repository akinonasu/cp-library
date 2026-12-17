---
title: 整数線形計画の LP 緩和と上界
documentation_of: //components/integer_relaxation.hpp
library_category: components/math
---

[整数線形計画](integer_programming.md)の内部部品です。通常は `IntegerProgramming` を使います。

変数数を $$n$$、不等式の行数を $$m$$、非零項の総数を $$k$$ とします。`Relaxation(model)` はモデルを参照し、単体表を作ります。`active()` が真の場合に `solve(lo, hi)` を呼べます。上下限は変数番号順です。前回の基底を再利用し、整数で実行不可能と確認できた場合は `std::nullopt`、それ以外は上界の分子を `std::optional<Wide>` で返します。

制約を $$Ax\le b$$、目的係数を $$c$$、下限・上限を $$l,u$$ とします。`multiplier()` の返す正整数を $$D$$、非負の整数に丸めた双対乗数を $$y$$ とすると、`loss(j)` は $$r=Dc-A^\mathsf{T}y$$ の第 $$j$$ 成分です。最大値の上界の分子は $$y^\mathsf{T}b+\displaystyle\sum_j\max(r_jl_j,r_ju_j)$$ です。`primal(j)` が返す浮動小数点の近似解は分枝や解候補の選択に使えます。

構築は $$O(nm+n+m+k)$$ 時間・$$O(nm+n+m)$$ 追加空間です。緩和 1 回で行う初期走査とピボット操作の合計回数を $$p$$ とすると、求解は $$O(pnm)$$ 時間、単体表を含めて $$O(nm+n+m)$$ 空間です。ピボット操作がなくても表の走査は必要です。各値の取得は $$O(1)$$ 時間・追加空間です。

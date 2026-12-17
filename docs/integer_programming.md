---
title: 整数線形計画
documentation_of: //math/integer_programming.hpp
library_category: math/linear_algebra
---

各変数に有限の整数範囲を指定し、線形の等式・不等式を満たす整数解の中から目的関数が最大または最小になる解を一つ求めます。既定の変数は 0 または 1 を取ります。連続変数と無限の上下限には対応しません。

## 使い方

変数を 2 個用意し、$$0\le x,y\le4$$、$$2x+y\le7$$、$$x+2y\le8$$ の下で $$5x+3y$$ を最大化します。制約を追加した後、同じモデルで最小化もできます。

```cpp
#include "lib/math/integer_programming.hpp"
#include <cassert>

int main() {
    IntegerProgramming p(2, 0, 4);
    p.add_leq({ {0, 2}, {1, 1} }, 7);
    p.add_leq({ {0, 1}, {1, 2} }, 8);
    auto a = p.maximize({5, 3});
    assert(a && a->value == 19);
    assert(a->x[0] == 2 && a->x[1] == 3);

    p.add_geq({ {0, 1}, {1, 1} }, 3);
    auto b = p.minimize({5, 3});
    assert(b && b->value == 9);
    assert(b->x[0] == 0 && b->x[1] == 3);

    IntegerProgramming q(2);
    q.add_eq({ {0, 1}, {1, 1} }, 1);
    q.set_bounds(0, 0, 0);
    q.set_bounds(1, 0, 0);
    assert(!q.feasible());
}
```

## 型と操作

以下の型は `IntegerProgramming` に属します。

- `Int` は `std::int64_t`、`Wide` は `__int128_t` です。
- `Term` は `std::pair<int, Int>` です。組 `{j, a}` は変数番号 `j` と係数 `a` を表します。添字は 0 始まりです。
- `Result` の `value` は `Wide` 型の目的値、`x` は変数番号順の `std::vector<Int>` です。最適解が複数ある場合、どの解が返るかは指定できません。

変数数を $$n$$、追加した制約数を $$m$$、これまで制約に渡した項数の合計を $$s$$、今回渡す項数を $$k$$ とします。項列 `terms` の型は `std::vector<Term>` で、左辺 $$f$$ は各項の係数と変数の積の総和です。目的係数 `c` は長さ $$n$$ の `std::vector<Int>` で、目的関数は $$\displaystyle\sum_{j=0}^{n-1} c_j x_j$$ です。`lower`、`upper`、`rhs` は `Int` 型で、範囲には両端を含みます。

| 操作 | 意味・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `IntegerProgramming(int n = 0, Int lower = 0, Int upper = 1)` | 全変数の範囲を `[lower, upper]` として構築 | $$O(n)$$ | $$O(n)$$ |
| `size()` | 変数数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `constraint_count()` | 制約数を `int` で返す。両側制約・等式も各 1 個 | $$O(1)$$ | $$O(1)$$ |
| `add_variable(lower = 0, upper = 1)` | 末尾に変数を追加し、その番号を `int` で返す | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `set_bounds(int j, lower, upper)` | 変数 `j` の範囲を置き換える。返り値は `void` | $$O(1)$$ | $$O(1)$$ |
| `add_leq(terms, rhs)` | $$f\le\mathrm{rhs}$$ を追加。`void` | 償却 $$O(k\log k)$$ | 償却 $$O(k)$$ |
| `add_geq(terms, rhs)` | $$f\ge\mathrm{rhs}$$ を追加。`void` | 償却 $$O(k\log k)$$ | 償却 $$O(k)$$ |
| `add_eq(terms, rhs)` | $$f=\mathrm{rhs}$$ を追加。`void` | 償却 $$O(k\log k)$$ | 償却 $$O(k)$$ |
| `add_constraint(terms, lower, upper)` | $$\mathrm{lower}\le f\le\mathrm{upper}$$ を追加。`void` | 償却 $$O(k\log k)$$ | 償却 $$O(k)$$ |

変数番号は $$0\le j<n$$ とします。同じ変数の項は加算し、係数が 0 になった項は除きます。空の左辺は常に 0 です。制約を追加後に変数を増やすと、既存の制約での係数は 0 です。項が組の昇順に並んでいれば、制約追加は償却 $$O(k)$$ 時間です。モデルの保持空間は $$O(n+m+s)$$ です。

## 求解

変数 $$j$$ の下限を $$l_j$$、上限を $$u_j$$ とし、取り得る組の総数を $$B=\displaystyle\prod_{j=0}^{n-1}(u_j-l_j+1)$$ とします。次の操作はすべて `std::optional<Result>` を返します。実行可能解がない場合は `std::nullopt` です。

| 操作 | 返る解 | 最悪時間計算量 | 最悪追加空間 |
| --- | --- | --- | --- |
| `maximize(c)` | 最大化した解 | $$O(s+B(n+m)^3)$$ | $$O(s+(n+m)^3)$$ |
| `minimize(c)` | 最小化した解 | $$O(s+B(n+m)^3)$$ | $$O(s+(n+m)^3)$$ |
| `feasible()` | 任意の実行可能解。`value` は 0 | $$O(s+B(n+m)^3)$$ | $$O(s+(n+m)^3)$$ |

求解はモデルを変更しません。呼び出すたびにその時点の制約と範囲を使い、探索状態を作り直します。返り値は独立して保持できます。変数がない場合、全制約を満たせば空の解と目的値 0 が返ります。制約がなければ各変数の範囲の端点を選べます。

## 入力の条件

- 変数数と、等式・両側制約を各 2 行として数えた行数は `int` の範囲内とします。追加時に超えると `std::length_error` です。
- 負の変数数、下限が上限より大きい範囲、目的係数の個数が合わない場合は `std::invalid_argument`、範囲外の変数番号は `std::out_of_range` です。
- 同じ変数の係数を足した値が `Int` に収まらないと、制約追加時に `std::overflow_error` です。
- 各制約の左辺および目的関数について、まとめた係数を $$a_j$$ とすると、求解時に $$\displaystyle\sum_{j=0}^{n-1}\lvert a_j\rvert\max(\lvert l_j\rvert,\lvert u_j\rvert)\le 2^{127}-1$$ が必要です。超過すると `std::overflow_error` です。正負の項が打ち消し合う場合もこの条件を確認します。

## 解法と計算量

独立な変数群に分解し、制約の形に応じてナップサック、割当、最小費用流、最大独立集合などの専用解法を使います。例えば、各変数が 0 または 1 で、各行と各列から一つずつ選ぶ密な正方形の割当なら、一辺の長さを $$d$$ として $$O(d^3)$$ 時間・$$O(d^2)$$ 追加空間です。単一不等式のナップサックでは部分問題に DP を使う場合があり、値の表に最大 16 MiB、復元用のビット列に最大 16 MiB を使います。

汎用の分枝限定法では変数の範囲を絞り込み、必要に応じて線形計画緩和を解きます。浮動小数点で求めた双対解を使う場合も、上界と実行不可能性の判定は整数で検証します。許容誤差や時間制限で近似解を返す操作はありません。

各分枝は残った変数範囲を重ならない二つの区間に分割するため、探索する節点数は $$O(B)$$ です。1 節点での伝播回数と単体法の反復回数には上限を設け、処理時間は $$O((n+m)^3)$$ 以内です。緩和を使えない場合も整数の範囲を分割して探索します。固定幅整数の演算は定数時間とし、広い区間では中央付近で分割するため、探索の深さは $$O(n)$$ です。各深さでの変更履歴は最大 $$O(nm+n)$$ 件です。探索木全体を保存する必要はありませんが、一般の入力では時間が変数数に対して指数的に増えます。

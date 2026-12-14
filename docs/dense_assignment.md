---
title: 費用行列の最小費用割当の共通処理
documentation_of: //components/dense_assignment.hpp
library_category: components/graph
---

[Hungarian](hungarian.md) と [JonkerVolgenant](jonker_volgenant.md) 用の内部部品です。Monge 行列と逆 Monge 行列の判定と割当、正方行列の列・行削減、未割当の行に対する最短増加路を実装します。

行数を $$n$$、列数を $$m$$ とし、$$0\le n\le m$$ とします。最短増加路の処理を始める時点で未割当の行数を $$k$$ とします。

| 処理 | 最悪時間計算量 | 追加空間 |
| --- | --- | --- |
| Monge 行列・逆 Monge 行列の判定 | $$O(nm)$$ | $$O(1)$$ |
| 正方行列で行と列を並べ替えて Monge 行列にできるかの判定と割当（要素が 64 bit 以下の整数型） | $$O(n^2)$$ | $$O(n)$$ |
| 正方行列の列・行削減 | $$O(n^2)$$ | $$O(n)$$ |
| 最短増加路による残りの行の割当 | $$O(m+knm)$$ | $$O(m)$$ |

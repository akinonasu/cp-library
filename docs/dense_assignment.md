---
title: 費用行列の最小費用割当の共通処理
documentation_of: //components/dense_assignment.hpp
library_category: components/graph
---

[Hungarian](hungarian.md) と [JonkerVolgenant](jonker_volgenant.md) 用の内部部品です。Monge 行列と逆 Monge 行列の判定と割当、正方行列の列削減、未割当の行に対する最短増加路を実装します。

行数を $$n$$、列数を $$m$$、最短増加路の開始時に未割当の行数を $$k$$ とします。Monge 判定と割当は $$O(n^2)$$ 時間・$$O(1)$$ 追加空間、列削減は $$O(n^2)$$ 時間・$$O(n)$$ 追加空間です。最短増加路の処理は $$O(n+m+km^2)$$ 時間・$$O(m)$$ 追加空間です。

---
title: Weighted Matching Assignment（割当問題による重み付きマッチングの初期化）
documentation_of: //components/weighted_matching_assignment.hpp
library_category: components/graph
---

無向グラフの最大重みマッチングを求める前に、割当問題を解いて初期マッチングと双対変数を作る内部部品です。最大重みマッチングには `graph/general_weighted_matching.hpp` の `GeneralWeightedMatching` を使います。

`weighted_matching_detail::assignment(n, matrix, mate, dense)` は頂点数 $$1 \le n \le 512$$ のグラフを扱います。頂点番号は 0 始まりです。`matrix` は行優先の対称な `int` 配列で、`matrix[u*n+v]` に頂点 $$u,v$$ 間の重み $$w_{uv}$$ を入れます。重みは 0 以上 $$1{,}048{,}575$$ 以下とし、対角成分と辺のない箇所は 0 にします。`mate` は全要素を -1 にした長さ $$n$$ の `std::vector<int>` を渡します。`dense` に `true` を指定すると行の平均値を初期化に使います。

初期マッチングの相手を `mate` に書き込み、相手がいない頂点は -1 のままにします。返り値は長さ $$n$$ の `std::vector<int>` です。その各要素を $$p_u$$ とすると、$$p_u \ge 0$$ かつ $$p_u + p_v \ge 2w_{uv}$$ が成り立ち、マッチングに含まれる辺では等号が成り立ちます。相手がいない頂点で $$p_u > 0$$ のときは、最適性を保証するために追加の探索が必要です。

時間計算量は $$O(n^3)$$、入力行列を除く追加空間は $$O(n)$$ です。

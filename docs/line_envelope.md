---
title: 初期直線集合の最小値（補助部品）
documentation_of: //components/line_envelope.hpp
library_category: components/data_structure
---

あらかじめ分かっている直線集合について、各座標での最小値を一括で求めます。追加の直線だけを [Li Chao Tree](li_chao_tree.md) で管理し、両者の小さい方を取ることができます。

`li_chao_detail::initial_minima(lines, xs)` は、直線の列 `std::vector<std::pair<std::int32_t, std::int64_t>>` と昇順の座標列 `std::vector<std::int64_t>` を受け取ります。各組 `(a,b)` は直線 $$ax+b$$ を表します。返り値は `xs` と同じ順の最小値の列 `std::vector<std::int64_t>` です。

直線や座標は重複しても構いません。`xs` が空なら空列を返します。それ以外のときは直線が 1 本以上必要です。全ての直線と座標の組について、積と和が `std::int64_t` に収まるようにしてください。

直線数を $$N$$、座標数を $$Q$$ とし、固定幅整数の演算を定数時間とします。傾きの基数ソートと下側包絡線の走査を含め、時間・返り値を含む追加空間はともに $$O(N+Q)$$ です。呼び出し後に共有する表はありません。

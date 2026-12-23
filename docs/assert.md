---
title: 結合時の assert の読み込み
documentation_of: //components/assert.hpp
library_category: components/util
---

ライブラリ内部で標準の `assert` マクロを使うためのヘッダーです。利用者が個別に読み込む必要はありません。

先に `<cassert>` を読み込んでから `#undef assert` した場合、`oj-bundle` が後続の `<cassert>` を重複として省くことがあります。その時点で `assert` が未定義なら、`<assert.h>` から読み込みます。

標準の `assert` と同じく、`NDEBUG` が定義されている場合は検査式を評価しません。ヘッダーの読み込み自体に実行時の処理や追加の記憶領域はありません。

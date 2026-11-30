# homework

高中與大學的程式作業、競程題解和課程筆記。每題各自編譯或執行。

- `highschool/` 收錄高中練習與 APCS 題目。
- `colledge/CPS/` 依主題收錄競程練習，例如前綴和、圖論與線段樹。
- `colledge/` 的其他子目錄按課程分類，包含程式設計、演算法、圖學及數位邏輯。

## 跑一道 C++ 題目

在裝有 GNU g++ 的終端機進入專案根目錄。以下範例會計算總和等於指定值的連續子陣列數量。

```sh
mkdir -p build
g++ -std=c++17 -O2 colledge/CPS/Prefix_Sum/A.cpp -o build/prefix-sum
printf '5 3\n1 2 1 2 3\n' | ./build/prefix-sum
```

第一行指定 5 個數字、目標總和 3，第二行是數列。預期輸出為 `4`。

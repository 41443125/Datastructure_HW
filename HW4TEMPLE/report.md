# 41443125

作業四

姓名：姜宥康　班級：資工二甲
## 解題說明

本題實作整數稀疏矩陣，使用兩條帶有 header 的環狀鏈結串列保存非零項，提供輸入輸出、拷貝建構、賦值、加法、減法、乘法及轉置。

一個 m × n 的矩陣有 mn 個位置。若其中只有 a 個非零項，依序保存這 a 項的座標和值，就可以還原原來的矩陣。第 6 題與第 8 題共用 `Matrix`，同一個非零項可以從列鏈和欄鏈兩個方向走訪。

例如 A、B 分別為

```text
A           B
1 2 3       1 0 3
4 5 6       0 5 0
7 8 9       7 0 9
```

A 有九項，B 有五項。計算 A − B 時，兩個矩陣在四個角和中心的值都相同，這五個位置相減後為零，只保存其餘四項。

```text
A + B          A - B
 2  2  6       0 2 0
 4 10  6       4 0 6
14  8 18       0 8 0

A × B           A 的轉置
22 10  30       1 4 7
46 25  66       2 5 8
70 40 102       3 6 9
```

乘積第一列第一欄為 `1 × 1 + 3 × 7 = 22`。B 的第一欄只有兩個非零項，所以這個位置只做兩次乘法。

### 輸入限制

每個矩陣的檔案格式如下。第一行是維度，接下來每行一個三元組，讀到檔尾。

```text
列數 欄數
row col value
row col value
...
```

**表 1　稀疏矩陣輸入與運算限制**

| 欄位 | 規定 |
| --- | --- |
| 列數、欄數 | 各為 1 到 100,000 的整數，可輸入非方陣 |
| 座標 | 從 0 起算，`0 ≤ row < 列數`，`0 ≤ col < 欄數` |
| 座標順序 | 按列號遞增，同一列內按欄號嚴格遞增，每個座標只出現一次 |
| 項數 | 每個輸入矩陣及結果矩陣最多 1,000,000 個非零項 |
| 元素值 | 有號 64 位元整數，範圍為 −9,223,372,036,854,775,808 到 9,223,372,036,854,775,807，乘積與中間累加值同樣適用 |
| 零值 | 可以輸入，檢查座標順序後略過。檔案只有維度時表示全零矩陣 |
| 加減法 | A、B 的列數及欄數分別相同 |
| 乘法 | A 的欄數等於 B 的列數 |
| 操作順序 | 先輸入或載入矩陣，計算出 C 後才能顯示、複製或儲存 C |
| 執行方式 | 回收池與運算暫存陣列共用，採單執行緒 |

以上面的 B 為例，鍵盤輸入時直接給出所有數值。

```text
3 3
1 0 3
0 5 0
7 0 9
```

同一個矩陣存成三元組檔案 `B.dat` 時，內容如下。

```text
3 3
0 0 1
0 2 3
1 1 5
2 0 7
2 2 9
```

鍵盤讀到非零值時，將列號、欄號和值寫入 `stringstream`，再交給 `operator>>`。檔案輸入直接傳入 `ifstream`。兩種方式都先建立暫存矩陣，讀取成功才替換原值。輸出檔案使用 `operator<<`，畫面顯示使用 `display()`。

### 環狀串列與 header

`val` 保存位置和值，`link` 保存下一個節點的索引。`link[0]` 和 `link[1]` 分別指向列鏈和欄鏈的第一項。`val[2]` 和 `val[3]` 保存矩陣的列數和欄數。資料節點從索引 4 開始，每一項在兩個陣列中各占兩格。

```text
val[p]       = row × cols + col
val[p + 1]   = value
link[p]      = rowLink
link[p + 1]  = colLink
```

用 A 的數值標示節點，兩條串列的走訪順序如下。

```text
Row List       header -> 1 -> 2 -> 3 -> 4 -> 5 -> 6 -> 7 -> 8 -> 9 -> header
Column List    header -> 1 -> 4 -> 7 -> 2 -> 5 -> 8 -> 3 -> 6 -> 9 -> header
```

換成 B，省略四個零值後，陣列實際保存的內容如下。

```text
節點索引 p     4    6    8   10   12
位置           0    2    4    6    8
數值           1    3    5    7    9
rowLink        6    8   10   12    0
colLink       10   12    6    8    0

Row List       0 -> 4 ->  6 -> 8 -> 10 -> 12 -> 0
Column List    0 -> 4 -> 10 -> 8 ->  6 -> 12 -> 0
```

例如數值 7 在 B 的第 2 列第 0 欄，位置為 `2 × 3 + 0 = 6`。它是第四個非零項，所以節點索引是 10。由 `link[10]` 走到索引 12 會讀到 9，由 `link[11]` 走到索引 8 會讀到 5。

`append` 每次從 `limit` 開始寫入，寫完後把 `limit` 增加 2。列鏈的上一項通常就在 `p - 2`。第一項的前面是維度節點，這時直接改 `link[0]`。空矩陣的兩條鏈都指回 header，非零項數為 `(limit - 4) / 2`。

`connect` 先讓每一欄各自成環。以 B 的第 0 欄為例，加入節點 4 時讓它指向自己，加入節點 10 時再接成 `4 -> 10 -> 4`。只要記住尾端 `tail[0] = 10`，就能透過 `link[11]` 找到首項 4。最後按欄號串接各個小環，最後一欄的尾端接回 header。

### Available List 與複製

本題用 `Pool` 保存閒置的 `val` 和 `link`。兩個陣列一起取得、一起歸還，讓每個矩陣的資料節點保持連續。建立矩陣時先依總格數選擇容量，再取用同級的閒置陣列。池空時才呼叫 `new[]`。

解構時每級最多保留四對陣列，多出的直接釋放。程式結束時，池的解構子會釋放還留在裡面的陣列。

拷貝建構先取得自己的陣列，再複製 `[0, limit)`。兩個矩陣的首項都從 4 開始，拷貝過去的鏈結索引可以直接使用。一般賦值先檢查自我賦值，再建立副本並交換內容。像 `c = a + b` 這種右側為暫時物件的情況，直接交換兩個陣列位址與 `limit`。

### 加減、乘法與轉置

加減法共用 `merge`。兩個矩陣的欄數相同，所以直接比較 `row × cols + col` 就可以決定哪一項先放入結果。位置相同就相加或相減，抵消成零的項目由 `append` 略過。

乘法先用 `start` 記錄 B 每一列的起點。對 A 的一項 `A[i, r]`，從 `start[r]` 走到 `start[r + 1]` 以前，將 `A[i, r] × B[r, j]` 累加到 `sum[j]`。同一列第一次碰到欄號 j 時才把這一格清為零，並將 j 記入 `used`。算完一列後只排序這次碰到的欄號。

轉置由 `link[1]` 開始走訪欄鏈。原本先按欄、再按列的順序，交換座標後剛好就是新矩陣的列順序。將各項依序加入後，再建立轉置矩陣的欄鏈。

### 數值檢查與寫法

位置使用 `long long`。當矩陣大小為 100,000 × 100,000，最後一格的位置是 9,999,999,999，所以程式從乘法開始就用 `1LL * row * cols + col` 計算。

加減乘分別使用 GCC 的 `__builtin_add_overflow`、`__builtin_sub_overflow` 和 `__builtin_mul_overflow`。例如計算 `0 - y` 時，若 y 恰好是 `long long` 的最小值，結果會超出上限。這種情況和一般相減走同一個檢查。

本版使用 `using namespace std;`，類別名稱沿用 `Matrix`，函式及變數採小駝峰。三元組格式錯誤時設定 `failbit`，主程式統一輸出 `Error` 並回到選單。

## 程式實作

以下節選 `main.cpp` 中的 `Matrix` 類別及輸入運算子。選單操作放在 `main()`，測試程式另外存放。

```cpp
#pragma GCC optimize("O3")
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
using namespace std;
class Matrix {
public:
    static constexpr int maxDim = 100000, maxTerms = 1000000;
private:
    static constexpr int capacity[] = {4096, 65536, maxTerms};
    // 每組保留最多四對閒置陣列。只回收整塊，不改變節點順序。
    struct Pool {
        long long* values[4];
        int* links[4];
        int count = 0;
        ~Pool() {
            for (int i = 0; i < count; i++) {
                delete[] values[i];
                delete[] links[i];
            }
        }
    };
    static Pool pools[3];
    long long* val;
    int* link;
    int limit = 4;
    // 0、1 是共同表頭，2、3 是維度節點，資料節點從 4 開始。
    int rows() const { return int(val[2]); }
    int cols() const { return int(val[3]); }
    static int tier(long long size) {
        return (size > capacity[0]) + (size > capacity[1]);
    }
    void exchange(Matrix& b) {
        swap(val, b.val);
        swap(link, b.link);
        swap(limit, b.limit);
    }
    void append(long long pos, long long value) {
        if (!value)
            return;
        if (limit == 2 * maxTerms + 4)
            throw 1;
        int p = limit;
        val[p] = pos;
        val[p + 1] = value;
        link[p == 4 ? 0 : p - 2] = p;
        link[p] = 0;
        limit += 2;
    }
    // 依欄分組。每欄只記尾端，尾端的下一個就是首項。
    void connect() {
        if (limit == 4)
            return;
        static int tail[maxDim];
        fill_n(tail, cols(), 0);
        for (int p = 4; p < limit; p += 2) {
            int& q = tail[val[p] % cols()];
            link[p + 1] = q ? link[q + 1] : p;
            if (q)
                link[q + 1] = p;
            q = p;
        }
        int last = 0;
        for (int j = 0; j < cols(); j++) {
            if (tail[j]) {
                link[last + 1] = link[tail[j] + 1];
                last = tail[j];
            }
        }
        link[last + 1] = 0;
    }
    Matrix merge(const Matrix& b, bool subtract) const {
        if (rows() != b.rows() || cols() != b.cols())
            throw 1;
        Matrix c(rows(), cols());
        int p = 4, q = 4;
        while (p < limit || q < b.limit) {
            if (q == b.limit || (p < limit && val[p] < b.val[q])) {
                c.append(val[p], val[p + 1]);
                p += 2;
                continue;
            }
            long long x = 0, y = b.val[q + 1], result;
            if (p < limit && val[p] == b.val[q]) {
                x = val[p + 1];
                p += 2;
            }
            if (subtract ? __builtin_sub_overflow(x, y, &result)
                         : __builtin_add_overflow(x, y, &result))
                throw 1;
            c.append(b.val[q], result);
            q += 2;
        }
        c.connect();
        return c;
    }
public:
    Matrix(int m = 1, int n = 1) {
        if (m < 1 || n < 1 || m > maxDim || n > maxDim)
            throw 1;
        int level = tier(1LL * m * n);
        Pool& pool = pools[level];
        if (pool.count) {
            int i = --pool.count;
            val = pool.values[i];
            link = pool.links[i];
        } else {
            int length = 4 + 2 * capacity[level];
            val = new long long[length];
            try {
                link = new int[length];
            } catch (...) {
                delete[] val;
                throw;
            }
        }
        val[0] = val[1] = 0;
        val[2] = m;
        val[3] = n;
        fill_n(link, 4, 0);
    }
    Matrix(const Matrix& a) : Matrix(a.rows(), a.cols()) {
        limit = a.limit;
        copy_n(a.val, limit, val);
        copy_n(a.link, limit, link);
    }
    ~Matrix() {
        Pool& pool = pools[tier(val[2] * val[3])];
        if (pool.count < 4) {
            pool.values[pool.count] = val;
            pool.links[pool.count++] = link;
        } else {
            delete[] val;
            delete[] link;
        }
    }
    Matrix& operator=(const Matrix& b) {
        if (this != &b) {
            Matrix copy(b);
            exchange(copy);
        }
        return *this;
    }
    Matrix& operator=(Matrix&& b) noexcept {
        exchange(b);
        return *this;
    }
    Matrix operator+(const Matrix& b) const { return merge(b, false); }
    Matrix operator-(const Matrix& b) const { return merge(b, true); }
    Matrix operator*(const Matrix& b) const {
        if (cols() != b.rows())
            throw 1;
        Matrix c(rows(), b.cols());
        if (limit == 4 || b.limit == 4)
            return c;
        // 共用固定工作區。只累加 A(i,k) 與 B 第 k 列的非零項。
        static int start[maxDim + 1], used[maxDim], mark[maxDim];
        static long long sum[maxDim];
        int q = 4;
        for (int k = 0; k <= b.rows(); k++) {
            while (q < b.limit && b.val[q] < 1LL * k * b.cols())
                q += 2;
            start[k] = q;
        }
        fill_n(mark, b.cols(), -1);
        int p = 4;
        while (p < limit) {
            int i = int(val[p] / cols()), count = 0;
            while (p < limit && val[p] / cols() == i) {
                int k = int(val[p] % cols());
                for (int s = start[k]; s < start[k + 1]; s += 2) {
                    int j = int(b.val[s] % b.cols());
                    if (mark[j] != i) {
                        mark[j] = i;
                        used[count++] = j;
                        sum[j] = 0;
                    }
                    long long product;
                    if (__builtin_mul_overflow(val[p + 1], b.val[s + 1], &product) ||
                        __builtin_add_overflow(sum[j], product, &sum[j]))
                        throw 1;
                }
                p += 2;
            }
            sort(used, used + count);
            for (int t = 0; t < count; t++) {
                int j = used[t];
                c.append(1LL * i * b.cols() + j, sum[j]);
            }
        }
        c.connect();
        return c;
    }
    Matrix transpose() const {
        Matrix c(cols(), rows());
        for (int p = link[1]; p; p = link[p + 1])
            c.append(val[p] % cols() * rows() + val[p] / cols(), val[p + 1]);
        c.connect();
        return c;
    }
    void display(ostream& out = cout) const {
        int p = 4;
        for (long long i = 0; i < val[2] * val[3]; i++) {
            if (p < limit && val[p] == i) {
                out << val[p + 1];
                p += 2;
            } else
                out << 0;
            out << ((i + 1) % cols() ? ' ' : '\n');
        }
    }
    friend ostream& operator<<(ostream& out, const Matrix& a) {
        out << a.rows() << ' ' << a.cols() << '\n';
        for (int p = a.link[0]; p; p = a.link[p])
            out << a.val[p] / a.cols() << ' ' << a.val[p] % a.cols()
                << ' ' << a.val[p + 1] << '\n';
        return out;
    }
    friend istream& operator>>(istream& in, Matrix& a);
};
Matrix::Pool Matrix::pools[3];
istream& operator>>(istream& in, Matrix& a) {
    string line;
    istringstream field;
    int m, n, i, j;
    long long value, last = -1;
    char extra;
    auto fail = [&]() -> istream& {
        in.setstate(ios::failbit);
        return in;
    };
    if (!getline(in >> ws, line))
        return fail();
    field.str(line);
    if (!(field >> m >> n) || field >> extra ||
        m < 1 || m > Matrix::maxDim || n < 1 || n > Matrix::maxDim)
        return fail();
    Matrix b(m, n);
    while (getline(in, line)) {
        field.clear();
        field.str(line);
        if ((field >> ws).eof())
            continue;
        if (!(field >> i >> j >> value) || field >> extra ||
            i < 0 || j < 0 || i >= m || j >= n)
            return fail();
        long long pos = 1LL * i * n + j;
        if (pos <= last || (value && b.limit == 2 * Matrix::maxTerms + 4))
            return fail();
        b.append(pos, value);
        last = pos;
    }
    if (in.bad() || !in.eof())
        return fail();
    in.clear(ios::eofbit);
    b.connect();
    a.exchange(b);
    return in;
}
```

## 效能分析

### 複雜度符號定義

矩陣的列數、欄數和非零項數分開計算。以乘法 `C = A × B` 為例，A 有 m 列、n 欄，B 有 n 列、k 欄，乘積 C 有 m 列、k 欄。加減法則要求 A、B 和結果 C 同為 m × n。以下索引均從 0 起算。

| 符號 | 定義 | 以開頭的 A × B 為例 |
| --- | --- | --- |
| `m` | A 的列數，也是乘積 C 的列數 | 3 |
| `n` | A 的欄數。做乘法時也等於 B 的列數 | 3 |
| `k` | 乘法中 B 的欄數，也是乘積 C 的欄數 | 3 |
| `a` | A 的非零項數。分析單一矩陣時，指該矩陣的非零項數 | 9 |
| `b` | B 的非零項總數 | 5 |
| `c` | 結果 C 最後保存的非零項數，已扣除運算後抵消為零的項 | 乘積為 9，若改算 A − B 則為 4 |
| `i` | A 和乘積 C 的列索引，`0 ≤ i < m` | 第一列為 0 |
| `r` | 相乘時配對的索引，代表 A 的欄號和 B 的列號，`0 ≤ r < n` | `A[0,2]` 配對 B 的第 2 列 |
| `j` | B 和乘積 C 的欄索引，`0 ≤ j < k` | 第一欄為 0 |
| `b[r]` | B 第 r 列的非零項數。所有列的 `b[r]` 相加就是 b | 依序為 2、1、2 |
| `P` | 乘法實際執行的純量乘法總次數，每一對參與運算的非零項算一次 | 15 次 |
| `u[i]` | 計算 C 第 i 列時，曾經累加過的不同欄號數。同一欄只算一次，最後抵消為零仍計入 | 依序為 3、3、3 |
| `L` | `operator>>` 讀入一個矩陣的文字總長度，包含維度、數字、空白及換行字元 | 依三元組檔案的字元數計算 |
| `S` | 一對 `val`、`link` 陣列可以容納的非零項數，由矩陣總格數決定 | A、B、C 各選用 4,096 項的區塊 |

效能測試另用 `d` 表示每一列固定的非零項數，`t` 表示其中一項的編號，從 0 到 d − 1。這組測資每個矩陣有 256 列，因此 `a = b = 256 × d`。

以下 `Σᵢ` 表示將第 0 列到第 m − 1 列的成本相加。對數項來自各列的欄號排序。表中的 `k` 是乘積的欄數，對應程式裡的 `b.cols()`。乘法內圈的區域變數 `int k` 則是當前 A 元素的欄號，以下用 `r` 表示，方便區分。

### 時間複雜度

**表 2　主要操作的時間複雜度**

| 操作 | 時間上界 | 說明 |
| --- | --- | --- |
| `append` | `O(1)` | 一次寫入一項並接上列鏈 |
| `connect` | `O(a + n)` | 處理 a 個非零項，初始化及串接 n 個欄尾。全零矩陣直接返回 |
| `operator>>` | `O(L + n)` | 逐行解析長度為 L 的輸入，再建立欄鏈 |
| `operator<<` | `O(a + 1)` | 輸出維度及 a 筆三元組 |
| 拷貝建構 | `O(a + 1)` | 複製來源的 a 個非零項、表頭及維度 |
| 拷貝賦值 | `O(a + 1)` | 先複製來源再交換，自我賦值為 O(1) |
| 移動賦值、解構回收 | `O(1)` | 交換陣列所有權或整對回收 |
| 加法、減法 | `O(a + b + n)` | 各掃描 A、B 一次，至多產生 a + b 項，再處理結果的 n 欄 |
| 乘法 | `O(n + k + a + b + P + Σᵢ u[i] log(u[i] + 1))` | 建立右矩陣的列起點、累加非零乘積、逐列排序及重建欄鏈 |
| 轉置 | `O(a + m)` | 依欄鏈走訪 a 項。轉置後有 m 欄，因此按 m 個欄尾串接 |
| `display` | `O(m × n)` | 顯示 m 列、n 欄的所有元素，包含零值 |

乘法先掃過 B 的 n 列及 b 個非零項，建立 `start`，需要 `O(n + b)`。將 k 個欄位的標記初始化需要 `O(k)`。接著依序讀取 A 的 a 個非零項。每讀到一項 `A[i,r]`，就要處理 B 第 r 列的 `b[r]` 個非零項。

```text
P = Σ b[r]                       對 A 中每個非零位置 (i, r) 各加一次
逐列排序成本 = Σᵢ u[i] log(u[i] + 1)
```

因此掃描 A 和累加乘積的成本為 `O(a + P)`。每列只排序 `used` 中的 `u[i]` 個欄號。結果的欄鏈需要 `O(c + k)`，而每個非零結果至少來自一次乘法，所以 `c ≤ P`，合併後得到表 2 的上界。

以開頭的 A × B 為例，A 每一列有三項，分別配對 B 的第 0、1、2 列，因此每列做 `2 + 1 + 2 = 5` 次乘法。三列合計 `P = 3 × 5 = 15`。每列只碰到 0、1、2 三個欄號，所以 `u[0] = u[1] = u[2] = 3`。

### 空間複雜度

每項使用兩個 `long long` 和兩個 `int`，共 24 bytes。header 與維度節點占 48 bytes。若已使用 a 項，資料占用 `24a + 48` bytes。若陣列容量是 S，實際配置量則為 `24S + 48` bytes。

三個容量等級分別為 4,096、65,536 和 1,000,000 項，每對陣列約占 96 KiB、1.50 MiB 和 22.89 MiB。三個池各保留四對時，閒置陣列共占約 97.93 MiB。

欄鏈建立時使用 n 個欄尾索引。乘法使用 n + 1 個列起點及 k 個欄位的標記、欄號和累加值，輔助空間為 `O(n + k)`。這些工作陣列依維度上限固定配置，合計約 2.29 MiB。

### O0 與 O3 基準測試方案

提交版 `main.cpp` 使用 `#pragma GCC optimize("O3")`。基準測試使用獨立的測試程式，矩陣核心不固定最佳化等級，測資與 Available List 保持相同，編譯時只切換 `-O0` 與 `-O3`。陣列配置次數由另外一份測試程式記錄。

#### 暖機、校準與正式量測

1. **建立輸入**　建立兩個 256 × 256 的矩陣 A、B 及目的物件 C。每列有 d 項，d 分別為 1 和 4。令 t 為同一列中非零項的編號，`0 ≤ t < d`。第 i 列中第 t 項的值為 t + 1，A 的欄號為 `(i + t) mod 256`，B 的欄號為 `(i + d × t) mod 256`。
2. **暖機與校準**　對同一組輸入執行 1、2、4、8……次操作，直到一整批至少花費 100 ms。校準期間建立及回收結果矩陣，讓正式量測可以取用已歸還的區塊。
3. **正式量測**　沿用最後一次校準的迭代數，再執行一批，記下 `iterations` 和 `ticks`。每個版本依自己的執行時間決定迭代數。
4. **重複取樣**　每個案例每版量 9 批，每批啟動新程序。兩個版本交替先後順序，下一個案例也交換起跑版本。

#### 計時內包含哪些工作

- `add`、`sub`、`mul`、`transpose`、`copy` 包含建立結果、指定操作、呼叫 `consume` 以及結果解構回收。
- `assign` 包含 `c = a`、回收原本的內容及呼叫 `consume`。

輸入矩陣在計時前建立。`consume` 放在獨立的編譯單元，兩個版本都關閉 LTO。

#### 結果如何換算與比較

本機 `CLOCKS_PER_SEC = 1000`，一個 tick 為 1 ms。將每批時間除以該批迭代數，得到每次操作的平均時間。

```text
ns/op = ticks × 1,000,000,000 / (CLOCKS_PER_SEC × iterations)
```

將同一個案例的九筆平均值由小排到大，取第 5 筆為中位數，第 7 筆減第 3 筆為四分位距（IQR）。最後一欄用 O0 中位數除以 O3 中位數。

<!-- BENCHMARK_RESULTS -->

**表 3　執行環境與基準測試設定**

| 項目 | 本次設定 |
| --- | --- |
| IDE／編譯器／標準 | CLion 2026.2.2 內附 MinGW GCC 15.2.0，C++17 |
| CPU | 13th Gen Intel Core i7-13700 |
| OS | Windows 11，10.0.22621 |
| 固定條件 | 區塊池開啟，`-DNDEBUG -g0 -fno-lto` |
| 測資與規模 | 每個輸入矩陣有 256 或 1,024 項 |
| 樣本 | 8 個案例，每版每案例 9 批，共 144 批 |
| 正式批次 | 97 至 197 ticks，每 tick 為 1 ms |

**表 4　雙環狀鏈結串列稀疏矩陣的 -O0／-O3 基準測試結果**

| 操作 | 每個輸入的非零項數 | O0 中位數（ns/op） | O3 中位數（ns/op） | O0 IQR（ns/op） | O3 IQR（ns/op） | O0／O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| add | 256 | 2,731.3 | 907.9 | 30.5 | 30.5 | 3.008 |
| add | 1,024 | 15,625.0 | 6,347.7 | 0.0 | 244.1 | 2.462 |
| sub | 1,024 | 14,404.3 | 5,584.7 | 244.1 | 91.6 | 2.579 |
| mul | 256 | 7,995.6 | 2,853.4 | 122.1 | 15.3 | 2.802 |
| mul | 1,024 | 89,843.8 | 28,320.3 | 1,953.1 | 488.3 | 3.172 |
| transpose | 1,024 | 9,460.4 | 4,272.5 | 183.1 | 61.0 | 2.214 |
| copy | 1,024 | 299.5 | 280.4 | 5.7 | 5.7 | 1.068 |
| assign | 1,024 | 360.5 | 347.1 | 13.4 | 5.7 | 1.038 |

以 add、每個輸入 256 項的第 1 批為例，O0 執行 65,536 次用了 179 ticks，換算為 2,731.3 ns/op。O3 執行 131,072 次用了 119 ticks，換算為 907.9 ns/op。

本次 8 個案例的 O3 中位數都較低，O0／O3 比值介於 1.038 到 3.172。差距最大的是每個輸入有 1,024 項的乘法，差距最小的是賦值。各批迭代次數與 ticks 保存於 `timings.md`。

<!-- END_BENCHMARK_RESULTS -->

## 測試與驗證

測資與預期結果放在 `tsetcase`。`.in` 是可以直接送進選單的輸入，`.out` 保存對應的矩陣或 `Error`，`.dat` 則是由選單 3、4 載入的三元組檔案。

**表 5　正確性測資分布**

| 類別 | 組數 | 測試內容 |
| --- | ---: | --- |
| 固定操作（`fixed`） | 12 | 加減乘、轉置、複製、全零、錯誤恢復與檔案輸入 |
| 錯誤輸入（`invalid`） | 12 | 維度、欄位、座標順序與整數範圍 |
| 容量邊界（`boundary`） | 6 | 長度 64、65、256、257、1,000、1,001 的欄向量外積 |
| 大型稀疏矩陣（`huge.dat`） | 1 | 100,000 × 100,000，只存兩項 |
| 隨機參考（`random`） | 10,000 | 100 批，每批 100 組，每組四種矩陣運算 |
| **合計** | **10,031** | **全部通過** |

**表 6　代表性正確性測試案例**

| 代表案例 | 輸入或操作 | 預期與實際結果 |
| --- | --- | --- |
| 基本加法 | 開頭的 A + B | 第一列為 `2 2 6`，九項均符合預期 |
| 基本減法 | A − B | 只保留 2、4、6、8 四項，通過 |
| 基本乘法 | A × B | 第一列為 `22 10 30`，與 `AB.dat` 相同 |
| 非方陣乘法 | 2 × 3 乘 3 × 2（`02_rectangular.in`） | 兩列為 `16 0` 和 `0 15`，通過 |
| 轉置 | A 的轉置、單列矩陣轉置 | 第一列為 `1 4 7`，單列轉為單欄，通過 |
| 完全抵消 | A − A | 保留維度，兩條鏈都指回 header，通過 |
| 深拷貝與賦值 | 複製後覆寫原物件、自我及連鎖賦值 | 副本仍保留原值，通過 |
| 不合法輸入 | 連續讀取 12 個錯誤檔案（`check_all.in`） | 每次輸出 `Error`，原矩陣仍為 7 |
| 整數邊界 | 最小值乘 1、最大值加 1、乘積與累加超界 | 最小值乘 1 保持原值，其餘超界操作回報 `Error` |
| 容量上限 | 長度 1,000 和 1,001 的全 1 欄向量分別乘自己的轉置 | 1,000,000 項成功，1,002,001 項觸發容量限制 |
| 大型矩陣 | 稀疏矩陣平方（`huge_squared.dat`） | 兩個非零值為 6 和 9，轉置兩次還原 |
| 隨機參考 | `mt19937`，seed 為 20261229 | 40,000 個矩陣運算結果全部相符 |

O0 和 O3 都通過固定、隨機與容量測試。每組隨機測資先產生同尺寸的 A、B，再產生可以和 A 相乘的 D。用一般二維陣列分別計算 A + B、A − B、A 的轉置和 A × D，逐格比對結果。選單版另外讀入全部 100 批測資，輸出與預期答案一致。

檢查串列時，從 `link[0]` 和 `link[1]` 各走一次。途中確認索引有效、元素值非零、座標順序正確，走完指定項數必須剛好回到 header。

配置測試用 3 × 3 對角矩陣暖機，再依序執行 `c = a * b`、`c = a + b`、`c = c.transpose()` 和 `c = c - b` 各一萬次。這 **40,000 次操作新增的陣列配置次數為 0**。完整配置檢查記錄到 20,042 次配置及 20,042 次釋放，陣列前後的保護值均完整。

### 編譯環境與執行方式

本次使用 CLion 2026.2.2 內附的 MinGW GCC 15.2.0，語言標準為 C++17。

**表 7　提交內容與用途**

| 名稱 | 內容 | 用途 |
| --- | --- | --- |
| `SRC` | `main.cpp` | 矩陣實作與選單，使用 GCC 的 O3 最佳化 |
| `tsetcase` | `fixed`、`invalid`、`random`、`boundary`、`benchmark` | 測試輸入、預期答案和效能紀錄 |
| `report.md` | 作業報告 | 解題說明、程式節選、複雜度與測試結果 |

在 `report.md` 所在的資料夾開啟 PowerShell，編譯後切換到 `tsetcase` 再啟動程式。

```powershell
g++ -std=c++17 -O3 -Wall -Wextra -Wpedantic SRC/main.cpp -o matrix.exe
Set-Location .\tsetcase
..\matrix.exe
```

將 `01_example.in` 的內容貼進執行視窗，程式會依序顯示加法、減法、乘法及兩個矩陣的轉置。比對 `01_example.out` 時只看矩陣內容，略過選單及輸入提示。

`10_files.in` 和 `check_all.in` 使用相對路徑讀取 `fixed`、`invalid` 內的檔案。使用 CLion 時，將工作目錄設為 `tsetcase`，即可讀取這兩組測資指定的檔案。

## 申論

這題在實作時比較容易弄混的是矩陣的位置和節點的索引。例如 B 的數值 7 在原矩陣的位置為 6，但它在陣列的索引是 10。比較兩個矩陣的項目時要看 `val[p]`，走訪同一條串列時才看 `link[p]`。如果剛好拿每一格都有值的矩陣測試，兩邊的項目會一一對上，所以我另外用了中間帶有零值的 B 來檢查。

建立欄鏈時，每欄先接成小環，尾端的下一項就是首項。因此每欄只要保留一個 `tail` 索引。若 A 有 a 個非零項、n 欄，插入這些項需要 O(a)，合併各欄需要 O(n)。兩者加起來是 O(a + n)。在 100,000 × 100,000 的大型測資中，a 只有 2，n 卻有 100,000，主要的工作就落在處理欄尾陣列。

轉置的公式裡會出現 m，是因為原矩陣的 m 列會成為結果的 m 欄。例如 2 × 3 的矩陣轉置後是 3 × 2，程式照原本的欄鏈走完 a 項後，最後只需要接好兩欄。

乘法裡的 P、u[i] 和 c 分別計算乘了幾次、這一列碰到幾個不同欄位，以及最後存了幾項。以下例來看，A 有 1 列 2 欄，B 有 2 列 1 欄，所以 m = 1、n = 2、k = 1，兩個輸入的非零項數 a 和 b 都是 2。

```text
A = [1  1]       B = [ 1]       A × B = [0]
                     [-1]
```

左矩陣有兩項，右矩陣的兩列各有一項，計算時做了 `1 × 1` 和 `1 × (−1)`，所以 P = 2。兩次乘積都累加到第 0 列第 0 欄，`u[0] = 1`。最後相加為零，`append` 略過這一項，因此 c = 0。

效能測試中的 d 是每列的非零項數，兩個輸入矩陣各有 256 列。當 d = 1 時，A 有 256 項，B 每列一項，所以 P = 256。當 d = 4 時，A 有 1,024 項，B 每列四項，所以 P = 4,096。這組測資每列碰到 16 個不同的欄號，`u[i] = 16`。表 4 中兩組 O3 乘法的中位數分別為 2,853.4 和 28,320.3 ns/op。

回收單位改成整組陣列後，容量 S 會影響實際占用的空間。256 × 256 的矩陣剛好可以使用 65,536 項的區塊，257 × 257 就會取得 1,000,000 項的區塊。所以容量測試分別用了 64、65、256、257，檢查剛好用滿和跨到下一級的情況。

## 結論

1. 使用帶有共同 header 的兩條環狀串列完成稀疏矩陣的輸入輸出、拷貝、賦值、加減乘及轉置。
2. 單項尾插為 O(1)，建立 a 個非零項、n 欄的完整雙環為 O(a + n)。
3. 加減法依一維位置合併，乘法依右矩陣的列起點累加，轉置直接使用原本的欄鏈順序。
4. 三級 Available List 以整組陣列回收，暖機後的 40,000 次操作均重用現有區塊。
5. O0 和 O3 均通過正確性測試，8 個效能案例的 O3 執行時間中位數均低於 O0。

## 備註

我把選單和測試程式分開，平常執行只要編譯 `main.cpp`。測資比較多，所以將一萬組隨機資料按編號分成每一百組一個檔案，輸入和答案使用相同檔名，副檔名分別是 `.in` 和 `.out`。如果只想先看一組完整的操作，可以直接用 `01_example.in`，裡面的矩陣就是解題說明用的 A 和 B。


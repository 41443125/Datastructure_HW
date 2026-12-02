# 41443125

作業三

姓名：姜宥康　班級：資工二甲

## 解題說明

本題實作單變數整數係數多項式，使用帶有 header 的環狀鏈結串列保存各項，提供輸入輸出、拷貝建構、賦值、加法、減法、乘法及代入計算。

若多項式表示為：

$$
P(x)=\sum_{i=1}^{m}c_i x^{e_i}
$$

其中 $c_i$ 為整數係數，$e_i$ 為非負整數指數。本實作讓項目按指數遞減排列，係數為零的項不保存。加減法依指數合併，乘法則將係數相乘、指數相加，再合併同次項。

例如：

$$
P(x)=3x^4-2x+5,\qquad Q(x)=2x^3+2x
$$

則：

$$
P(x)+Q(x)=3x^4+2x^3+5
$$

$$
P(x)-Q(x)=3x^4-2x^3-4x+5
$$

$$
P(x)Q(x)=6x^7+6x^5-4x^4+10x^3-4x^2+10x
$$

代入 $x=2$ 時，$P(2)=49$、$Q(2)=20$，乘積的代入結果為 $980$。

### 輸入限制

每個多項式的外部格式為：

```text
項數 係數1 指數1 係數2 指數2 ...
```

**表 1：多項式輸入資料限制**

| 欄位 | 規定 |
| --- | --- |
| 項數 | 非負整數，0 表示零多項式；實際可保存量仍受記憶體限制 |
| 係數 | 整數；模板支援 int、long long，提交主程式使用 long long |
| 指數 | int 範圍內的非負整數，輸入必須嚴格遞減，不接受重複或亂序指數 |
| 代入值 x | float 可以表示的有限數值 |
| 零係數 | 可以輸入，檢查原始指數順序後略過，不保存為資料節點 |

提交程式依序讀取 P、Q、x。以下分成三行是為了方便閱讀，實際讀取以空白分隔，不限制一定要在同一行完成。

```text
3 3 4 -2 1 5 0
2 2 3 2 1
2
```

輸入採暫存物件，確認這個多項式的項目全部合法才替換原值。資料不完整、係數超界、負指數或順序錯誤時，設定 failbit，原物件保留。提交主程式遇到輸入錯誤會結束，沒有互動重試選單。

### 環狀串列與 header

`Term<T>` 保存 coef、exp；`ChainNode<T>` 保存 data、link。多項式使用 `Chain<Term<T>>`，因此每個資料節點實際包含一組係數、指數和下一個節點的指標。

```text
header -> 第一項 -> 第二項 -> ... -> tail
   ^                               |
   +-------------------------------+
```

空串列的 header 指向自己，header 不算一項。`Begin()` 指向第一項，`End()` 指向 header，迭代器比較的是節點位址，沒有另外要求 header 的指數必須設為 -1。

`Chain` 保存 header、tail、size，尾端插入可以直接使用 tail，不需要每次重新從頭走到尾。多項式層透過迭代器讀取各項，鏈結指標由 Chain 管理。

### Available List 與複製

`NodeStorage<T>` 保存該型別的閒置節點。建立節點時先取用 free list，沒有可用節點才呼叫 new。清空或解構時，已知首尾節點即可接回 free list；池本身結束時再逐節點 delete。

池只用於 int、long long 及其 Term。string 等其他型別走直接刪除的路徑，讓其內容在清除時釋放。這個池供單執行緒使用。

拷貝建構會逐項建立自己的節點。賦值先複製到 temporary，再交換內容，temporary 離開作用域時回收舊節點。自我賦值先檢查位址，避免把自己清空；回傳型別保留題目要求的 `const Polynomial&`。

### 加減、乘法與代入

加減法同步走訪兩個遞減排列的串列：指數大的項先加入結果；指數相同就相加或相減，結果為零則略過；一方結束後，處理另一方的剩餘項。

乘法選項數較少的多項式作外圈。外圈的一項與內圈所有項相乘，產生一列已排序的部分積，再利用加法合併到累積結果。除了 mn 次係數相乘，還有逐列合併的成本。

代入使用稀疏 Horner，例如上述 P 可寫為 `(3*x^3-2)*x+5`。指數差由平方求冪計算，中間值使用 double，確認為有限值且在 float 範圍內才回傳 float；很小的結果可能捨入成零。

### 數值檢查與寫法

整數加減乘及取負會在運算前檢查範圍，避免先發生 signed overflow 再判斷。這仍是原生整數版本，中間值超界便回報錯誤，沒有提供大整數功能。

本版使用 `using namespace std;`，一般區域變數不額外標 const；題目要求的唯讀成員函式、拷貝參數及唯讀參照仍保留。錯誤直接以 `throw "訊息";` 回報，最外層使用 `catch (const char* message)`，沒有自訂例外類別、constexpr 或 noexcept。每個 cout 敘述都寫在同一行。

## 程式實作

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
//基本錯誤檢查
void Require(bool condition, const char* message) {
    if (!condition) throw message;
}
void Overflow(bool condition) {
    if (condition) throw "arithmetic overflow";
}
//整數運算與溢位檢查
//先用上下界判斷，再執行加減乘及取負，避免 signed overflow。
//乘法依正負號分支，用除法界線檢查乘積能否保存。
template<class T> T CheckedAdd(T a, T b) {
    T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
    Overflow((b > 0 && a > hi - b) || (b < 0 && a < lo - b));
    return a + b;
}
template<class T> T CheckedSub(T a, T b) {
    T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
    Overflow((b > 0 && a < lo + b) || (b < 0 && a > hi + b));
    return a - b;
}
template<class T> T CheckedNeg(T a) {
    Overflow(a == numeric_limits<T>::min());
    return -a;
}
template<class T> T CheckedMul(T a, T b) {
    if (a == 0 || b == 0) return 0;
    T lo = numeric_limits<T>::min(), hi = numeric_limits<T>::max();
    if (a > 0) {
        if (b > 0) Overflow(a > hi / b);
        else Overflow(b < lo / a);
    } else {
        if (b > 0) Overflow(a < lo / b);
        else Overflow(a < hi / b);
    }
    return a * b;
}
/*
 * 多項式的一項
 * coef 是整數係數，exp 是非負整數指數；零係數不保存。
 */
template<class T> struct Term {
    T coef{};
    int exp{};
    bool operator==(const Term&) const = default;
};
template<class T> class Chain;
template<class T> class ChainIterator;
template<class T> class ChainConstIterator;
//模板型別規則
//多項式只接受 int、long long；這些型別及其 Term 可以重用節點。
//其他 Chain 型別直接刪除節點，讓其持有的資源正常釋放。
template<class T> struct CoefficientRule { enum { supported = false }; };
template<> struct CoefficientRule<int> { enum { supported = true }; };
template<> struct CoefficientRule<long long> { enum { supported = true }; };
template<class T> struct PoolRule { enum { enabled = false }; };
template<> struct PoolRule<int> { enum { enabled = true }; };
template<> struct PoolRule<long long> { enum { enabled = true }; };
template<class T> struct PoolRule<Term<T>> {
    enum { enabled = CoefficientRule<T>::supported };
};
template<class T> class NodeStorage;
//串列節點
//data_ 保存資料，link_ 指向下一個節點；指標操作交給 Chain 和 NodeStorage。
template<class T> class ChainNode {
public:
    ChainNode() = default;
    explicit ChainNode(const T& value, ChainNode* next = nullptr)
        : data_(value), link_(next) {}
private:
    T data_{};
    ChainNode* link_ = nullptr;
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class ChainConstIterator<T>;
    friend class NodeStorage<T>;
};
//Available List：節點取得與回收
//free_ 只保存已退役的節點。Acquire 優先重用，沒有節點時才 new。
//數值節點回收時整段接回；池結束時才逐節點 delete。
template<class T> class NodeStorage {
    using Node = ChainNode<T>;
    Node* free_ = nullptr;
public:
    static NodeStorage& Instance() { static NodeStorage value; return value; }
    NodeStorage() = default;
    NodeStorage(const NodeStorage&) = delete;
    NodeStorage& operator=(const NodeStorage&) = delete;
    ~NodeStorage() {
        while (free_) {
            Node* node = free_;
            free_ = node->link_;
            delete node;
        }
    }
    Node* Acquire(const T& value) {
        if (PoolRule<T>::enabled && free_) {
            Node* node = free_;
            free_ = node->link_;
            node->data_ = value;
            node->link_ = nullptr;
            return node;
        }
        return new Node(value);
    }
    void ReleaseRange(Node* first, Node* last, size_t count) {
        if (PoolRule<T>::enabled) {
            last->link_ = free_;
            free_ = first;
        } else {
            for (size_t i = 0; i < count; ++i) {
                Node* next = first->link_;
                delete first;
                first = next;
            }
        }
    }
};
//可修改的迭代器
//保存目前節點和 header；++ 沿 link_ 前進，End 就是 header。
//走訪時先確認不等於 End，再解參照。
template<class T> class ChainIterator {
    ChainNode<T>* node_ = nullptr;
    ChainNode<T>* header_ = nullptr;
    ChainIterator(ChainNode<T>* node, ChainNode<T>* header)
        : node_(node), header_(header) {}
    friend class Chain<T>;
    friend class ChainConstIterator<T>;
public:
    using value_type = T;
    using pointer = T*;
    using reference = T&;
    ChainIterator() = default;
    T& operator*() const { return node_->data_; }
    T* operator->() const { return &**this; }
    ChainIterator& operator++() {
        node_ = node_->link_; return *this;
    }
    ChainIterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const ChainIterator&) const = default;
    bool operator!=(const ChainIterator& other) const { return !(*this == other); }
};
template<class T> class ChainConstIterator {
    const ChainNode<T>* node_ = nullptr;
    const ChainNode<T>* header_ = nullptr;
    ChainConstIterator(const ChainNode<T>* node, const ChainNode<T>* header)
        : node_(node), header_(header) {}
    friend class Chain<T>;
public:
    using value_type = T;
    using pointer = const T*;
    using reference = const T&;
    ChainConstIterator() = default;
    ChainConstIterator(ChainIterator<T> other)
        : node_(other.node_), header_(other.header_) {}
    const T& operator*() const { return node_->data_; }
    const T* operator->() const { return &**this; }
    ChainConstIterator& operator++() {
        node_ = node_->link_; return *this;
    }
    ChainConstIterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const ChainConstIterator&) const = default;
    bool operator!=(const ChainConstIterator& other) const { return !(*this == other); }
};
template<class T> bool operator==(ChainIterator<T> a, ChainConstIterator<T> b) {
    return ChainConstIterator<T>(a) == b;
}
//帶 header 的環狀鏈結串列
//空串列的 header 指向自己。tail_ 支援 O(1) 尾插，size_ 記錄資料項數。
//每個 Chain 擁有自己的活躍節點；複製時逐項建立，避免共用節點。
template<class T> class Chain {
    using Node = ChainNode<T>;
    using Storage = NodeStorage<T>;
    Node* header_ = nullptr;
    Node* tail_ = nullptr;
    size_t size_ = 0;
public:
    using value_type = T;
    using iterator = ChainIterator<T>;
    using const_iterator = ChainConstIterator<T>;
    Chain() {
        header_ = Storage::Instance().Acquire(T{});
        header_->link_ = header_; tail_ = header_;
    }
    Chain(const Chain& other) : Chain() {
        for (auto it = other.Begin(); it != other.End(); ++it) PushBack(*it);
    }
    //Chain 賦值
    Chain& operator=(const Chain& other) {
        if (this != &other) { Chain temporary(other); Swap(temporary); }
        return *this;
    }
    ~Chain() {
        if (header_) Storage::Instance().ReleaseRange(header_, tail_, size_ + 1);
    }
    void PushBack(const T& value) {
        Overflow(size_ >= numeric_limits<size_t>::max() - 1);
        Node* node = Storage::Instance().Acquire(value);
        node->link_ = header_; tail_->link_ = node; tail_ = node; ++size_;
    }
    //清空資料項
    //先把自己恢復成空串列，再把原資料節點接回 Available List，保留 header。
    void Clear() {
        if (!size_) return;
        Node* first = header_->link_; Node* last = tail_; auto count = size_;
        header_->link_ = header_; tail_ = header_; size_ = 0;
        Storage::Instance().ReleaseRange(first, last, count);
    }
    void Swap(Chain& other) {
        Node* h = header_; header_ = other.header_; other.header_ = h;
        Node* t = tail_; tail_ = other.tail_; other.tail_ = t;
        auto n = size_; size_ = other.size_; other.size_ = n;
    }
    size_t Size() const { return size_; }
    bool Empty() const { return size_ == 0; }
    const T& Back() const { Require(size_ != 0, "Back on empty Chain"); return tail_->data_; }
    iterator Begin() { return iterator(header_->link_, header_); }
    iterator End() { return iterator(header_, header_); }
    const_iterator Begin() const { return const_iterator(header_->link_, header_); }
    const_iterator End() const { return const_iterator(header_, header_); }
    iterator begin() { return Begin(); }
    iterator end() { return End(); }
    const_iterator begin() const { return Begin(); }
    const_iterator end() const { return End(); }
    bool Validate() const {
        if (!header_ || !tail_ || tail_->link_ != header_) return false;
        const Node* p = header_->link_; const Node* last = header_;
        for (size_t i = 0; i < size_; ++i) {
            if (!p || p == header_) return false;
            last = p; p = p->link_;
        }
        return p == header_ && last == tail_;
    }
};

template<class T> class Polynomial;
template<class T> istream& operator>>(istream&, Polynomial<T>&);
//多項式介面與運算
//以 Chain<Term<T>> 保存各項；指數嚴格遞減，零多項式只有 header。
template<class T> class Polynomial {
    static_assert(CoefficientRule<T>::supported, "Use int or long long coefficients");
    Chain<Term<T>> terms_;
    void AppendCanonical(T coef, int exp) {
        Require(exp >= 0, "negative exponent");
        if (!coef) return;
        Require(terms_.Empty() || terms_.Back().exp > exp, "exponents must decrease");
        terms_.PushBack(Term<T>{coef, exp});
    }
    //加法與減法共用的合併流程
    //同步推進兩個迭代器，先取較大指數；同次項相加減，零結果略過。
    Polynomial Merge(const Polynomial& b, bool subtract) const {
        Polynomial result;
        auto a_it = terms_.Begin(), b_it = b.terms_.Begin();
        while (a_it != terms_.End() || b_it != b.terms_.End()) {
            if (b_it == b.terms_.End() || (a_it != terms_.End() && a_it->exp > b_it->exp)) {
                result.AppendCanonical(a_it->coef, a_it->exp); ++a_it;
            } else if (a_it == terms_.End() || b_it->exp > a_it->exp) {
                result.AppendCanonical(subtract ? CheckedNeg(b_it->coef) : b_it->coef, b_it->exp); ++b_it;
            } else {
                T coef = subtract ? CheckedSub(a_it->coef, b_it->coef)
                                        : CheckedAdd(a_it->coef, b_it->coef);
                result.AppendCanonical(coef, a_it->exp); ++a_it; ++b_it;
            }
        }
        return result;
    }
    //平方求冪
    //指數每次除以二，底數平方；只在指數該位為一時乘入結果。
    static double PowInt(double x, unsigned int exponent) {
        double value = 1;
        while (exponent) {
            if (exponent & 1U) { value *= x; Overflow(!isfinite(value)); }
            exponent >>= 1U;
            if (exponent) { x *= x; Overflow(!isfinite(x)); }
        }
        return value;
    }
public:
    using coefficient_type = T;
    using term_type = Term<T>;
    Polynomial() = default;
    explicit Polynomial(const term_type* data, size_t count) {
        Require(count == 0 || data != nullptr, "null term array");
        int previous = 0;
        for (size_t i = 0; i < count; ++i) {
            Require(data[i].exp >= 0 && (i == 0 || previous > data[i].exp), "invalid ordered terms");
            previous = data[i].exp; AppendCanonical(data[i].coef, data[i].exp);
        }
    }
    Polynomial(const Polynomial& other) : terms_(other.terms_) {}
    const Polynomial& operator=(const Polynomial& other) {
        if (this != &other) { Polynomial temporary(other); Swap(temporary); }
        return *this;
    }
    ~Polynomial() = default;
    Polynomial operator+(const Polynomial& b) const { return Merge(b, false); }
    Polynomial operator-(const Polynomial& b) const { return Merge(b, true); }
    //多項式乘法
    //以項數較少的一方作外圈，建立一列部分積，再合併到累積結果。
    Polynomial operator*(const Polynomial& b) const {
        Polynomial accumulator;
        if (IsZero() || b.IsZero()) return accumulator;
        const Polynomial* outer = this; const Polynomial* inner = &b;
        if (TermCount() > b.TermCount()) { outer = &b; inner = this; }
        for (auto& a_term : outer->terms_) {
            Polynomial row;
            for (auto& b_term : inner->terms_) {
                T coef = CheckedMul(a_term.coef, b_term.coef);
                int exp = CheckedAdd(a_term.exp, b_term.exp);
                row.AppendCanonical(coef, exp);
            }
            Polynomial next = accumulator + row;
            accumulator.Swap(next);
        }
        return accumulator;
    }
    //依相鄰指數的差乘上 x 的冪，再加係數；最後補乘最低指數的冪。
    //中間值使用 double，檢查有限範圍後回傳題目要求的 float。
    float Evaluate(float x) const {
        if (!isfinite(x)) throw "Evaluate requires finite x";
        if (IsZero()) return 0;
        auto it = terms_.Begin();
        double value = static_cast<double>(it->coef); int previous = it->exp; ++it;
        for (; it != terms_.End(); ++it) {
            value = value * PowInt(x, static_cast<unsigned int>(previous - it->exp))
                    + static_cast<double>(it->coef);
            Overflow(!isfinite(value)); previous = it->exp;
        }
        value *= PowInt(x, static_cast<unsigned int>(previous));
        Overflow(!isfinite(value) || fabs(value) > numeric_limits<float>::max());
        return static_cast<float>(value);
    }
    size_t TermCount() const { return terms_.Size(); }
    bool IsZero() const { return terms_.Empty(); }
    const Chain<term_type>& Terms() const { return terms_; }
    void Swap(Polynomial& other) { terms_.Swap(other.terms_); }
    bool Validate() const {
        if (!terms_.Validate()) return false;
        bool first = true; int previous = 0;
        for (auto& t : terms_) {
            if (!t.coef || t.exp < 0 || (!first && previous <= t.exp)) return false;
            previous = t.exp; first = false;
        }
        return true;
    }
    template<class U> friend istream& operator>>(istream&, Polynomial<U>&);
};
//多項式輸入
//按項數讀取係數與指數，驗證後才交換暫存物件。
//失敗時設定 failbit，原物件內容保留；只讀取一個多項式的資料。
template<class T> istream& operator>>(istream& is, Polynomial<T>& value) {
    long long count = 0;
    if (!(is >> count)) return is;
    if (count < 0 || static_cast<unsigned long long>(count) > numeric_limits<size_t>::max()) {
        is.setstate(ios::failbit); return is;
    }
    Polynomial<T> temporary; int previous = 0;
    for (long long i = 0; i < count; ++i) {
        long long coef = 0, exp = 0;
        if (!(is >> coef >> exp)) return is;
        if (coef < numeric_limits<T>::min() || coef > numeric_limits<T>::max()
            || exp < 0 || exp > numeric_limits<int>::max() || (i != 0 && previous <= exp)) {
            is.setstate(ios::failbit); return is;
        }
        previous = static_cast<int>(exp);
        temporary.AppendCanonical(static_cast<T>(coef), previous);
    }
    value.Swap(temporary); return is;
}
//多項式輸出
//輸出項數，再依序輸出係數、指數。
template<class T> ostream& operator<<(ostream& os, const Polynomial<T>& value) {
    os << value.TermCount();
    for (auto& t : value.Terms()) os << ' ' << t.coef << ' ' << t.exp;
    return os;
}
template<class T> ostream& operator<<(ostream& os, Polynomial<T>& value) {
    return os << static_cast<const Polynomial<T>&>(value);
}
//依序讀取 P、Q、x，再輸出原值、加減乘及 P(x)、Q(x)。
int main() {
    try {
        Polynomial<long long> p, q;
        float x;
        if (!(cin >> p >> q >> x)) {
            cout << "Invalid input\n";
            return 1;
        }
        cout << "P = " << p << "\nQ = " << q << "\nP + Q = " << p + q << "\nP - Q = " << p - q << "\nP * Q = " << p * q << "\nP(x) = " << p.Evaluate(x) << "\nQ(x) = " << q.Evaluate(x) << '\n';
        return 0;
    } catch (const char* message) {
        cout << "Error: " << message << '\n';
        return 2;
    } catch (...) {
        cout << "Error: allocation failure\n";
        return 3;
    }
}

## 效能分析

令 m、n 為兩個輸入的非零項數，乘法時令 m≤n；rᵢ 為合併第 i 列後的累積項數，E 為最大指數。係數使用固定寬度原生型別，下表把合法範圍內的單次整數運算視為常數時間。

### 時間複雜度

**表 2：主要操作的時間複雜度**

| 操作 | 時間複雜度 | 說明 |
| --- | --- | --- |
| 尾端插入 | O(1) 指標操作 | 已保存 tail；需要新節點時另有配置成本 |
| 多項式輸入、輸出、深拷貝 | O(n) | 逐項讀寫或複製，不反覆找尾端 |
| 賦值 | O(n) | 複製來源 n 項；舊的數值節點可整段回收 |
| 多項式 Clear／解構回收 | O(1) | 已知首尾節點，接回 Available List |
| 池的最終清理 | O(c) | c 為當時保留的閒置節點數 |
| 加法、減法 | O(m+n) | 同步合併兩個已排序串列 |
| 乘法 | O(mn+Σrᵢ)，最壞 O(m²n) | 產生部分積並逐列合併，m≤n |
| Evaluate | O(k log(E+2)) 上界 | k 為項數，指數差以平方求冪處理 |

表中的 O(1) 回收只適用於本題可池化的數值節點。一般非池化型別仍需逐節點刪除；而節點池最後釋放記憶體的工作也沒有消失。

### 空間複雜度

一個 n 項多項式使用 n 個資料節點及一個 header，因此主要儲存量為 O(n)。加減結果最壞需要 O(m+n) 個節點；乘法同時保存部分積與累積結果，活躍工作空間為 O(n+max rᵢ)，最壞可達 O(mn)。Evaluate 只保存迭代器、指數與累積值，額外空間為 O(1)。

Available List 還會保留用過的節點，實際程序占用記憶體取決於歷來的使用高峰，不能只看目前多項式的項數。

### O0 與 O2 基準測試方案

兩個版本固定使用同一份測試程式、GCC 15.2.0、C++20、相同測資與 Available List，只切換 -O0／-O2。計數器不放入核心，兩版都停用 LTO 與 debug info，沒有額外開啟 march=native 或 fast-math。

#### 暖機、校準與正式量測

每次啟動測試程序依序執行以下階段：

1. **建立輸入**：用 seed 20261111 建立 P、Q 與目的物件。資料生成及檔案輸出不在計時範圍內。
2. **暖機至少 100 ms**：對同一組資料反覆呼叫 RunBatch。需要建立結果的操作會反覆建立、回收節點，讓 Available List 準備好可重用節點；eval 不取得結果節點，暖機只是反覆走訪及求值。同時也降低第一次執行時的指令與快取狀態差異。這段時間完全不列入正式結果。
3. **校準到一批約至少 500 ms**：先做 1 次，再依序加倍成 2、4、8……次，直到整批時間達標。這些校準樣本不保存；目的在於讓一批足夠長，降低 1 ms 計時刻度對短操作的影響。
4. **正式量測**：使用該版本校準後的迭代次數，再量一批並記錄 iterations、elapsed_ticks。O0 與 O2 可以使用不同的迭代次數，因為最後都換算為每次操作的平均時間。
5. **結構檢查後結束**：確認輸入與目的物件仍符合串列規則，再結束程序。池的最終清理不在正式批次內。

正式 suite 對每個案例量 9 批／版本，每批以新程序開始，重新暖機及校準。第 1 批先 O0 再 O2，第 2 批先 O2 再 O0，之後交替；下一個案例也交替先跑的版本。兩個計時程序不會同時執行。

暖機的目標是量測穩定重複使用資料與節點的情境。本次不量冷啟動的第一次配置；100 ms 是選定的暖機政策，也不能保證 CPU 頻率與背景負載完全固定，因此仍保留九批波動範圍。

#### 計時內包含哪些工作

- add、sub、mul、copy、lifecycle：包含結果建立、指定操作、sink 呼叫，以及結果解構／回收。
- assign：包含賦值與舊目的內容的回收。
- eval：包含求值、輸入 escape 與 scalar sink。

#### 結果如何換算與比較

本機 CRT clock 的 CLOCKS_PER_SEC=1000，一個 tick 為 1 ms。每批的平均時間為：

```text
ns/op = elapsed_ticks / CLOCKS_PER_SEC × 1,000,000,000 / iterations
```

ns/op 是長批次除以操作次數後的換算單位，不表示計時器能直接量到奈秒。每個案例把九批平均值排序，取第 5 筆作中位數，第 7 筆減第 3 筆作 IQR。`O0 中位數／O2 中位數` 大於 1 表示這個案例的 O2 較快。

<!-- BENCHMARK_RESULTS -->

**表 3：執行環境與基準測試設定**

| 項目 | 本次設定 |
| --- | --- |
| IDE／編譯器／標準 | CLion 2026.2.2 預設 MinGW GCC 15.2.0，C++20 |
| CPU | 13th Gen Intel(R) Core(TM) i7-13700 |
| OS | Windows-11-10.0.22621-SP0 |
| 固定條件 | Available List ON，無節點計數器，NDEBUG ON，LTO OFF，debug info OFF |
| 測資與規模 | Sparse，11 個案例；n 為每個輸入的項數 |
| 樣本 | 每版每案例 9 批，共 198 批 |
| 實際正式批次 ticks | 520–967；每 tick=1 ms |

校準目標是讓批次約至少 500 ms；正式批次仍會因排程與執行狀態而變化，所以保留原始 ticks，沒有把短批次補成固定時間。本次在互動 Windows 桌面執行，未強制關閉背景應用程式。

**表 4：帶表頭環狀鏈結串列多項式之 -O0／-O2 基準測試結果**

| 操作 | 每個輸入項數 n | O0 中位數（ns/op） | O2 中位數（ns/op） | O0 IQR（ns/op） | O2 IQR（ns/op） | O0／O2 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| add | 16 | 1131.1 | 66.9 | 26.7 | 2.0 | 16.913 |
| add | 256 | 17822.3 | 1098.6 | 122.1 | 17.2 | 16.222 |
| sub | 256 | 18554.7 | 1121.5 | 213.6 | 21.0 | 16.544 |
| mul | 8 | 9552.0 | 702.9 | 137.3 | 7.6 | 13.590 |
| mul | 64 | 1363281.2 | 140625.0 | 11718.8 | 1953.1 | 9.694 |
| copy | 256 | 1998.9 | 545.5 | 15.3 | 13.4 | 3.664 |
| assign | 256 | 2029.4 | 550.3 | 11.4 | 20.0 | 3.688 |
| lifecycle | 16 | 227.5 | 46.4 | 4.5 | 0.5 | 4.905 |
| lifecycle | 256 | 3330.2 | 550.3 | 34.3 | 2.9 | 6.052 |
| eval | 16 | 360.0 | 35.3 | 3.3 | 0.2 | 10.185 |
| eval | 256 | 6172.2 | 688.6 | 30.5 | 7.6 | 8.964 |

以 add、n=256 的第 1 批為例：O0 量 32,768 次，記錄 587 ticks，換算 17913.8 ns/op；O2 量 524,288 次，記錄 591 ticks，換算 1127.2 ns/op。兩版次數不同，是各自校準的結果；比較時使用每次操作的平均時間。

本次 11 個案例有 11 個的 O2 中位數較低，O0／O2 比值介於 3.66–16.91。這些數字適用於本次輸入與暖機政策，不能當作所有多項式的固定加速倍數；未進行統計顯著性檢定。

測試版與提交版的核心相同，但入口、程式碼布局與 sink 呼叫可能影響時間。表 4 描述測試版中的核心批次操作，沒有量測提交版完整輸入、運算、輸出的總時間，也沒有另行量出兩份程式的差距上限。

<!-- END_BENCHMARK_RESULTS -->

## 測試與驗證

測資、預期結果及參數都放在 testcase 的 TXT 檔，交付內容沒有外部測試腳本。

**表 6：代表性正確性測試案例**

| 代表案例 | 輸入或操作 | 預期與實際結果 |
| --- | --- | --- |
| 基本加法 | P=3x⁴−2x+5，Q=2x³+2x | 3x⁴+2x³+5，通過 |
| 基本減法 | 上述 P−Q | 3x⁴−2x³−4x+5，通過 |
| 基本乘法 | 上述 P×Q | 6x⁷+6x⁵−4x⁴+10x³−4x²+10x，通過 |
| 代入 | x=2 | P(2)=49、Q(2)=20，通過 |
| 零多項式 | P=0、Q=0 | 加減乘與代入皆為 0，通過 |
| 完全抵消 | P−P、P+(−P) | 只剩 header，輸出 0，通過 |
| 深拷貝與賦值 | 複製後覆寫副本、自我與連鎖賦值 | 原物件內容保留，通過 |
| 不合法輸入 | testcase/invalid_inputs.txt | failbit 且原多項式不變，通過 |
| 原生型別邊界 | int、long long 上下限及負號、乘積 | 合法結果正確；超界回報錯誤，通過 |
| 隨機參考 | 固定 seed，250 組 | 加減、卷積、求值及分配律檢查通過 |

O0 與 O2 測試版本各完成 **2,964 項檢查，0 failures**，CTest 2/2 通過；本機 CLion 也實際執行 O2 測試，2,964 項、0 failures、exit code 0。

本次 2,964 項是 Check 條件的計數：串列與迭代器 11 項、TXT 固定資料與複製 146 項、輸入 11 項、數值邊界 14 項、隨機參考 2,780 項、資源解構 2 項。隨機參考使用 250 組原生係數陣列答案，每組檢查加減、卷積、原值保留、恆等式及 6 個代入值；前 30 組另檢查分配律。小整數窮舉的多次運算彙整成一項條件，不把運算次數直接當成案例數。

### 編譯環境與執行方式

使用 CLion 2026.2.2 內附的 MinGW GCC 15.2.0、CMake 4.3.1 及 C++20。三個 target 為：

**表 7：CLion 建置與執行目標**

| Target | 來源 | 用途 |
| --- | --- | --- |
| hw3_submit | code/main.cpp | 提交與一般執行，-O2 |
| hw3_test_O0 | code/testing.cpp、benchmark_sink.cpp | 正確性與計時，-O0 |
| hw3_test_O2 | 同上 | 正確性與計時，-O2 |

以 CLion 開啟 code 資料夾內的 CMakeLists.txt。一般執行選 hw3_submit，把 [第一組輸入](submission_01_input.txt) 貼到 Run 視窗，與 [預期輸出](submission_01_expected.txt) 比對。正確性測試選 O0 或 O2 target，若要測試這份 testcases 資料夾，程式參數請明確指定 `--test <testcases 的完整路徑>`；當 code 與 testcases 並排時，也可在 code 工作目錄使用 `--test ../testcases`。

## 申論

環狀串列比較容易出錯的地方是空串列、最後一個節點及複製後的擁有權。本實作讓 header 一直存在，End 就是 header，空串列也能使用同一套走訪方式。另保存 tail，讓輸入和拷貝時的每次尾插只需修改幾個指標，避免建立 n 項資料卻反覆掃描尾端。

Available List 把已使用的節點保留下來，適合反覆建立、運算和解構多項式。但保留節點會占用記憶體，不能直接把減少 new/delete 的機會寫成記憶體一定較省。本次效能比較只切換 O0 與 O2，Available List 固定開啟，因此也不能把測得的倍數解釋成節點池本身的加速。

提交版與測試版分開，是為了讓提交程式的入口及資料結構較容易閱讀。兩份程式使用相同的串列及多項式核心，核心後的入口分別負責一般執行與測試；本次已逐段核對核心內容相同。測試版額外包含參考答案、計時迴圈與 sink，程式碼布局及呼叫環境仍可能和提交版不同，因此數據用來描述核心操作，不視為提交版完整讀取、計算、輸出的時間。

溢位判斷雖然增加了一些分支，但原生整數有明確範圍，不能先算出超界結果再期待最後檢查。本版保留這部分，錯誤處理則使用簡單的字串訊息，讓重點放在串列及運算本身。

## 結論

1. 以帶 header 的環狀鏈結串列完成多項式輸入輸出、深拷貝、賦值、加減乘及代入。
2. 使用 tail 支援 O(1) 尾插，數值節點在清空與解構時接回 Available List，最後由池釋放。
3. 保留原生整數及浮點範圍檢查，簡化例外與修飾寫法，cout 串接維持單行。
4. 提交與測試各自保存一份相同核心；上傳內容只有 code、report.md、testcase，測試資料、參數和結果使用 TXT 提供。
5. O0、O2 都通過正確性測試；效能以本版重新量測的中位數及 IQR 呈現，適用範圍以實測條件為準。

## 備註

因為我測試寫了個腳本所以會導致代碼很長我做了一點小小的修改是基於我上面所附的代碼，做測試跑了很多種測資把其中比較關鍵的測資打包起來放在testcase中，測試環境以及腳本不再此次的繳交中我存在我桌機本地端因為東西有點雜亂與複雜所以為了提高可讀性移除了這些內容。

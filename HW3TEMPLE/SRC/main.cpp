#pragma GCC optimize("O2")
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

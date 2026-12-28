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
            if (subtract ? __builtin_sub_overflow(x, y, &result): __builtin_add_overflow(x, y, &result))//GCC整數減法溢位檢查函式 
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
int main() {
    Matrix a, b, c;
    bool hasA = false, hasB = false, hasC = false;
    string line;
    while (true) {
        cout << "----------------------------------------\n"
                " 1. Input A          2. Input B\n"
                " 3. Load A           4. Load B\n"
                " 5. Show A           6. Show B\n"
                " 7. C = A + B        8. C = A - B\n"
                " 9. C = A * B       10. Show C\n"
                "11. C = A^T         12. C = B^T\n"
                "13. A = C           14. B = C\n"
                "15. Save C           0. Exit\n"
                "----------------------------------------\n";
        if (!getline(cin, line))
            break;
        try {
            istringstream choice(line);
            int op;
            char extra;
            if (!(choice >> op) || choice >> extra || op < 0 || op > 15)
                throw 1;
            if (!op)
                break;
            if (op <= 4) {
                Matrix& target = op % 2 ? a : b;
                if (op <= 2) {
                    cout << "Rows Cols, then values\n";
                    int m, n, terms = 0;
                    if (!(cin >> m >> n) || m < 1 || n < 1 ||
                        m > Matrix::maxDim || n > Matrix::maxDim) {
                        cin.setstate(ios::failbit);
                        throw 1;
                    }
                    stringstream ss;
                    ss << m << ' ' << n << '\n';
                    for (int i = 0; i < m; i++) {
                        for (int j = 0; j < n; j++) {
                            long long value;
                            if (!(cin >> value) || (!cin.eof() && cin.peek() > ' ')) {
                                cin.setstate(ios::failbit);
                                throw 1;
                            }
                            if (value) {
                                if (++terms > Matrix::maxTerms) {
                                    cin.setstate(ios::failbit);
                                    throw 1;
                                }
                                ss << i << ' ' << j << ' ' << value << '\n';
                            }
                        }
                    }
                    if (!cin.eof() && getline(cin, line) && line.find_first_not_of(" \t\r") != string::npos)
                        throw 1;
                    if (!(ss >> target))
                        throw 1;
                } else {
                    cout << "File path\n";
                    if (!getline(cin, line))
                        break;
                    ifstream in(line);
                    if (!(in >> target))
                        throw 1;
                }
                (op % 2 ? hasA : hasB) = true;
            } else if (op == 5 || op == 6 || op == 10) {
                if ((op == 5 && !hasA) || (op == 6 && !hasB) || (op == 10 && !hasC))
                    throw 1;
                (op == 5 ? a : op == 6 ? b : c).display();
            } else if (op <= 12) {
                if ((op != 12 && !hasA) || (op != 11 && !hasB))
                    throw 1;
                switch (op) {
                    case 7: c = a + b; break;
                    case 8: c = a - b; break;
                    case 9: c = a * b; break;
                    case 11: c = a.transpose(); break;
                    case 12: c = b.transpose(); break;
                }
                hasC = true;
                c.display();
            } else {
                if (!hasC)
                    throw 1;
                if (op == 13 || op == 14) {
                    (op == 13 ? a : b) = c;
                    (op == 13 ? hasA : hasB) = true;
                } else {
                    cout << "File path\n";
                    if (!getline(cin, line))
                        break;
                    ofstream out(line);
                    if (!(out << c << flush))
                        throw 1;
                }
            }
        } catch (...) {
            cout << "Error\n";
            if (cin.eof() || cin.bad())
                break;
            if (cin.fail()) {
                cin.clear();
                getline(cin, line);
            }
        }
    }
}

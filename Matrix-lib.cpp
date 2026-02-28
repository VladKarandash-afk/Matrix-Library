#include <iostream>
#include <iomanip>
#include <stdexcept>

using namespace std;

class pusta_tablica {};

struct Indeks {
    int k, l;
    Indeks(): k(0), l(0) {}
    Indeks(int a, int b): k(a), l(b) {}
};

struct zly_rozmiar {
    string s;
    zly_rozmiar(string _s): s(_s) {}
};

struct konflikt_macierzy {
    string s;
    konflikt_macierzy(string _s): s(_s) {}
};

class Macierz {
protected:
    int dl;
    int sz;
public:
    Macierz() = delete;
    Macierz(int a, int b): dl(a), sz(b){}
    virtual void print_info(ostream& os) const = 0;
    virtual ~Macierz() = default;
    int ile() const { return dl*sz;}
    virtual double operator[](Indeks i) const = 0; //wersja dla odczytywania
    virtual double& operator[](Indeks i) = 0; //wersja dla wpisywania
    int get_dl() const {return dl;}
    int get_sz() const {return sz;}
    friend ostream& operator<<(ostream& os, const Macierz& m);
};

class Stala: public Macierz {
private:
    double* val;
public:
    Stala(int a, int b, double* t): Macierz(a, b) {
        if (t == nullptr) throw pusta_tablica();
        else if (a < 1) throw zly_rozmiar("Liczba wierszy");
        else if (b < 1) throw zly_rozmiar("Liczba kolumn");
        else {
            val = new double[1];
            *val = *t;
        }
    }
    Stala(const Stala& other) : Macierz(other.dl, other.sz) {
        val = new double[1];
        *val = *other.val;
    }
    ~Stala() {
        delete val;
        val = nullptr;
    };
    double operator[](Indeks i) const override{
        if (i.k < 0 || i.k >= dl || i.l <0 || i.l >= sz) throw invalid_argument("Zly indeks elementu macierzy");
        return *val;
    }
    double& operator[](Indeks i) override{
        throw logic_error("Nie mozna modyfikowac macierzy stala poprzez indeksowanie");
    }
    Stala& operator=(const Stala& A) {
        if (this == &A) return *this;
        dl = A.dl;
        sz = A.sz;
        *val = *A.val;
        return *this;
    }
    void print_info(ostream& os) const override {
        os << setprecision(5);
        for (int i=0; i<dl; i++) {
            for (int j=0; j<sz; j++) os << setw(10) << *val;
            os << "\n";
        }
    }

    friend Stala operator+(const Stala& s1, const Stala& s2); //wersje operatorów dla stałej potrzebne do optymalizacji
    friend Stala operator*(const Stala& s1, const Stala& s2);
};

class Wierszowa: public Macierz {
private:
    double** tab;
public:
    Wierszowa(int a, int b, double* t): Macierz(a, b) {
        if (t == nullptr) throw pusta_tablica();
        else if (a < 1) throw zly_rozmiar("Liczba wierszy");
        else if (b < 1) throw zly_rozmiar("Liczba kolumn");
        else {
            tab = new double* [a];
            for (int i=0; i<a; i++) {
                tab[i] = new double [b];
                for (int j=0; j<b; j++) {
                    tab[i][j] = t[i*b + j];
                }
            }
        }
    }
    Wierszowa(const Wierszowa& other) : Macierz(other.dl, other.sz) { //potrzebne do realizacji konstrukcji typu Wierszowa w = Wierszowa(a, b, t);
        tab = new double*[dl];
        for(int i=0; i<dl; i++) {
            tab[i] = new double[sz];
            for(int j=0; j<sz; j++) {
                tab[i][j] = other.tab[i][j];
            }
        }
    }
    Wierszowa(const Stala& other) : Macierz(other.get_dl(), other.get_sz()) { //też oddzielne wersje dla optymalizacji
        int dlug = other.get_dl();
        int szer = other.get_sz();
        tab = new double*[dlug];
        double v = other[Indeks(0,0)];
        for(int i=0; i<dlug; i++) {
            tab[i] = new double[szer];
            for(int j=0; j<szer; j++) {
                tab[i][j] = v;
            }
        }
    }
    Wierszowa(const Macierz& other) : Macierz(other.get_dl(), other.get_sz()) {
        int dlug = other.get_dl();
        int szer = other.get_sz();
        tab = new double*[dlug];
        Indeks idx;
        for(int i=0; i<dlug; i++) {
            idx.k = i;
            tab[i] = new double[szer];
            for(int j=0; j<szer; j++) {
                idx.l = j;
                tab[i][j] = other[idx];
            }
        }
    }
    ~Wierszowa() {
        for (int i=0; i<dl; i++) delete[] tab[i];
        delete[] tab;
        tab = nullptr;
    }
    double& operator[](Indeks i) override {
        if (i.k < 0 || i.k >= dl || i.l <0 || i.l >= sz) throw invalid_argument("Zly indeks elementu macierzy");
        return tab[i.k][i.l];
    }
    double operator[](Indeks i) const override{
        if (i.k < 0 || i.k >= dl || i.l <0 || i.l >= sz) throw invalid_argument("Zly indeks elementu macierzy");
        return tab[i.k][i.l];
    }
    Wierszowa& operator=(const Wierszowa& A) { //potrzebny do realizacji operacji typu Wierszowa w = Wierszowa(a, b, t);
        if (this == &A) return *this;
        int n = dl;
        int m = sz;
        for (int i=0; i<dl; i++) delete[] tab[i];
        delete[] tab;
        n = A.dl;
        m = A.sz;
        double** t = new double* [n];
        for (int i=0; i<n; i++) {
            t[i] = new double[m];
            for (int j=0; j<m; j++){
                t[i][j] = A.tab[i][j];
            }
        }
        tab = t;
        dl = n;
        sz = m;
        return *this;
    }
    Wierszowa& operator=(const Stala& A) {  //też osobna wersja dla optymalizacji
        double v = A[Indeks(0,0)];
        int n = dl;
        int m = sz;
        for (int i=0; i<dl; i++) delete[] tab[i];
        delete[] tab;
        n = A.get_dl();
        m = A.get_sz();
        double** t = new double* [n];
        for (int i=0; i<n; i++) {
            t[i] = new double[m];
            for (int j=0; j<m; j++){
                t[i][j] = v;
            }
        }
        tab = t;
        dl = n;
        sz = m;
        return *this;
    }
    Wierszowa& operator=(const Macierz& A) {
        if (this == &A) return *this;
        int n = dl;
        int m = sz;
        for (int i=0; i<dl; i++) delete[] tab[i];
        delete[] tab;
        n = A.get_dl();
        m = A.get_sz();
        double** t = new double* [n];
        Indeks idx;
        for (int i=0; i<n; i++) {
            t[i] = new double[m];
            idx.k = i;
            for (int j=0; j<m; j++){
                idx.l = j;
                t[i][j] = A[idx];
            }
        }
        tab = t;
        dl = n;
        sz = m;
        return *this;
    }
    void print_info(ostream& os) const override {
        os << setprecision(5);
        for (int i=0; i<dl; i++) {
            for (int j=0; j<sz; j++) os << setw(10) << tab[i][j];
            os << "\n";
        }
    }

    friend Wierszowa operator+(const Wierszowa& w, const Stala& s); //tak samo wersja dla optyamlizacji
    friend Wierszowa operator+(const Wierszowa& w, const Macierz& A);
    friend Wierszowa operator*(const Wierszowa& w, const Stala& s); //tak samo wersja dla optyamlizacji
    friend Wierszowa operator*(const Wierszowa& w, const Macierz& A);

};

class Kolumnowa: public Macierz {
private:
    double** tab;
public:
    Kolumnowa(int a, int b, double* t): Macierz(a, b) {
        if (t == nullptr) throw pusta_tablica();
        else if (a < 1) throw zly_rozmiar("Liczba wierszy");
        else if (b < 1) throw zly_rozmiar("Liczba kolumn");
        else {
            tab = new double* [b];
            for (int i=0; i<b; i++) {
                tab[i] = new double [a];
                for (int j=0; j<a; j++) {
                    tab[i][j] = t[i*a+j];
                }
            }
        }
    }
    Kolumnowa(const Kolumnowa& other): Macierz(other.dl, other.sz) {
        tab = new double*[sz];
        for(int i=0; i<sz; i++) {
            tab[i] = new double[dl];
            for(int j=0; j<dl; j++) {
                tab[i][j] = other.tab[i][j];
            }
        }
    }
    Kolumnowa(const Stala& other): Macierz(other.get_dl(), other.get_sz()) {
        int dlug = other.get_dl();
        int szer = other.get_sz();
        tab = new double*[szer];
        double v = other[Indeks(0,0)];
        for(int i=0; i<szer; i++) {
            tab[i] = new double[dlug];
            for(int j=0; j<dlug; j++) {
                tab[i][j] = v;
            }
        }
    }
    Kolumnowa(const Macierz& other): Macierz(other.get_dl(), other.get_sz()) {
        int dlug = other.get_dl();
        int szer = other.get_sz();
        tab = new double*[szer];
        Indeks idx;
        for(int i=0; i<szer; i++) {
            idx.l = i;
            tab[i] = new double[dlug];
            for(int j=0; j<dlug; j++) {
                idx.k = j;
                tab[i][j] = other[idx];
            }
        }
    }
    ~Kolumnowa() {
        for (int i=0; i<sz; i++) delete[] tab[i];
        delete[] tab;
        tab = nullptr;
    }
    double& operator[](Indeks i) override{
        if (i.k < 0 || i.k >= dl || i.l <0 || i.l >= sz) throw invalid_argument("Zly indeks elementu macierzy");
        return tab[i.l][i.k];
    }
    double operator[](Indeks i) const override{
        if (i.k < 0 || i.k >= dl || i.l <0 || i.l >= sz) throw invalid_argument("Zly indeks elementu macierzy");
        return tab[i.l][i.k];
    }
    Kolumnowa& operator=(const Kolumnowa& A) {
        if (this == &A) return *this;
        int n = dl;
        int m = sz;
        for (int i=0; i<sz; i++) delete[] tab[i];
        delete[] tab;
        n = A.dl;
        m = A.sz;
        double** t = new double* [m];
        for (int i=0; i<m; i++) {
            t[i] = new double[n];
            for (int j=0; j<n; j++){
                t[i][j] = A.tab[i][j];
            }
        }
        tab = t;
        dl = n;
        sz = m;
        return *this;
    }
    Kolumnowa& operator=(const Stala& A) {
        int n = dl;
        int m = sz;
        for (int i=0; i<sz; i++) delete[] tab[i];
        delete[] tab;
        n = A.get_dl();
        m = A.get_sz();
        double** t = new double* [m];
        double v = A[Indeks(0,0)];
        for (int i=0; i<m; i++) {
            t[i] = new double[n];
            for (int j=0; j<n; j++){
                t[i][j] = v;
            }
        }
        tab = t;
        dl = n;
        sz = m;
        return *this;
    }
    Kolumnowa& operator=(const Macierz& A) {
        if (this == &A) return *this;
        int n = dl;
        int m = sz;
        for (int i=0; i<sz; i++) delete[] tab[i];
        delete[] tab;
        n = A.get_dl();
        m = A.get_sz();
        double** t = new double* [m];
        Indeks idx;
        for (int i=0; i<m; i++) {
            t[i] = new double[n];
            idx.l = i;
            for (int j=0; j<n; j++){
                idx.k = j;
                t[i][j] = A[idx];
            }
        }
        tab = t;
        dl = n;
        sz = m;
        return *this;
    }
    void print_info(ostream& os) const override {
        os << setprecision(5);
        for (int i=0; i<dl; i++) {
            for (int j=0; j<sz; j++) os << setw(10) << tab[j][i];
            os << "\n";
        }
    }
    friend Kolumnowa operator+(const Kolumnowa& k, const Stala& s);
    friend Kolumnowa operator+(const Kolumnowa& k, const Macierz& A); //typ wyniku zależy od typu macierzy która stoi po lewej stronie
    friend Kolumnowa operator*(const Kolumnowa& k, const Stala& s);
    friend Kolumnowa operator*(const Kolumnowa& k, const Macierz& A);

};

ostream& operator<<(ostream& os, const Macierz& m) {
    m.print_info(os);
    return os;
}

Wierszowa operator+(const Wierszowa& w, const Stala& s) {
    if (w.dl == s.get_dl() && w.sz == s.get_sz()) {
        int dlug = w.dl;
        int szer = w.sz;
        double v = s[Indeks(0, 0)];
        int ind = 0;
        int n = w.ile();
        double* t = new double [n];  //tymczasowa tablica do ponownego uzycia konstruktora z tablicy i do obrony przed wyciekami pamięci
        for (int i=0; i<dlug; i++) {
            for (int j=0; j<szer; j++) {
               t[ind] = w.tab[i][j] + v ;
               ind++;
            }
        }
        Wierszowa wyn = Wierszowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy dodawaniu macierze musza miec rowne rozmiary");
}

Wierszowa operator+(const Wierszowa& w, const Macierz& A) {
    if (w.dl == A.get_dl() && w.sz == A.get_sz()) {
        int dlug = w.dl;
        int szer = w.sz;
        int ind = 0;
        int n = w.ile();
        double* t = new double [n];
        Indeks idx;
        for (int i=0; i<dlug; i++) {
            idx.k = i;
            for (int j=0; j<szer; j++) {
               idx.l = j;
               t[ind] = w[idx] + A[idx];
               ind++;
            }
        }
        Wierszowa wyn = Wierszowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy dodawaniu macierze musza miec rowne rozmiary");
}

Wierszowa operator*(const Wierszowa& w, const Stala& s) {
    if (w.sz == s.get_dl()) {
        int ind = 0;
        double v = s[Indeks(0,0)];
        int dlug = w.dl;
        double sum;
        int szer = s.get_sz();
        int n = dlug * szer;
        double* t = new double [n];
        for (int i=0; i<dlug; i++) {
            sum = 0;
            for (int k = 0; k<w.sz; k++) sum += w.tab[i][k] * v;
            for (int j=0; j<szer; j++) {
                t[ind] = sum;
                ind++;
            }
        }
        Wierszowa wyn = Wierszowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy mnozeniu pierwsza macierz musi miec szerokosc rowna dlugosci drugiej");
}

Wierszowa operator*(const Wierszowa& w, const Macierz& A) {
    if (w.sz == A.get_dl()) {
        int ind = 0;
        int dlug = w.dl;
        int szer = A.get_sz();
        int n = dlug * szer;
        double* t = new double [n];
        Indeks idx_l;
        Indeks idx_p;
        for (int i=0; i<dlug; i++) {
            idx_l.k = i;
            for (int j=0; j<szer; j++) {
                idx_p.l = j;
                t[ind] = 0;
                for (int k = 0; k<w.sz; k++) {
                    idx_l.l = k;
                    idx_p.k = k;
                    t[ind] += w[idx_l] * A[idx_p];
                }
                ind++;
            }
        }
        Wierszowa wyn = Wierszowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy mnozeniu pierwsza macierz musi miec szerokosc rowna dlugosci drugiej");
}

Kolumnowa operator+(const Kolumnowa& k, const Stala& s) {
    if (k.dl == s.get_dl() && k.sz == s.get_sz()) {
        int dlug = k.dl;
        int szer = k.sz;
        double v = s[Indeks(0,0)];
        int ind = 0;
        int n = k.ile();
        double* t = new double [n];
        for (int i=0; i<szer; i++) {
            for (int j=0; j<dlug; j++) {
               t[ind] = k.tab[i][j] + v;
               ind++;
            }
        }
        Kolumnowa wyn = Kolumnowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy dodawaniu macierze musza miec rowne rozmiary");
}

Kolumnowa operator+(const Kolumnowa& k, const Macierz& A) {
    if (k.dl == A.get_dl() && k.sz == A.get_sz()) {
        int dlug = k.dl;
        int szer = k.sz;
        int ind = 0;
        int n = k.ile();
        double* t = new double [n];
        Indeks idx;
        for (int i=0; i<szer; i++) {
            idx.l = i;
            for (int j=0; j<dlug; j++) {
               idx.k = j;
               t[ind] = k[idx] + A[idx];
               ind++;
            }
        }
        Kolumnowa wyn = Kolumnowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy dodawaniu macierze musza miec rowne rozmiary");
}

Kolumnowa operator*(const Kolumnowa& k, const Stala& s) {
    if (k.sz == s.get_dl()) {
        double v = s[Indeks(0,0)];
        double sum;
        int dlug = k.dl;
        int szer = s.get_sz();
        int n = dlug * szer;
        double* t = new double [n];
        for (int i=0; i<dlug; i++) {
            sum = 0;
            for (int l = 0; l<k.sz; l++) sum += k.tab[l][i] * v;
            for (int j=0; j<szer; j++) {
                t[j*dlug + i] = sum;
            }
        }
        Kolumnowa wyn = Kolumnowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy mnozeniu pierwsza macierz musi miec szerokosc rowna dlugosci drugiej");
}

Kolumnowa operator*(const Kolumnowa& k, const Macierz& A) {
    if (k.sz == A.get_dl()) {
        int ind = 0;
        int dlug = k.dl;
        int szer = A.get_sz();
        int n = dlug * szer;
        double* t = new double [n];
        Indeks idx_l;
        Indeks idx_p;
        for (int i=0; i<szer; i++) {
            idx_p.l = i;
            for (int j=0; j<dlug; j++) {
                idx_l.k = j;
                t[ind] = 0;
                for (int l = 0; l<k.sz; l++) {
                    idx_l.l = l;
                    idx_p.k = l;
                    t[ind] += k[idx_l] * A[idx_p];
                }
                ind++;
            }
        }
        Kolumnowa wyn = Kolumnowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy mnozeniu pierwsza macierz musi miec szerokosc rowna dlugosci drugiej");
}

Stala operator+(const Stala& s1, const Stala& s2) {
    if (s1.dl == s2.dl && s1.sz == s2.sz) {
        double* v = new double[1];
        *v = *s1.val + *s2.val;
        Stala wyn = Stala(s1.dl, s1.sz, v);
        delete v;
        return wyn;
    } else throw konflikt_macierzy("przy dodawaniu macierze musza miec rowne rozmiary");
}

Stala operator*(const Stala& s1, const Stala& s2) {
    if (s1.sz == s2.dl) {
        double* v= new double[1];
        *v = s1.sz * (*s1.val) * (*s2.val);
        Stala wyn = Stala(s1.dl, s2.sz, v);
        delete v;
        return wyn;
    } else throw konflikt_macierzy("przy mnozeniu pierwsza macierz musi miec szerokosc rowna dlugosci drugiej");
}

Wierszowa operator+(const Stala& s, const Macierz& A) {
    if (s.get_dl() == A.get_dl() && s.get_sz() == A.get_sz()) {
        int dlug = s.get_dl();
        int szer = s.get_sz();
        int ind = 0;
        int n = s.ile();
        double* t = new double [n];
        Indeks idx;
        double v = s[idx];
        for (int i=0; i<dlug; i++) {
            idx.k = i;
            for (int j=0; j<szer; j++) {
               idx.l = j;
               t[ind] = v + A[idx];
               ind++;
            }
        }
        Wierszowa wyn = Wierszowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy dodawaniu macierze musza miec rowne rozmiary");
}

Wierszowa operator*(const Stala& s, const Macierz& A) {
    if (s.get_sz() == A.get_dl()) {
        int dlug = s.get_dl();
        int szer = A.get_sz();
        int n = dlug * szer;
        int a = A.get_dl();
        double* t = new double [n];
        Indeks idx_p;
        double v = s[idx_p];
        double sum;
        for (int i=0; i<szer; i++) {
            idx_p.l = i;
            sum = 0;
            for (int k = 0; k<a; k++) {
                idx_p.k = k;
                sum += v * A[idx_p];
            }
            for (int j=0; j<dlug; j++) {
                t[j*szer + i] = sum;
            }
        }
        Wierszowa wyn = Wierszowa(dlug, szer, t);
        delete[] t;
        return wyn;
    } else throw konflikt_macierzy("przy mnozeniu pierwsza macierz musi miec szerokosc rowna dlugosci drugiej");
}

int main() {
    int r, c, a;
    double* t;
    double* v;
    try {
    cout << "--- WYBOR TESTOWANIA ---\n";
    cout << "Wpisz liczbe odpowiadajacej rodzaju testowania: 1 do wierszowej, 2 do kolumnowej, 3 do stalej, 4 do ogolnego testowania\n";
    cin >> a;
    if (a == 1) {
        cout << "--- TEST WIERSZOWA ---\n";
        cout << "DODAWANIE\n";
        cout << "Pierwsza macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        Wierszowa w1(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Druga macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        Wierszowa w2(r, c, t);
        delete[] t;
        cout << "Macierz W2:\n" << w2;
        cout << "Wynik w1+w2\n" << w1+w2;
        cout << "MNOZENIE\n";
        cout << "Lewa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        w1 = Wierszowa(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Prawa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        w2 = Wierszowa(r, c, t);
        delete[] t;
        cout << "Macierz W2:\n" << w2;
        cout << "Wynik w1*w2\n" << w1*w2;
    }
    else if (a == 2) {
        cout << "\n--- TEST KOLUMNOWA ---\n";
        cout << "DODAWANIE\n";
        cout << "Pierwsza macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        Kolumnowa k1(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Druga macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        Kolumnowa k2(r, c, t);
        delete[] t;
        cout << "Macierz K2:\n" << k2;
        cout << "Wynik k1+k2\n" << k1+k2;
        cout << "MNOZENIE\n";
        cout << "Lewa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        k1 = Kolumnowa(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Prawa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        k2 = Kolumnowa(r, c, t);
        delete[] t;
        cout << "Macierz K2:\n" << k2;
        cout << "Wynik k1*k2\n" << k1*k2;
    }
    else if(a == 3) {
        cout << "--- TEST STALA ---\n";
        cout << "DODAWANIE\n";
        cout << "Pierwsza macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        Stala s1(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Druga macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        Stala s2(r, c, v);
        delete v;
        cout << "Macierz S2:\n" << s2;
        cout << "Wynik s1+s2\n" << s1+s2;
        cout << "MNOZENIE\n";
        cout << "Lewa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s1 = Stala(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Prawa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s2 = Stala(r, c, v);
        delete v;
        cout << "Macierz S2:\n" << s2;
        cout << "Wynik s1*s2\n" << s1*s2;
        cout << "ZAKAZ MODYFIKACJI POPRZEZ INDEKSOWANIE\n";
        cout << "Nowa wartosc macierzy S1: "; cin >> s1[Indeks(0,0)];
    }
     else if (a == 4) {
        cout << "--- OGOLNE TESTOWANIE ---\n";
        cout << "DODAWANIE KOLUMNOWEJ DO WIERSZOWEJ\n";
        cout << "Wierszowa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        Wierszowa w1(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Kolumnowa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        Kolumnowa k1(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Wynik W1+K1\n" << w1+k1;
        cout << "Wynik K1+W1\n" << k1+w1;
        cout << "MNOZENIE KOLUMNOWEJ I WIERSZOWEJ\n";
        cout << "Wierszowa (lewa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        w1 = Wierszowa(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Kolumnowa (prawa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        k1 = Kolumnowa(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Wynik W1*K1\n" << w1*k1;
        Kolumnowa k2 = w1;
        cout << "Tworzenie kolumnowej macierzy K2 z W1:\n" << k2;
        Wierszowa w2 = k1;
        cout << "Tworzenie wierszowej macierzy W2 z K1:\n" << w2;
        cout << "Wynik K2*W2\n" << k2*w2;
        cout << "DODAWANIE WIERSZOWEJ DO STALEJ\n";
        cout << "Wierszowa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        w1 = Wierszowa(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Stala macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        Stala s1(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Wynik w1+s1\n" << w1+s1;
        cout << "Wynik s1+w1\n" << s1+w1;
        cout << "MNOZENIE WIERSZOWEJ I STALEJ\n";
        cout << "Wierszowa (lewa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        w1 = Wierszowa(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Stala (prawa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s1 = Stala(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Wynik w1*s1\n" << w1*s1;
        cout << "Wierszowa (prawa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < r; i++) {
            for(int j = 0; j < c; j++) {
                cout << "[" << i << "][" << j << "]: "; cin >> t[i * c + j];
            }
        }
        w1 = Wierszowa(r, c, t);
        delete[] t;
        cout << "Macierz W1:\n" << w1;
        cout << "Stala (lewa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s1 = Stala(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Wynik s1*w1\n" << s1*w1;
        cout << "DODAWANIE KOLUMNOWEJ DO STALEJ\n";
        cout << "Kolumnowa macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        k1 = Kolumnowa(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Stala macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s1 = Stala(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Wynik k1+s1\n" << k1+s1;
        cout << "Wynik s1+w1\n" << s1+k1;
        cout << "MNOZENIE KOLUMNOWEJ I STALEJ\n";
        cout << "Kolumnowa (lewa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        k1 = Kolumnowa(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Stala (prawa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s1 = Stala(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Wynik k1*s1\n" << k1*s1;
        cout << "Kolumnowa (prawa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        t = new double[r * c];
        for(int i = 0; i < c; i++) {
            for(int j = 0; j < r; j++) {
                cout << "[" << j << "][" << i << "]: "; cin >> t[i*r + j];
            }
        }
        k1 = Kolumnowa(r, c, t);
        delete[] t;
        cout << "Macierz K1:\n" << k1;
        cout << "Stala (lewa) macierz\n" << "Liczba wierszy: "; cin >> r; cout << "Liczba kolumn: "; cin >> c;
        v = new double[1];
        cout << "Wartosc: "; cin >> *v;
        s1 = Stala(r, c, v);
        delete v;
        cout << "Macierz S1:\n" << s1;
        cout << "Wynik s1*k1\n" << s1*k1;
        cout << "PRZYROWNANIE MACIERZY DO STALEJ\n";
        cout << "Wierszowej\n";
        cout << "Macierz przed przyrownaniem:\n" << w1;
        w1 = s1;
        cout << "Macierz po przyrownaniu:\n" << w1;
        cout << "Kolumnowej\n";
        cout << "Macierz przed przyrownaniem:\n" << k1;
        k1 = s1;
        cout << "Macierz po przyrownaniu:\n" << k1;
     }
     else cout << "Zla wprowadzona liczba" << endl;

    } catch (pusta_tablica) {cerr << "BLAD: Tablica wprowadzona jako parametr jest pusta" << endl;}
    catch (zly_rozmiar& e) {cerr << "BLAD: Zly parametr wprowadzony jako rozmiar: " << e.s << endl;}
    catch (konflikt_macierzy& e) {cerr << "BLAD: Konflikt macierzy: " << e.s << endl;}
    catch (logic_error& e) {cerr << "BLAD LOGICZNY: " << e.what() << endl;}
    catch (exception& e) {cerr << "BLAD KRYTYCZNY: " << e.what() << endl;}
    return 0;
}

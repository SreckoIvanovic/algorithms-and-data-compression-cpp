#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// cita ceo tekst iz fajla kao niz bajtova
bool procitajBesediloIzDatoteke(const string& putanja, string& besedilo) {
    ifstream vhod(putanja, ios::binary);
    if (!vhod.is_open()) {
        return false;
    }

    vhod.seekg(0, ios::end);
    streamoff velikost = vhod.tellg();
    vhod.seekg(0, ios::beg);

    besedilo.clear();

    if (velikost > 0) {
        besedilo.resize(static_cast<size_t>(velikost));
        vhod.read(&besedilo[0], velikost);
    }

    return true;
}

// upisuje indekse u out.txt razdvojene razmakom
void zapisiRezultateVDatoteko(const vector<int>& rezultati) {
    ofstream izhod("out.txt");

    for (size_t i = 0; i < rezultati.size(); i++) {
        if (i > 0) {
            izhod << " ";
        }
        izhod << rezultati[i];
    }
}

// gradi kmpNext tabelu
vector<int> zgradiKmpNext(const string& vzorec) {
    int m = static_cast<int>(vzorec.size());
    vector<int> kmpNext(m, 0);

    if (m == 0) {
        return kmpNext;
    }

    kmpNext[0] = -1;

    if (m == 1) {
        return kmpNext;
    }

    kmpNext[1] = 0;

    // za svaki i trazi najduzi prefiks koji je sufiks
    for (int i = 2; i < m; i++) {
        int najdaljsi = 0;

        for (int dolzina = i - 1; dolzina >= 1; dolzina--) {
            bool ujemanje = true;

            for (int j = 0; j < dolzina; j++) {
                if (vzorec[j] != vzorec[i - dolzina + j]) {
                    ujemanje = false;
                    break;
                }
            }

            if (ujemanje) {
                najdaljsi = dolzina;
                break;
            }
        }

        kmpNext[i] = najdaljsi;
    }

    return kmpNext;
}

// gradi BCH tabelu za Sunday
// svi znakovi = m+1, a za uzorak m-i
vector<unsigned int> zgradiBCH(const string& vzorec) {
    int m = static_cast<int>(vzorec.size());
    vector<unsigned int> BCH(256, m + 1);

    for (int i = 0; i < m; i++) {
        BCH[static_cast<unsigned char>(vzorec[i])] = m - i;
    }

    return BCH;
}


void izpisiKmpNext(const string& vzorec) {
    vector<int> kmpNext = zgradiKmpNext(vzorec);

    cout << "KMP next tabela:" << endl;

    for (size_t i = 0; i < vzorec.size(); i++) {
        cout << "i = " << i
             << ", znak = " << vzorec[i]
             << ", kmpNext[" << i << "] = " << kmpNext[i]
             << endl;
    }

    cout << endl;
}



void izpisiBCH(const string& vzorec) {
    vector<unsigned int> BCH = zgradiBCH(vzorec);

    bool izpisan[256] = { false };

    cout << "BCH tabela:" << endl;

    for (size_t i = 0; i < vzorec.size(); i++) {
        unsigned char znak = static_cast<unsigned char>(vzorec[i]);

        if (!izpisan[znak]) {
            cout << "znak = " << vzorec[i]
                 << ", BCH[" << vzorec[i] << "] = " << BCH[znak]
                 << endl;

            izpisan[znak] = true;
        }
    }

    cout << "vsi ostali znaki = " << vzorec.size() + 1 << endl;
    cout << endl;
}

// KMP pretraga po zadatku
// na neujemanje: j += i - kmpNext[i], i se resetuje
vector<int> poisciKMP(const string& vzorec, const string& besedilo) {
    vector<int> rezultati;

    int m = static_cast<int>(vzorec.size());
    int n = static_cast<int>(besedilo.size());

    if (m == 0 || n == 0 || m > n) {
        return rezultati;
    }

    vector<int> kmpNext = zgradiKmpNext(vzorec);

    int j = 0;

    while (j + m <= n) {
        int i = 0;

        // delno ujemanje
        while (i < m && vzorec[i] == besedilo[j + i]) {
            i++;
        }

        if (i == m) {
            // popolno ujemanje
            rezultati.push_back(j);
            j += m;
        }
        else {
            // ce je i=0 ni ujemanja
            j += i - kmpNext[i];
        }
    }

    return rezultati;
}

// Sunday pretraga
// na neujemanje: j += BCH[y[j+m]]
vector<int> poisciSunday(const string& vzorec, const string& besedilo) {
    vector<int> rezultati;

    int m = static_cast<int>(vzorec.size());
    int n = static_cast<int>(besedilo.size());

    if (m == 0 || n == 0 || m > n) {
        return rezultati;
    }

    vector<unsigned int> BCH = zgradiBCH(vzorec);

    int j = 0;

    while (j + m <= n) {
        int i = 0;

        // delno ujemanje
        while (i < m && vzorec[i] == besedilo[j + i]) {
            i++;
        }

        if (i == m) {
            // popolno ujemanje
            rezultati.push_back(j);
            j += m;
        }
        else {
            if (j + m >= n) {
                break;
            }

            // ce je i=0 ni ujemanja
            unsigned char naslednjiZnak = static_cast<unsigned char>(besedilo[j + m]);
            j += BCH[naslednjiZnak];
        }
    }

    return rezultati;
}

int main(int argc, char* argv[]) {
    // ocekuje tacno 3 argumenta
    if (argc != 4) {
        return 1;
    }

    string opcija = argv[1];
    string iskaniNiz = argv[2];
    string potDoDatoteke = argv[3];
    string besedilo;

    izpisiKmpNext(iskaniNiz);
    izpisiBCH(iskaniNiz);

    // cita tekst iz fajla
    if (!procitajBesediloIzDatoteke(potDoDatoteke, besedilo)) {
        ofstream izhod("out.txt");
        return 1;
    }

    vector<int> rezultati;

    // bira algoritam
    if (opcija == "0") {
        rezultati = poisciKMP(iskaniNiz, besedilo);
    }
    else if (opcija == "1") {
        rezultati = poisciSunday(iskaniNiz, besedilo);
    }
    else {
        ofstream izhod("out.txt");
        return 1;
    }

    // upis rezultata
    zapisiRezultateVDatoteko(rezultati);
    return 0;
}

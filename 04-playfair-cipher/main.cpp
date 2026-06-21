#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>
#include <utility>

using namespace std;

struct Pozicija {
    int red;
    int kolona;
};

vector<unsigned char> procitajDatotekuBinarno(const string& putanja) {
    ifstream dat(putanja.c_str(), ios::binary);
    if (!dat.is_open()) {
        throw runtime_error("Napaka pri odpiranju vhodne datoteke.");
    }

    vector<unsigned char> vsebina;
    char znak;

    while (dat.get(znak)) {
        vsebina.push_back(static_cast<unsigned char>(znak));
    }

    return vsebina;
}

void zapisiDatotekuBinarno(const string& putanja, const vector<unsigned char>& podatki) {
    ofstream dat(putanja.c_str(), ios::binary);
    if (!dat.is_open()) {
        throw runtime_error("Napaka pri odpiranju izhodne datoteke.");
    }

    for (size_t i = 0; i < podatki.size(); i++) {
        dat.put(static_cast<char>(podatki[i]));
    }
}

string odstraniPonavljanjaIzKljuca(const string& kljuc) {
    vector<bool> uporabljeno(256, false);
    string rezultat;

    for (size_t i = 0; i < kljuc.size(); i++) {
        unsigned char c = static_cast<unsigned char>(kljuc[i]);
        if (!uporabljeno[c]) {
            uporabljeno[c] = true;
            rezultat.push_back(static_cast<char>(c));
        }
    }

    return rezultat;
}

void pripraviMatrikoKljuca(const string& kljuc, unsigned char matrika[16][16], Pozicija pozicije[256]) {
    string unikatniKljuc = odstraniPonavljanjaIzKljuca(kljuc);

    vector<unsigned char> asciiVrednosti(256);

    for (int i = 0; i < 256; i++) {
        asciiVrednosti[i] = static_cast<unsigned char>(i);
    }

    vector<bool> dodan(256, false);
    vector<unsigned char> vrstniRed;

    for (size_t i = 0; i < unikatniKljuc.size(); i++) {
        unsigned char c = static_cast<unsigned char>(unikatniKljuc[i]);
        if (!dodan[c]) {
            dodan[c] = true;
            vrstniRed.push_back(c);
        }
    }

    for (int i = 0; i < 256; i++) {
        unsigned char c = asciiVrednosti[i];
        if (!dodan[c]) {
            dodan[c] = true;
            vrstniRed.push_back(c);
        }
    }

    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 16; j++) {
            unsigned char c = vrstniRed[i * 16 + j];
            matrika[i][j] = c;

            pozicije[c].red = i;
            pozicije[c].kolona = j;
        }
    }
}

vector<unsigned char> predobdelajZaSifriranje(const vector<unsigned char>& vhod) {
    vector<unsigned char> izhod;
    size_t i = 0;

    while (i < vhod.size()) {
        unsigned char a = vhod[i];

        if (i + 1 >= vhod.size()) {
            izhod.push_back(a);
            izhod.push_back(static_cast<unsigned char>(3));
            i++;
        }
        else {
            unsigned char b = vhod[i + 1];

            if (a == b) {
                izhod.push_back(a);
                izhod.push_back(static_cast<unsigned char>(0));
                i++;
            }
            else {
                izhod.push_back(a);
                izhod.push_back(b);
                i += 2;
            }
        }
    }

    return izhod;
}

pair<unsigned char, unsigned char> sifrirajPar(
    unsigned char a,
    unsigned char b,
    unsigned char matrika[16][16],
    Pozicija pozicije[256]
) {
    Pozicija pa = pozicije[a];
    Pozicija pb = pozicije[b];

    if (pa.red != pb.red && pa.kolona != pb.kolona) {
        return make_pair(
            matrika[pa.red][pb.kolona],
            matrika[pb.red][pa.kolona]
        );
    }
    else if (pa.red == pb.red) {
        return make_pair(
            matrika[pa.red][(pa.kolona + 1) % 16],
            matrika[pb.red][(pb.kolona + 1) % 16]
        );
    }
    else {
        return make_pair(
            matrika[(pa.red + 1) % 16][pa.kolona],
            matrika[(pb.red + 1) % 16][pb.kolona]
        );
    }
}

pair<unsigned char, unsigned char> desifrirajPar(
    unsigned char a,
    unsigned char b,
    unsigned char matrika[16][16],
    Pozicija pozicije[256]
) {
    Pozicija pa = pozicije[a];
    Pozicija pb = pozicije[b];

    if (pa.red != pb.red && pa.kolona != pb.kolona) {
        return make_pair(
            matrika[pa.red][pb.kolona],
            matrika[pb.red][pa.kolona]
        );
    }
    else if (pa.red == pb.red) {
        return make_pair(
            matrika[pa.red][(pa.kolona + 15) % 16],
            matrika[pb.red][(pb.kolona + 15) % 16]
        );
    }
    else {
        return make_pair(
            matrika[(pa.red + 15) % 16][pa.kolona],
            matrika[(pb.red + 15) % 16][pb.kolona]
        );
    }
}

vector<unsigned char> sifrirajVsebino(
    const vector<unsigned char>& vhod,
    unsigned char matrika[16][16],
    Pozicija pozicije[256]
) {
    vector<unsigned char> predobdelano = predobdelajZaSifriranje(vhod);
    vector<unsigned char> izhod;

    for (size_t i = 0; i < predobdelano.size(); i += 2) {
        pair<unsigned char, unsigned char> par = sifrirajPar(
            predobdelano[i],
            predobdelano[i + 1],
            matrika,
            pozicije
        );

        izhod.push_back(par.first);
        izhod.push_back(par.second);
    }

    return izhod;
}

vector<unsigned char> desifrirajVsebino(
    const vector<unsigned char>& vhod,
    unsigned char matrika[16][16],
    Pozicija pozicije[256]
) {
    vector<unsigned char> izhod;

    if (vhod.size() % 2 != 0) {
        throw runtime_error("Sifrirana datoteka nima sodega stevila znakov.");
    }

    for (size_t i = 0; i < vhod.size(); i += 2) {
        pair<unsigned char, unsigned char> par = desifrirajPar(
            vhod[i],
            vhod[i + 1],
            matrika,
            pozicije
        );

        izhod.push_back(par.first);
        izhod.push_back(par.second);
    }

    vector<unsigned char> koncni;

    for (size_t i = 0; i < izhod.size(); i++) {
        if (i + 1 < izhod.size() &&
            izhod[i + 1] == 0 &&
            i + 2 < izhod.size() &&
            izhod[i] == izhod[i + 2]) {
            koncni.push_back(izhod[i]);
            continue;
        }

        if (izhod[i] == 0) {
            continue;
        }

        if (i == izhod.size() - 1 && izhod[i] == 3) {
            continue;
        }

        koncni.push_back(izhod[i]);
    }

    return koncni;
}

int main(int argc, char* argv[]) {
    try {
        if (argc != 4) {
            cout << "Uporaba: vaja4 <e ali d> <kljuc> <tekstovna_datoteka>" << endl;
            return 1;
        }

        string nacin = argv[1];
        string kljuc = argv[2];
        string vhodnaDatoteka = argv[3];

        if (!(nacin == "e" || nacin == "d")) {
            cout << "Prvi argument mora biti e ali d." << endl;
            return 1;
        }

        unsigned char matrika[16][16];
        Pozicija pozicije[256];

        pripraviMatrikoKljuca(kljuc, matrika, pozicije);

        vector<unsigned char> vhod = procitajDatotekuBinarno(vhodnaDatoteka);
        vector<unsigned char> izhod;

        if (nacin == "e") {
            izhod = sifrirajVsebino(vhod, matrika, pozicije);
            zapisiDatotekuBinarno("out_e.txt", izhod);
        }
        else {
            izhod = desifrirajVsebino(vhod, matrika, pozicije);
            zapisiDatotekuBinarno("out_d.txt", izhod);
        }

        return 0;
    }
    catch (const exception& e) {
        cout << e.what() << endl;
        return 1;
    }
}

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

class BinWriter {
private:
    std::ofstream f;
    unsigned char x;
    int k;

    void flushBits() {
        if (k > 0) {
            f.write(reinterpret_cast<const char*>(&x), 1);
            x = 0;
            k = 0;
        }
    }

public:
    BinWriter(std::string path) : f(path.c_str(), std::ios::binary), x(0), k(0) {
    }

    ~BinWriter() {
        flushBits();
        f.close();
    }

    void writeBit(bool b) {
        if (b) {
            x |= static_cast<unsigned char>(1 << k);
        }

        ++k;
        if (k == 8) {
            flushBits();
        }
    }

    void writeByte(char b) {
        flushBits();
        f.write(&b, 1);
    }

    void writeInt(int i) {
        flushBits();
        f.write(reinterpret_cast<const char*>(&i), sizeof(int));
    }

    void writeFloat(float fValue) {
        flushBits();
        f.write(reinterpret_cast<const char*>(&fValue), sizeof(float));
    }
};

class BinReader {
private:
    std::ifstream f;
    unsigned char x;
    int k;

public:
    BinReader(std::string path) : f(path.c_str(), std::ios::binary), x(0), k(8) {
    }

    bool readBit() {
        if (k == 8) {
            char c = 0;
            f.read(&c, 1);
            x = static_cast<unsigned char>(c);
            k = 0;
        }

        bool bit = ((x >> k) & 1) != 0;
        ++k;
        return bit;
    }

    char readByte() {
        k = 8;
        char c = 0;
        f.read(&c, 1);
        return c;
    }

    int readInt() {
        k = 8;
        int i = 0;
        f.read(reinterpret_cast<char*>(&i), sizeof(int));
        return i;
    }

    float readFloat() {
        k = 8;
        float fValue = 0.0f;
        f.read(reinterpret_cast<char*>(&fValue), sizeof(float));
        return fValue;
    }
};

struct Symbol {
    unsigned char value;
    int frequency;
    std::string code;
};

struct DecodeNode {
    int child[2];
    int symbol;

    DecodeNode() : symbol(-1) {
        child[0] = -1;
        child[1] = -1;
    }
};

std::vector<unsigned char> readFile(std::string path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    std::vector<unsigned char> data;
    char c;

    while (f.get(c)) {
        data.push_back(static_cast<unsigned char>(c));
    }

    return data;
}

std::vector<Symbol> makeSymbols(const std::vector<int>& frequencies) {
    std::vector<Symbol> symbols;

    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            Symbol s;
            s.value = static_cast<unsigned char>(i);
            s.frequency = frequencies[i];
            symbols.push_back(s);
        }
    }

    std::sort(symbols.begin(), symbols.end(), [](const Symbol& a, const Symbol& b) {
        if (a.frequency != b.frequency) {
            return a.frequency > b.frequency;
        }
        return a.value < b.value;
        });

    return symbols;
}

void shannonFano(std::vector<Symbol>& symbols, int left, int right) {
    if (left > right) {
        return;
    }

    if (left == right) {
        if (symbols[left].code.empty()) {
            symbols[left].code = "0";
        }
        return;
    }

    long long total = 0;
    for (int i = left; i <= right; ++i) {
        total += symbols[i].frequency;
    }

    int split = left;
    long long leftSum = 0;
    long long bestDifference = total;

    for (int i = left; i < right; ++i) {
        leftSum += symbols[i].frequency;
        long long difference = std::llabs(leftSum - (total - leftSum));

        if (difference <= bestDifference) {
            bestDifference = difference;
            split = i;
        }
    }

    for (int i = left; i <= split; ++i) {
        symbols[i].code += '0';
    }
    for (int i = split + 1; i <= right; ++i) {
        symbols[i].code += '1';
    }

    shannonFano(symbols, left, split);
    shannonFano(symbols, split + 1, right);
}

std::vector<std::string> makeCodes(std::vector<Symbol>& symbols) {
    if (!symbols.empty()) {
        shannonFano(symbols, 0, static_cast<int>(symbols.size()) - 1);
    }

    std::vector<std::string> codes(256);
    for (int i = 0; i < static_cast<int>(symbols.size()); ++i) {
        codes[symbols[i].value] = symbols[i].code;
    }

    return codes;
}

std::vector<DecodeNode> makeDecodeTree(const std::vector<Symbol>& symbols) {
    std::vector<DecodeNode> tree(1);

    for (int i = 0; i < static_cast<int>(symbols.size()); ++i) {
        int node = 0;

        for (int j = 0; j < static_cast<int>(symbols[i].code.size()); ++j) {
            int bit = symbols[i].code[j] == '1' ? 1 : 0;

            if (tree[node].child[bit] == -1) {
                tree[node].child[bit] = static_cast<int>(tree.size());
                tree.push_back(DecodeNode());
            }

            node = tree[node].child[bit];
        }

        tree[node].symbol = symbols[i].value;
    }

    return tree;
}

void compress(std::string inputPath) {
    std::vector<unsigned char> data = readFile(inputPath);
    std::vector<int> frequencies(256, 0);

    for (int i = 0; i < static_cast<int>(data.size()); ++i) {
        ++frequencies[data[i]];
    }

    std::vector<Symbol> symbols = makeSymbols(frequencies);
    std::vector<std::string> codes = makeCodes(symbols);

    BinWriter writer("out.bin");
    writer.writeInt(static_cast<int>(symbols.size()));

    for (int i = 0; i < static_cast<int>(symbols.size()); ++i) {
        writer.writeByte(static_cast<char>(symbols[i].value));
        writer.writeInt(symbols[i].frequency);
    }

    long long encodedBits = 0;

    for (int i = 0; i < static_cast<int>(data.size()); ++i) {
        std::string code = codes[data[i]];
        encodedBits += static_cast<int>(code.size());

        for (int j = 0; j < static_cast<int>(code.size()); ++j) {
            writer.writeBit(code[j] == '1');
        }
    }

    double ratio = 0.0;
    if (!data.empty()) {
        ratio = static_cast<double>(encodedBits) / static_cast<double>(data.size() * 8);
    }

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Kompresijsko razmerje: " << ratio << std::endl;
}

void decompress(std::string inputPath) {
    BinReader reader(inputPath);
    std::vector<int> frequencies(256, 0);
    int uniqueCount = reader.readInt();

    for (int i = 0; i < uniqueCount; ++i) {
        unsigned char value = static_cast<unsigned char>(reader.readByte());
        frequencies[value] = reader.readInt();
    }

    std::vector<Symbol> symbols = makeSymbols(frequencies);
    makeCodes(symbols);

    int outputSize = 0;
    for (int i = 0; i < 256; ++i) {
        outputSize += frequencies[i];
    }

    BinWriter writer("out_d.bin");

    if (symbols.empty()) {
        return;
    }

    if (symbols.size() == 1) {
        for (int i = 0; i < outputSize; ++i) {
            writer.writeByte(static_cast<char>(symbols[0].value));
        }
        return;
    }

    std::vector<DecodeNode> tree = makeDecodeTree(symbols);

    for (int i = 0; i < outputSize; ++i) {
        int node = 0;

        while (tree[node].symbol == -1) {
            bool bit = reader.readBit();
            node = tree[node].child[bit ? 1 : 0];
        }

        writer.writeByte(static_cast<char>(tree[node].symbol));
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "Uporaba: vaja5 <c ali d> <binarna datoteka>" << std::endl;
        return 1;
    }

    std::string mode = argv[1];
    std::string path = argv[2];

    if (mode == "c") {
        compress(path);
    }
    else if (mode == "d") {
        decompress(path);
    }
    else {
        std::cout << "Uporaba: vaja5 <c ali d> <binarna datoteka>" << std::endl;
        return 1;
    }

    return 0;
}

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>

using namespace std;

string getExecutableDirectory(const string& executablePath) {
    size_t pos1 = executablePath.find_last_of('\\');
    size_t pos2 = executablePath.find_last_of('/');

    size_t pos;
    if (pos1 == string::npos && pos2 == string::npos) {
        return "";
    }
    else if (pos1 == string::npos) {
        pos = pos2;
    }
    else if (pos2 == string::npos) {
        pos = pos1;
    }
    else {
        pos = max(pos1, pos2);
    }

    return executablePath.substr(0, pos + 1);
}

bool readNumbers(const string& fileName, const string& executablePath, vector<int>& numbers) {
    ifstream in(fileName.c_str());

    if (!in.is_open()) {
        string fullPath = getExecutableDirectory(executablePath) + fileName;
        in.open(fullPath.c_str());

        if (!in.is_open()) {
            cout << "Napaka pri odpiranju vhodne datoteke: " << fileName << endl;
            return false;
        }
    }

    int number;
    while (in >> number) {
        numbers.push_back(number);
    }

    in.close();
    return true;
}

bool writeNumbers(const string& fileName, const vector<int>& numbers) {
    ofstream out(fileName.c_str());

    if (!out.is_open()) {
        cout << "Napaka pri pisanju v izhodno datoteko: " << fileName << endl;
        return false;
    }

    for (size_t i = 0; i < numbers.size(); i++) {
        out << numbers[i];
        if (i + 1 < numbers.size()) {
            out << " ";
        }
    }

    out.close();
    return true;
}

vector<int> countingSort(const vector<int>& a) {
    int maxValue = *max_element(a.begin(), a.end());

    vector<int> c(maxValue + 1, 0);

    for (size_t i = 0; i < a.size(); i++) {
        c[a[i]]++;
    }

    for (size_t i = 1; i < c.size(); i++) {
        c[i] += c[i - 1];
    }

    vector<int> b(a.size());

    for (int i = (int)a.size() - 1; i >= 0; i--) {
        b[c[a[i]] - 1] = a[i];
        c[a[i]]--;
    }

    return b;
}

vector<int> romanSort(const vector<int>& a) {
    int maxValue = *max_element(a.begin(), a.end());

    vector<int> c(maxValue + 1, 0);

    for (size_t i = 0; i < a.size(); i++) {
        c[a[i]]++;
    }

    vector<int> b(a.size());
    size_t index = 0;

    for (size_t i = 0; i < c.size(); i++) {
        for (int j = 0; j < c[i]; j++) {
            b[index] = (int)i;
            index++;
        }
    }

    return b;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cout << "Napacen zagon programa." << endl;
        return 1;
    }

    int option;
    try {
        option = stoi(argv[1]);
    }
    catch (...) {
        cout << "Napaka: opcija mora biti 0 ali 1." << endl;
        return 1;
    }

    string inputFile = argv[2];
    vector<int> numbers;

    if (!readNumbers(inputFile, argv[0], numbers)) {
        return 1;
    }

    cout << "Vhod: ";
    for (int x : numbers) {
        cout << x << " ";
    }
    cout << endl;

    if (numbers.empty()) {
        ofstream out("out.txt");
        out.close();
        return 0;
    }

    int minValue = *min_element(numbers.begin(), numbers.end());

    for (size_t i = 0; i < numbers.size(); i++) {
        numbers[i] = numbers[i] - minValue;
    }

    vector<int> sorted;

    if (option == 0) {
        sorted = countingSort(numbers);
    }
    else if (option == 1) {
        sorted = romanSort(numbers);
    }
    else {
        cout << "Neveljavna opcija." << endl;
        return 1;
    }

    for (size_t i = 0; i < sorted.size(); i++) {
        sorted[i] = sorted[i] + minValue;
    }

    cout << "Izhod: ";
    for (int x : sorted) {
        cout << x << " ";
    }
    cout << endl;

    if (!writeNumbers("out.txt", sorted)) {
        return 1;
    }

    return 0;
}
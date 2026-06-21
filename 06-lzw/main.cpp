#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

const std::size_t BASE_DICTIONARY_SIZE = 256;

unsigned int codeWidth(std::size_t maxDictionarySize)
{
    if (maxDictionarySize == std::numeric_limits<std::size_t>::max()) {
        throw std::runtime_error("Najvecja velikost slovarja je prevelika.");
    }

    const std::size_t neededValues = maxDictionarySize + 1;
    unsigned int width = 0;
    std::size_t valueCount = 1;

    while (valueCount < neededValues) {
        if (valueCount > (std::numeric_limits<std::size_t>::max() / 2)) {
            throw std::runtime_error("Najvecja velikost slovarja je prevelika.");
        }

        valueCount <<= 1;
        ++width;
    }

    if (width > 32) {
        throw std::runtime_error("Program podpira najvec 32-bitne slovarske kode.");
    }

    return width;
}

std::size_t parseDictionarySize(const char* text)
{
    std::string value(text);
    std::size_t position = 0;
    unsigned long long parsed = 0;

    try {
        parsed = std::stoull(value, &position, 10);
    }
    catch (const std::exception&) {
        throw std::runtime_error("Najvecja velikost slovarja mora biti celo stevilo.");
    }

    if (position != value.size() || parsed < BASE_DICTIONARY_SIZE) {
        throw std::runtime_error("Najvecja velikost slovarja mora biti vsaj 256.");
    }

    if (parsed > static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
        throw std::runtime_error("Najvecja velikost slovarja je prevelika.");
    }

    return static_cast<std::size_t>(parsed);
}

void resetCompressionDictionary(std::unordered_map<std::string, std::uint32_t>& dictionary)
{
    dictionary.clear();

    for (std::uint32_t i = 0; i < BASE_DICTIONARY_SIZE; ++i) {
        dictionary[std::string(1, static_cast<char>(i))] = i;
    }
}

void resetDecompressionDictionary(std::vector<std::string>& dictionary)
{
    dictionary.clear();

    for (std::uint32_t i = 0; i < BASE_DICTIONARY_SIZE; ++i) {
        dictionary.push_back(std::string(1, static_cast<char>(i)));
    }
}

class BitWriter {
public:
    explicit BitWriter(std::ofstream& outputFile)
        : output(outputFile), currentByte(0), filledBits(0), writtenBits(0)
    {
    }

    void write(std::uint32_t code, unsigned int width)
    {
        writtenBits += width;

        for (int bitIndex = static_cast<int>(width) - 1; bitIndex >= 0; --bitIndex) {
            const unsigned char bit = static_cast<unsigned char>((code >> bitIndex) & 1U);
            currentByte = static_cast<unsigned char>((currentByte << 1) | bit);
            ++filledBits;

            if (filledBits == 8) {
                output.put(static_cast<char>(currentByte));
                currentByte = 0;
                filledBits = 0;
            }
        }
    }

    void flush()
    {
        if (filledBits > 0) {
            currentByte = static_cast<unsigned char>(currentByte << (8 - filledBits));
            output.put(static_cast<char>(currentByte));
            currentByte = 0;
            filledBits = 0;
        }
    }

    std::uint64_t bitCount() const
    {
        return writtenBits;
    }

private:
    std::ofstream& output;
    unsigned char currentByte;
    int filledBits;
    std::uint64_t writtenBits;
};

class BitReader {
public:
    explicit BitReader(std::ifstream& inputFile)
        : input(inputFile), currentByte(0), remainingBits(0)
    {
    }

    bool read(std::uint32_t& code, unsigned int width)
    {
        code = 0;

        for (unsigned int i = 0; i < width; ++i) {
            if (remainingBits == 0) {
                char nextByte = 0;
                if (!input.get(nextByte)) {
                    return false;
                }

                currentByte = static_cast<unsigned char>(nextByte);
                remainingBits = 8;
            }

            code = (code << 1) | ((currentByte >> (remainingBits - 1)) & 1U);
            --remainingBits;
        }

        return true;
    }

private:
    std::ifstream& input;
    unsigned char currentByte;
    int remainingBits;
};

std::uint64_t fileSize(const std::string& path)
{
    std::ifstream input(path.c_str(), std::ios::binary | std::ios::ate);
    if (!input) {
        throw std::runtime_error("Datoteke ni mogoce odpreti: " + path);
    }

    return static_cast<std::uint64_t>(input.tellg());
}

void compress(const std::string& inputPath, std::size_t maxDictionarySize, unsigned int width)
{
    std::ifstream input(inputPath.c_str(), std::ios::binary);
    if (!input) {
        throw std::runtime_error("Vhodne datoteke ni mogoce odpreti.");
    }

    std::ofstream output("out.bin", std::ios::binary);
    if (!output) {
        throw std::runtime_error("Datoteke out.bin ni mogoce ustvariti.");
    }

    std::unordered_map<std::string, std::uint32_t> dictionary;
    resetCompressionDictionary(dictionary);

    BitWriter writer(output);
    std::string current;
    char byte = 0;

    while (input.get(byte)) {
        std::string combined = current;
        combined.push_back(byte);

        if (dictionary.find(combined) != dictionary.end()) {
            current = combined;
        }
        else {
            writer.write(dictionary[current], width);

            if (dictionary.size() < maxDictionarySize) {
                dictionary[combined] = static_cast<std::uint32_t>(dictionary.size());
            }
            else {
                resetCompressionDictionary(dictionary);
            }

            current.assign(1, byte);
        }
    }

    if (!current.empty()) {
        writer.write(dictionary[current], width);
    }

    writer.flush();
    const std::uint64_t compressedBits = writer.bitCount();
    output.close();

    const std::uint64_t originalSize = fileSize(inputPath);
    const std::uint64_t originalBits = originalSize * 8;

    std::cout << std::fixed << std::setprecision(6);
    if (originalBits == 0) {
        std::cout << "Kompresijsko razmerje: 0.000000" << std::endl;
    }
    else {
        const double ratio = static_cast<double>(compressedBits) / static_cast<double>(originalBits);
        std::cout << "Kompresijsko razmerje: " << ratio << std::endl;
    }
}

void decompress(const std::string& inputPath, std::size_t maxDictionarySize, unsigned int width)
{
    std::ifstream input(inputPath.c_str(), std::ios::binary);
    if (!input) {
        throw std::runtime_error("Vhodne datoteke ni mogoce odpreti.");
    }

    std::ofstream output("out_d.bin", std::ios::binary);
    if (!output) {
        throw std::runtime_error("Datoteke out_d.bin ni mogoce ustvariti.");
    }

    std::vector<std::string> dictionary;
    resetDecompressionDictionary(dictionary);

    BitReader reader(input);
    std::string previous;
    std::uint32_t code = 0;

    while (reader.read(code, width)) {
        std::string entry;

        if (code < dictionary.size()) {
            entry = dictionary[code];
        }
        else if (!previous.empty() && code == dictionary.size()) {
            entry = previous + previous[0];
        }
        else {
            throw std::runtime_error("Stisnjena datoteka vsebuje neveljavno slovarsko kodo.");
        }

        output.write(entry.data(), static_cast<std::streamsize>(entry.size()));

        if (!previous.empty()) {
            if (dictionary.size() < maxDictionarySize) {
                std::string next = previous;
                next.push_back(entry[0]);
                dictionary.push_back(next);

                if (dictionary.size() == maxDictionarySize) {
                    resetDecompressionDictionary(dictionary);
                    previous.clear();
                    continue;
                }
            }
            else {
                resetDecompressionDictionary(dictionary);
                previous.clear();
                continue;
            }
        }

        previous = entry;
    }
}

void printUsage()
{
    std::cerr << "Uporaba: vaja6 <c|d> <max velikost slovarja> <vhodna datoteka>" << std::endl;
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 4) {
        printUsage();
        return 1;
    }

    try {
        const std::string option(argv[1]);
        const std::size_t maxDictionarySize = parseDictionarySize(argv[2]);
        const unsigned int width = codeWidth(maxDictionarySize);
        const std::string inputPath(argv[3]);

        if (option == "c") {
            compress(inputPath, maxDictionarySize, width);
        }
        else if (option == "d") {
            decompress(inputPath, maxDictionarySize, width);
        }
        else {
            printUsage();
            return 1;
        }
    }
    catch (const std::exception& error) {
        std::cerr << "Napaka: " << error.what() << std::endl;
        return 1;
    }

    return 0;
}

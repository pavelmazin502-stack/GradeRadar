#include "auth.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <system_error>

using Byte = unsigned char;
using Word = std::uint32_t;
using Block = std::array<Byte, 64>;
using Digest = std::array<Byte, 32>;
using Salt = std::array<Byte, 16>;
using State = std::array<Word, 8>;

const int formatVersion = 1;
const int iterations = 600000;

const State initial{
    0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
};

const std::array<Word, 64> roundConstants{
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

static Word rotateRight(Word value, unsigned amount) {
    return (value >> amount) | (value << (32 - amount));
}

static void compress(State& hash, const Byte* block) {
    std::array<Word, 64> words;
    for (std::size_t i = 0; i < 16; ++i) {
        words[i] = (static_cast<Word>(block[i * 4]) << 24) | (static_cast<Word>(block[i * 4 + 1]) << 16) |(static_cast<Word>(block[i * 4 + 2]) << 8) | static_cast<Word>(block[i * 4 + 3]);
    }
    for (std::size_t i = 16; i < words.size(); ++i) {

        const Word x = words[i - 15];
        const Word y = words[i - 2];
        const Word sigma0 = rotateRight(x, 7) ^ rotateRight(x, 18) ^ (x >> 3);
        const Word sigma1 = rotateRight(y, 17) ^ rotateRight(y, 19) ^ (y >> 10);

        words[i] = words[i - 16] + sigma0 + words[i - 7] + sigma1;
    }

    auto [a, b, c, d, e, f, g, h] = hash;
    for (std::size_t i = 0; i < words.size(); ++i) {
        const Word sigma1 = rotateRight(e, 6) ^ rotateRight(e, 11) ^ rotateRight(e, 25);
        const Word choose = (e & f) ^ (~e & g);
        const Word first = h + sigma1 + choose + roundConstants[i] + words[i];
        const Word sigma0 = rotateRight(a, 2) ^ rotateRight(a, 13) ^ rotateRight(a, 22);
        const Word majority = (a & b) ^ (a & c) ^ (b & c);
        const Word second = sigma0 + majority;

        h = g;
        g = f;
        f = e;
        e = d + first;
        d = c;
        c = b;
        b = a;
        a = first + second;
    }

    const State state{a, b, c, d, e, f, g, h};

    for (std::size_t i = 0; i < hash.size(); ++i) {
        hash[i] += state[i];
    }
}

static Digest finishHash(State state, const Byte* data, std::size_t count, std::size_t priorBytes) {

    const std::uint64_t bits = (priorBytes + count) * 8ULL;
    while (count >= 64) {
        compress(state, data);
        data += 64;
        count -= 64;
    }

    Block block{

    };

    std::copy_n(data, count, block.begin());

    block[count] = 0x80;

    if (count >= 56) {
        compress(state, block.data());
        block.fill(0);
    }
    for (std::size_t i = 0; i < 8; ++i) {
        block[63 - i] = static_cast<Byte>(bits >> (8 * i));
    }
    compress(state, block.data());

    Digest result{

    };

    for (std::size_t i = 0; i < state.size(); ++i) {
        for (std::size_t j = 0; j < 4; ++j) {
            result[i * 4 + j] = static_cast<Byte>(state[i] >> (24 - 8 * j));
        }
    }
    return result;
}

static Digest passwordHash(const std::string& password, const Salt& salt) {
    Block key{

    };

    if (password.size() > key.size()) {
        const Digest shortened = finishHash(initial, reinterpret_cast<const Byte*>(password.data()), password.size(), 0);

        std::copy(shortened.begin(), shortened.end(), key.begin());
    } else {

        std::copy(password.begin(), password.end(), key.begin());
    }

    Block innerPad{}, outerPad{

    };

    for (std::size_t i = 0; i < key.size(); ++i) {
        innerPad[i] = key[i] ^ 0x36;
        outerPad[i] = key[i] ^ 0x5c;
    }
    State inner = initial;
    State outer = initial;
    compress(inner, innerPad.data());
    compress(outer, outerPad.data());

    auto hmac = [&](const Byte* data, std::size_t count) {
        const Digest digest = finishHash(inner, data, count, 64);
        return finishHash(outer, digest.data(), digest.size(), 64);
    };

    // Вывод 32 байта помещается в один блок PBKDF2, поэтому индекс блока равен 1
    std::array<Byte, 20> first{};
    std::copy(salt.begin(), salt.end(), first.begin());
    first.back() = 1;

    Digest previous = hmac(first.data(), first.size());
    Digest result = previous;

    for (int i = 1; i < iterations; ++i) {
        previous = hmac(previous.data(), previous.size());
        for (std::size_t j = 0; j < result.size(); ++j) {
            result[j] ^= previous[j];
        }
    }
    return result;
}

static bool equalHash(const Digest& a, const Digest& b) {
    unsigned difference = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        difference |= a[i] ^ b[i];
    }
    return difference == 0;
}


// Возвращает отдельную временную папку рядом с файлом учётных данных.
static std::filesystem::path makeTemporaryDirectory(const std::filesystem::path& path) {
    for (std::size_t index = 0; ; ++index) {
        std::filesystem::path directory = path;
        directory += ".tmp." + std::to_string(index);

        std::error_code error;
        if (std::filesystem::create_directory(directory, error)) {
            return directory;
        }

        if (error && error != std::errc::file_exists) {
            throw std::filesystem::filesystem_error(
                "Не удалось создать временную папку для account.bin", directory, error
            );
        }
    }
}

void prepareAccountFile(const std::string& filePath, const std::string& password) try {
    if (password.empty()) {
        throw std::invalid_argument("Пароль не может быть пустым.");
    }

    const std::filesystem::path path(filePath);
    if (std::filesystem::exists(path)) {
        throw std::runtime_error("Файл учётных данных уже существует.");
    }

    // Создаём случайную соль. Пароль используется только для вычисления хеша.
    std::random_device random;

    if (random.entropy() <= 0.0) {
        throw std::runtime_error("Не удалось получить случайные числа для соли.");
    }

    std::uniform_int_distribution<unsigned> byte(0, 255);
    Salt salt{};
    for (Byte& value : salt) {
        value = static_cast<Byte>(byte(random));
    }
    const Digest hash = passwordHash(password, salt);

    const std::filesystem::path parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    const std::filesystem::path directory = makeTemporaryDirectory(path);
    const std::filesystem::path temporaryFile = directory / "account.bin";

    const auto cleanup = [&] {
        std::error_code ignored;
        std::filesystem::remove(temporaryFile, ignored);
        std::filesystem::remove(directory, ignored);
    };

    try {
        std::ofstream output;
        output.exceptions(std::ios::badbit | std::ios::failbit);
        output.open(temporaryFile, std::ios::binary);

        output.put(formatVersion);
        output.write(reinterpret_cast<const char*>(salt.data()), salt.size());
        output.write(reinterpret_cast<const char*>(hash.data()), hash.size());
        output.close();

        // Публикуем готовый файл. Создание ссылки не заменит существующий файл.
        std::filesystem::create_hard_link(temporaryFile, path);
        cleanup();
    } catch (...) {
        cleanup();
        throw;
    }
} catch (const std::system_error& error) {
    if (error.code() == std::errc::no_space_on_device) {
        throw std::runtime_error("Недостаточно места для сохранения файла учётных данных.");
    }
    throw std::runtime_error("Не удалось создать файл учётных данных «" + filePath +
                             "». Проверьте путь, права доступа и свободное место на диске.");
}

bool verifyPassword(const std::string& filePath, const std::string& password) {
    
    Salt salt{};
    Digest savedHash{};
    std::ifstream input(filePath, std::ios::binary);

    if (!input ||
        input.get() != formatVersion ||
        !input.read(reinterpret_cast<char*>(salt.data()), salt.size()) ||
        !input.read(reinterpret_cast<char*>(savedHash.data()), savedHash.size()) ||
        input.peek() != std::char_traits<char>::eof() ||
        input.bad() || !input.eof()) {
        throw std::runtime_error("Вход недоступен. Проверьте файл учётных данных.");
    }

    return !password.empty() && equalHash(savedHash, passwordHash(password, salt));
}
#include "storage.hpp"

#include <cstddef>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <cstdint>

#include <filesystem>   // Работа с путями, папками и размером файла.
#include <fstream> 
#include <sstream>
#include <system_error> 
#include <utility>


// Системный текст зависит от ОС и локали. Сохраняем операцию и имя файла.
static std::runtime_error fileError(const std::string& action, const std::string& path,
                                    const std::system_error& error) {
    const auto code = error.code();
    std::string reason;
    if (code == std::errc::permission_denied || code == std::errc::read_only_file_system) {
        reason = "Нет доступа. Проверьте права на файл и папку.";
    } else if (code == std::errc::no_space_on_device) {
        reason = "Недостаточно свободного места на диске.";
    } else if (code == std::errc::file_exists) {
        reason = "Файл уже существует.";
    } else if (code == std::errc::not_a_directory || code == std::errc::is_a_directory) {
        reason = "Проверьте путь к файлу и папку данных.";
    } else {
        reason = "Проверьте путь, права доступа и свободное место на диске.";
    }
    return std::runtime_error("Не удалось " + action + " «" + path + "». " + reason);
}

static void writeHeader(std::ostream& output){
    output.write("GRPS", 4); // Четыре байта сигнатуры
    output.put(1); // Выделяем один  байт версии формата
}

// value — число, которое нужно записать четырьмя байтами.
static void writeUInt32(std::ostream& output, std::uint32_t value) {
    // Младший байт идёт первым, как требует приложение Б.
    const unsigned char bytes[4] = {
        static_cast<unsigned char>(value & 0xFF),
        static_cast<unsigned char>((value >> 8) & 0xFF),
        static_cast<unsigned char>((value >> 16) & 0xFF),
        static_cast<unsigned char>((value >> 24) & 0xFF)
    };

    output.write(reinterpret_cast<const char*>(bytes), sizeof(bytes));
}

// text — код группы или ФИО студента.
static void writeString(std::ostream& output, const std::string& text) {

    if (text.size() > std::numeric_limits<std::uint32_t>::max() || text.size() > std::numeric_limits<std::streamsize>::max()) {
        throw std::length_error("Строка слишком длинная для записи.");
    }

    auto length = static_cast<std::uint32_t>(text.size());

    writeUInt32(output, length);
    output.write(text.data(), static_cast<std::streamsize>(length));
}

// grades — массив оценок одного семестра
// N — количество оценок. Компилятор определит его по размеру массива
template <std::size_t N>
static void writeGrades(std::ostream& output, const std::array<int, N>& grades) {

    for (int grade : grades) {
        if (grade != 0 && (grade < 2 || grade > 5)) {
            throw std::invalid_argument("Допустимые оценки: 0, 2, 3, 4 и 5.");
        }

        output.put(static_cast<char>(grade)); // Одна оценка занимает один байт.
    }
}

// group — одна полная запись группы.
static void writeGroupRecord(std::ostream& output, const Group& group) {

    const int completedSemesters = group.getCompletedSemesters();
    if (completedSemesters < 0 || completedSemesters > 3) {
        throw std::invalid_argument("Число завершённых семестров должно быть от 0 до 3.");
    }

    const std::vector<Student>& students = group.getStudents();
    if (students.size() > std::numeric_limits<std::uint32_t>::max()) {

        throw std::length_error("Слишком много студентов в группе.");
    }

    writeString(output, group.getCode());
    output.put(static_cast<char>(completedSemesters));
    writeUInt32(output, static_cast<std::uint32_t>(students.size()));

    for (const Student& student : students) {
        writeString(output, student.fullname);
        writeGrades(output, student.First);
        writeGrades(output, student.Second);
        writeGrades(output, student.Third);
    }

    if (!output) {
        throw std::runtime_error("Не удалось записать группу.");
    }
}

// input — поток, из которого читаем четырёхбайтовое число.
static std::uint32_t readUInt32(std::istream& input) {
    unsigned char bytes[4]{};

    if (!input.read(reinterpret_cast<char*>(bytes), sizeof(bytes))) {
        throw std::runtime_error("Запись в файле оборвана.");
    }

    return static_cast<std::uint32_t>(bytes[0]) | (static_cast<std::uint32_t>(bytes[1]) << 8) | (static_cast<std::uint32_t>(bytes[2]) << 16) | (static_cast<std::uint32_t>(bytes[3]) << 24);
}

void readFileHeader(std::istream& input) {
    char header[5]{}; // Четыре байта сигнатуры и один байт версии.

    if (!input.read(header, sizeof(header))) {
        throw std::runtime_error("Не удалось прочитать заголовок файла.");
    }

    if (std::string(header, 4) != "GRPS" || header[4] != 1) {
        throw std::runtime_error("Неверная сигнатура или версия файла.");
    }
}

static void validateSemesters(const Group& group) {
    if (group.hasGradesAfter(group.getCompletedSemesters())) {
        throw std::invalid_argument(
            "В группе есть оценки за незавершённые семестры. Проверьте число завершённых семестров.");
    }
}

void appendGroup(const std::string& filePath, const Group& group) try {
    validateSemesters(group);

    const std::filesystem::path path(filePath);// Путь к файлу.
    const bool exists = std::filesystem::exists(path); // Был ли файл до записи.

    Group existing("", 0);
    if (exists && findGroup(filePath, group.getCode(), existing)) {
        throw std::invalid_argument("Группа с таким кодом уже существует.");
    }

    // buffer — байты одной новой группы до записи на диск.
    std::ostringstream buffer(std::ios::out | std::ios::binary);

    if (!exists) {
        writeHeader(buffer);
    }

    writeGroupRecord(buffer, group);

    const std::string bytes = buffer.str();
    if (bytes.size() > std::numeric_limits<std::streamsize>::max()) {
        throw std::length_error("Запись группы слишком большая.");
    }

    const std::filesystem::path directory = path.parent_path();
    if (!directory.empty()) {
        std::filesystem::create_directories(directory);
    }

    const std::uintmax_t oldSize = exists ? std::filesystem::file_size(path) : 0;

    bool opened = false;
    try {
        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(path, std::ios::binary | std::ios::app);
        opened = true;

        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        output.close();
    } catch (const std::ios_base::failure&) {
        if (!opened) throw;
        std::error_code restoreError;

        if (exists) {
            std::filesystem::resize_file(path, oldSize, restoreError);
        } else {
            std::filesystem::remove(path, restoreError);
        }

        if (restoreError) {
            throw std::runtime_error(
                "Запись прервалась, и восстановить файл не удалось."
            );
        }

        throw;
    }
} catch (const std::system_error& error) {
    throw fileError("добавить группу в файл", filePath, error);
}

// Сначала читаем длину, затем ровно столько байтов текста.
static std::string readString(std::istream& input) {
    std::uint32_t remaining = readUInt32(input); // Сколько байтов осталось.
    std::string text;                          // Прочитанный код группы или ФИО.
    char buffer[256];                         // Часть строки за один проход.

    while (remaining > 0) {
        std::uint32_t chunk = remaining > 256 ? 256 : remaining;

        if (!input.read(buffer, static_cast<std::streamsize>(chunk))) {
            throw std::runtime_error("Строка записана не полностью.");
        }

        text.append(buffer, chunk);
        remaining -= chunk;
    }

    return text;
}

// N — число оценок в массиве одного семестра.
template <std::size_t N>
static void readGrades(std::istream& input, std::array<int, N>& grades) {

    for (int& grade : grades) {
        int value = input.get(); // Одна оценка, прочитанная из файла.

        if (value == std::char_traits<char>::eof()) {
            throw std::runtime_error("Оценки студента записаны не полностью.");
        }

        if (value != 0 && (value < 2 || value > 5)) {
            throw std::runtime_error("В файле найдена недопустимая оценка.");
        }

        grade = value;
    }
}

bool readNextGroup(std::istream& input, Group& group) {

    // Проверяем, есть ли хотя бы один байт следующей записи.
    if (input.peek() == std::char_traits<char>::eof()) {
        if (input.eof() && !input.bad()) {
            return false;
        }

        throw std::runtime_error("Ошибка чтения файла групп.");
    }

    std::string groupCode = readString(input);
    if (groupCode.empty()) {
        throw std::runtime_error("В файле найден пустой код группы.");
    }

    int completedSemesters = input.get();

    if (completedSemesters < 0 || completedSemesters > 3) {
        throw std::runtime_error("Неверное число завершённых семестров.");
    }

    std::uint32_t studentCount = readUInt32(input);
    Group loadedGroup(groupCode, completedSemesters); // Группа из файла.

    for (std::uint32_t index = 0; index < studentCount; ++index) {
        Student student{};
        student.fullname = readString(input);

        if (student.fullname.empty()) {
            throw std::runtime_error("В файле найдено пустое ФИО.");
        }

        readGrades(input, student.First);
        readGrades(input, student.Second);
        readGrades(input, student.Third);

        loadedGroup.addStudent(student);
    }

    group = std::move(loadedGroup);
    return true;
}

bool findGroup(const std::string& filePath, const std::string& groupCode, Group& result) {
    
    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл " + filePath + ".");
    }

    readFileHeader(input);

    Group currentGroup("", 0); // Очередная группа из файла.

    while (readNextGroup(input, currentGroup)) {
        if (currentGroup.getCode() == groupCode) {
            result = std::move(currentGroup);
            return true;
        }
    }

    return false;
}

static std::filesystem::path createTemporaryDirectory(const std::filesystem::path& destination) {

    const std::filesystem::path parent = destination.parent_path();

    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    // suffix позволяет подобрать свободное имя временной папки.
    for (std::size_t suffix = 0; ; ++suffix) {

        std::filesystem::path directory = destination;
        directory += ".tmp." + std::to_string(suffix);

        std::error_code error;
        if (std::filesystem::create_directory(directory, error)) {
            return directory;
        }

        if (error && error != std::errc::file_exists) {
            throw std::filesystem::filesystem_error(
                "Не удалось создать временную папку", directory, error
            );
        }
    }
}

// writeContents — функция, которая записывает содержимое временного файла.
// Если она вернёт false, заменять исходный файл не нужно.
template <typename Writer>
static bool writeFileSafely(const std::filesystem::path& destination,Writer writeContents) try {

    const std::filesystem::path directory = createTemporaryDirectory(destination);
    const std::filesystem::path temporaryFile = directory / "groups.bin";

    const auto cleanup = [&] {
        std::error_code ignored;
        std::filesystem::remove(temporaryFile, ignored);
        std::filesystem::remove(directory, ignored);
    };

    try {

        std::ofstream output;
        output.exceptions(std::ios::badbit | std::ios::failbit);
        output.open(temporaryFile, std::ios::binary);

        const bool shouldReplace = writeContents(output);
        output.close();

        if (shouldReplace) {
            std::filesystem::rename(temporaryFile, destination);
        }

        cleanup();
        return shouldReplace;
    } catch (...) {
        cleanup();
        throw;
    }
} catch (const std::system_error& error) {
    throw fileError("сохранить файл", destination.string(), error);
}

// Возвращает ожидаемое число входных оценок для предмета.
static std::size_t trainingInputCount(ForecastSubject subject) {
    switch (subject) {
        case ForecastSubject::Circuitry:
            return 1;
        case ForecastSubject::Programming:
        case ForecastSubject::OsSecurity:
            return 2;
        case ForecastSubject::MathLogic:
            return 3;
    }

    throw std::invalid_argument("Неизвестный предмет для обучения.");
}

static void readTrainingHeader(std::istream& input) {
    char signature[4]{}; // Четыре байта сигнатуры TRNG.

    if (!input.read(signature, sizeof(signature)) ||
        std::string(signature, sizeof(signature)) != "TRNG" ||
        input.get() != 1) {
        throw std::runtime_error("Неверная сигнатура или версия training.bin.");
    }
}

static void writeTrainingRecord(std::ostream& output,ForecastSubject subject,const InfoSample& sample) {

    output.put(static_cast<char>(subject));

    for (int grade : sample.Grades) {
        output.put(static_cast<char>(grade));
    }

    output.put(static_cast<char>(sample.actualGrade));
}

void appendTrainingSample(const std::string& filePath, ForecastSubject subject,const InfoSample& sample) {

    if (sample.Grades.size() != trainingInputCount(subject)) {
        throw std::invalid_argument("Неверное число входных оценок.");
    }

    for (int grade : sample.Grades) {
        if (grade < 2 || grade > 5) {
            throw std::invalid_argument("Входные оценки должны быть от 2 до 5.");
        }
    }

    if (sample.actualGrade < 2 || sample.actualGrade > 5) {
        throw std::invalid_argument("Фактическая оценка должна быть от 2 до 5.");
    }

    const std::filesystem::path path(filePath); // Путь к training.bin.

    writeFileSafely(path, [&](std::ostream& output) {
        output.write("TRNG", 4);
        output.put(1); // Версия формата.

        if (std::filesystem::exists(path)) {
            std::ifstream input(path, std::ios::binary);
            if (!input) {
                throw std::runtime_error("Не удалось открыть " + filePath + ".");
            }

            readTrainingHeader(input);

            ForecastSubject oldSubject{};
            InfoSample oldSample{};
            while (readTrainingRecord(input, oldSubject, oldSample)) {
                writeTrainingRecord(output, oldSubject, oldSample);
            }
        }

        writeTrainingRecord(output, subject, sample);

        return true; // Временный файл готов, его можно поставить на место старого.
    });
}

// Читает одну выставленную оценку из обучающей записи.
static int readTrainingGrade(std::istream& input) {
    const int grade = input.get();

    if (grade == std::char_traits<char>::eof()) {
        throw std::runtime_error("Обучающая запись оборвана.");
    }

    if (grade < 2 || grade > 5) {
        throw std::runtime_error("В обучающем файле есть недопустимая оценка.");
    }

    return grade;
}

// Возвращает false, если файл закончился между записями.
bool readTrainingRecord(std::istream& input, ForecastSubject& subject, InfoSample& sample) {

    const int code = input.get();

    if (code == std::char_traits<char>::eof()) {
        if (input.eof() && !input.bad()) {
            return false;
        }
        throw std::runtime_error("Ошибка чтения файла обучения.");
    }

    if (code < static_cast<int>(ForecastSubject::Circuitry) ||
        code > static_cast<int>(ForecastSubject::OsSecurity)) {
        throw std::runtime_error("В файле найден неизвестный код предмета.");
    }

    subject = static_cast<ForecastSubject>(code);
    const std::size_t inputCount = trainingInputCount(subject);

    sample.Grades.clear();
    for (std::size_t index = 0; index < inputCount; ++index) {
        sample.Grades.push_back(readTrainingGrade(input));
    }

    sample.actualGrade = readTrainingGrade(input);
    return true;
}

std::vector<InfoSample> readTrainingSamples(const std::string& filePath,ForecastSubject subject) {

    std::error_code error;
    const bool exists = std::filesystem::exists(filePath, error);
    if (error) throw fileError("проверить файл", filePath, std::system_error(error));
    if (!exists) return {};
    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть " + filePath + ".");
    }

    readTrainingHeader(input);

    std::vector<InfoSample> samples;
    ForecastSubject recordSubject{};
    InfoSample sample{};

    while (readTrainingRecord(input, recordSubject, sample)) {
        if (recordSubject == subject) {
            samples.push_back(sample);
        }
    }

    return samples;
}

bool removeTrainingSample(const std::string& filePath,ForecastSubject subject,std::size_t sampleIndex,const InfoSample& expected) {
    
    return writeFileSafely(filePath, [&](std::ostream& output) {
        std::ifstream input(filePath, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Не удалось открыть " + filePath + ".");
        }

        readTrainingHeader(input);
        output.write("TRNG", 4);
        output.put(1);

        ForecastSubject recordSubject{};
        InfoSample sample{};
        std::size_t index = 0;
        bool removed = false;

        while (readTrainingRecord(input, recordSubject, sample)) {
            // Номер увеличивается только для выбранной дисциплины.
            if (recordSubject == subject && index++ == sampleIndex) {
                if (sample.Grades != expected.Grades ||
                    sample.actualGrade != expected.actualGrade) {
                    return false;
                }

                removed = true;
                continue; // Пропускаем ровно одну запись.
            }

            writeTrainingRecord(output, recordSubject, sample);
        }

        return removed;
    });
}

static bool rewriteGroupFile(const std::string& filePath, const std::string& groupCode,const Group* replacement) {

    return writeFileSafely(filePath, [&](std::ostream& output) {

        std::ifstream input(filePath, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Не удалось открыть файл " + filePath + ".");
        }

        readFileHeader(input);
        writeHeader(output);

        Group currentGroup("", 0); // Очередная группа из файла.
        bool found = false;        // Нашли ли группу с нужным кодом.

        while (readNextGroup(input, currentGroup)) {

            if (currentGroup.getCode() != groupCode) {
                writeGroupRecord(output, currentGroup);
                continue;
            }

            if (found) {
                throw std::runtime_error("В файле обнаружен повторяющийся код группы.");
            }

            found = true;

            if (replacement != nullptr) {
                writeGroupRecord(output, *replacement);
            }
        }

        return found;
    });
}

bool replaceGroup(const std::string& filePath, const Group& replacement) {
    validateSemesters(replacement);
    return rewriteGroupFile(filePath, replacement.getCode(), &replacement);
}

bool removeGroup(const std::string& filePath, const std::string& groupCode) {
    return rewriteGroupFile(filePath, groupCode, nullptr);
}

bool exportGroup(const std::string& filePath, const std::string& groupCode,const std::string& selectedFilePath) try {

    Group selectedGroup("", 0); // Сюда findGroup запишет найденную группу.

    if (!findGroup(filePath, groupCode, selectedGroup)) {
        return false;
    }

    const std::filesystem::path source(filePath);
    const std::filesystem::path destination(selectedFilePath);

    if (std::filesystem::exists(destination) &&
        std::filesystem::equivalent(source, destination)) {
        throw std::invalid_argument(
            "Основной файл и файл выгрузки должны быть разными."
        );
    }

    return writeFileSafely(destination, [&](std::ostream& output) {
        writeHeader(output);
        writeGroupRecord(output, selectedGroup);
        return true;
    });
} catch (const std::system_error& error) {
    throw fileError("выгрузить группу в файл", selectedFilePath, error);
}

std::vector<GroupSummary> readGroupSummaries(const std::string& filePath) {

    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл " + filePath + ".");
    }

    readFileHeader(input);

    std::vector<GroupSummary> summaries; // Только коды и размеры групп.
    Group group("", 0);// Очередная группа из файла.

    while (readNextGroup(input, group)) {
        summaries.push_back({group.getCode(), group.getStudents().size()});
    }

    return summaries;
}

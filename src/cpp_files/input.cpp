#include "input.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

// prompt — текст, который показываем перед вводом.
static std::string readLine(const std::string& prompt) {
    std::cout << prompt;

    std::string line; // Вся строка, введённая пользователем.
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("Ввод прерван.");
    }

    return line;
}

// minValue и maxValue — включительные границы допустимого целого числа.
static long long readInteger(const std::string& prompt, long long minValue,long long maxValue) {

    while (true) {
        std::istringstream input(readLine(prompt));
        long long number = 0; // Число, прочитанное из строки.

        if ((input >> number) && number >= minValue && number <= maxValue) {
            input >> std::ws; // Пропускаем пробелы после числа.
            if (input.eof()) {
                return number;
            }
        }

        std::cout << "Введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

// allowEmpty разрешает пустой ввод для отчества.
static std::string readNamePart(const std::string& prompt, bool allowEmpty) {
    while (true) {
        const std::string value = readLine(prompt); // Введённая часть ФИО.
        const auto first = value.find_first_not_of(" \t\r");

        if (first != std::string::npos) {
            const auto last = value.find_last_not_of(" \t\r");
            return value.substr(first, last - first + 1);
        }

        if (allowEmpty) {
            return {};
        }

        std::cout << "Это поле обязательно. Повторите ввод.\n";
    }
}

double readGradeWeight(const std::string& subject) {
    while (true) {
        const std::string line =
            readLine("Выберите вес оценки по " + subject + " от 0 до 1: ");

        std::istringstream input(line);
        double weight = 0.0; // Вес, введённый пользователем.

        if ((input >> weight) && weight >= 0.0 && weight <= 1.0) {
            input >> std::ws;
            if (input.eof()) {
                return weight;
            }
        }

        std::cout << "Введите число от 0 до 1, например 0.6.\n";
    }
}

std::vector<double> readGradeWeights(const std::vector<std::string>& subjects) {
    if (subjects.empty()) {
        throw std::invalid_argument("Для ввода весов нужен хотя бы один предмет.");
    }

    while (true) {
        std::vector<double> weights; // Веса в порядке предметов.
        double totalWeight = 0.0;   // Сумма весов за текущую попытку.

        for (const std::string& subject : subjects) {
            const double weight = readGradeWeight(subject);
            weights.push_back(weight);
            totalWeight += weight;
        }

        if (std::abs(totalWeight - 1.0) <= 1e-9) {
            return weights;
        }

        std::cout << "Сумма весов должна быть равна 1. Введите веса заново.\n";
    }
}

int readGrade(const std::string& subject) {
    const std::string prompt = "Введите оценку по " + subject + " (2–5, или 0, если оценка ещё не выставлена): ";

    while (true) {
        const int grade = static_cast<int>(readInteger(prompt, 0, 5));

        if (grade == 0 || grade >= 2) {
            return grade;
        }

        std::cout << "Допустимые оценки: 0, 2, 3, 4 и 5.\n";
    }
}

std::string readGroupCode() {

    const std::array<std::string, 7> groups = {
        "АБ-520", "АБ-521", "АБ-522",
        "АБс-524", "АБс-525", "АБс-526", "АБс-527"
    };

    std::cout << "Учебные группы\n";
    for (std::size_t index = 0; index < groups.size(); ++index) {
        std::cout << index + 1 << ". " << groups[index] << '\n';
    }

    const long long choice = readInteger("Выберите номер группы от 1 до 7: ", 1, static_cast<long long>(groups.size()));

    return groups[static_cast<std::size_t>(choice - 1)];
}

Student readStudentData(int completedSemesters) {
    Student student{}; // Студент, чьи данные заполняем.

    const std::string surname = readNamePart("Введите фамилию: ", false);
    const std::string firstName = readNamePart("Введите имя: ", false);
    const std::string patronymic =
        readNamePart("Введите отчество (если есть): ", true);

    student.fullname = surname + " " + firstName;
    if (!patronymic.empty()) {
        student.fullname += " " + patronymic;
    }

    if (completedSemesters < 1) return student;
    std::cout << "\nОценки за 1-й семестр\n";
    student.First = {
        readGrade("математическому анализу"),
        readGrade("линейной алгебре"),
        readGrade("информатике"),
        readGrade("истории России")
    };

    if (completedSemesters < 2) return student;
    std::cout << "\nОценки за 2-й семестр\n";
    student.Second = {
        readGrade("теории вероятностей и математической статистике"),
        readGrade("программированию"),
        readGrade("математическому анализу")
    };

    if (completedSemesters < 3) return student;
    std::cout << "\nОценки за 3-й семестр\n";
    student.Third = {
        readGrade("программированию"),
        readGrade("электротехнике"),
        readGrade("английскому языку"),
        readGrade("основам информационной безопасности")
    };

    return student;
}

StudentInfo readStudentRecord() {
    StudentInfo record{}; // Данные одного студента вместе с его группой.
    record.groupCode = readGroupCode();
    record.student = readStudentData();
    return record;
}

Group readGroupRecord() {
    const std::string groupCode = readGroupCode();

    const int completedSemesters = static_cast<int>(readInteger(
        "Введите число завершённых семестров от 0 до 3: ", 0, 3
    ));

    // В формате файла количество студентов хранится как uint32_t.
    const long long studentCount = readInteger(
        "Введите количество студентов: ",
        0,
        std::numeric_limits<std::uint32_t>::max()
    );

    Group group(groupCode, completedSemesters);

    for (long long index = 0; index < studentCount; ++index) {
        std::cout << "\nСтудент " << index + 1 << " из " << studentCount << '\n';
        group.addStudent(readStudentData(completedSemesters));
    }

    return group;
}

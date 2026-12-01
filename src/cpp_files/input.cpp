#include "input.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <cmath>

#include <structure.hpp>

double readGradeWeight(const std::string& namesubject){
    
    while (true){
        std::cout << "Выберите вес оценки (коэффициент значимости для вас) по " << namesubject << " от 0 до 1: ";

        std::string line;

        if ((!std::getline(std::cin, line))){
            throw std::runtime_error("Ввод веса прерван");
        }

        std::istringstream input(line); // Поток из которого читаем число
        double weight = 0.0;

        if (input >> weight && weight >= 0.0 && weight <= 1.0){

            input >> std::ws; // Пропуск пробелов после числа

            if (input.eof()){
                return weight;
            }
        }

        std::cout << "Введите число от 0 до 1, например 0.6" << std::endl;
    }
}

std::vector<double> readGradeWeights(const std::vector<std::string>& subjects){

    if (subjects.empty()){
        throw std::invalid_argument("Для ввода весов нужен хотя бы один предмет");
    }

    while (true){
        std::vector<double> weights;
        double totalWeight = 0.0;

        for (const std::string& subject : subjects) {
            
            double weight = readGradeWeight(subject);
            weights.push_back(weight);
            totalWeight += weight;
        }

        if (std::abs(totalWeight - 1.0) <= 1e-9) {
            return weights;
        }

        std::cout << "Сумма весов должна быть равна 1. Введите веса заново" << std::endl;
    }
}

int readGrade(const std::string& subject) {
    while (true) {
        std::cout << "Введите оценку по " << subject << " (2–5, или 0, если оценка ещё не выставлена): ";

        std::string line; // Вся строка, которую ввел пользователь

        if (!std::getline(std::cin, line)) {
            throw std::runtime_error("Ввод оценки прерван");
        }

        std::istringstream input(line); // Читаем целое число из строки.
        int grade = 0;

        if (input >> grade && (grade == 0 || (grade >= 2 && grade <= 5))) {
            input >> std::ws; // Пропускаем пробелы после оценки.

            if (input.eof()) {
                return grade;
            }
        }

        std::cout << "Введите 0, 2, 3, 4 или 5 " << std::endl;
    }
}

Student readStudentData() {
    Student student; // Студент, чьи данные заполняем.

    while (true) {
        std::cout << "Введите ФИО студента: ";

        if (!std::getline(std::cin, student.fullname)) {
            throw std::runtime_error("Ввод ФИО прерван");
        }

        // Проверяем, что в строке есть хотя бы один символ, кроме пробелов и табуляции.
        if (student.fullname.find_first_not_of(" \t\r") != std::string::npos) {
            break;
        }

        std::cout << "Введите ФИО студента" << std::endl;
    }

    std::cout << "\nОценки за 1-й семестр" << std::endl;
    student.First = {
        readGrade("математическому анализу"),
        readGrade("линейной алгебре"),
        readGrade("информатике"),
        readGrade("истории России")
    };

    std::cout << "\nОценки за 2-й семестр" << std::endl;
    student.Second = {
        readGrade("теории вероятностей и математической статистике"),
        readGrade("программированию"),
        readGrade("математическому анализу")
    };

    std::cout << "\nОценки за 3-й семестр" << std::endl;
    student.Third = {
        readGrade("программированию"),
        readGrade("электротехнике"),
        readGrade("английскому языку"),
        readGrade("основам информационной безопасности")
    };

    return student;
}

std::string readGroupCode() {
    // groups — коды групп в порядке вывода на экран.
    const std::array<std::string, 7> groups = {
        "АБ-520", "АБ-521", "АБ-522",
        "АБс-524", "АБс-525", "АБс-526", "АБс-527"
    };

    std::cout << "Учебные группы" << std::endl;

    // index — позиция группы в массиве.
    for (std::size_t index = 0; index < groups.size(); ++index){

        std::cout << index + 1 << ". " << groups[index] << std::endl;
    }

    while (true) {
        std::cout << "Выберите номер группы от 1 до 7: ";

        std::string line; // Вся строка, введённая пользователем.
        if (!std::getline(std::cin, line)) {
            throw std::runtime_error("Выбор группы прерван.");
        }

        std::istringstream input(line); // Читаем номер из строки.
        int choice = 0;                 // Номер группы на экране.

        if ((input >> choice) && choice >= 1 && choice <= static_cast<int>(groups.size())) {
            input >> std::ws; // Пропускаем пробелы после номера.

            if (input.eof()) {
                // Номера на экране начинаются с 1, индексы массива — с 0.
                return groups[static_cast<std::size_t>(choice - 1)];
            }
        }

        std::cout << "Введите целый номер группы от 1 до 7" << std::endl;
    }
}

StudentInfo readStudentRecord() {
    StudentInfo record{}; // Полная запись о студенте.

    record.groupCode = readGroupCode();
    record.student = readStudentData();

    return record;
}
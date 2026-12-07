#include "analysis.hpp"
#include "storage.hpp"

#include <fstream>
#include <stdexcept>
#include <array>
#include <cstddef>

void GradeStatistics::addGrade(int grade) {
    if (grade == 0) {
        return;
    }

    sum += grade;
    ++graded;

    if (grade >= 3) {
        ++passed; // Экзамен сдан
    }

    if (grade >= 4) {
        ++good; // Получена четвёрка или пятёрка
    }
}

void GradeStatistics::merge(const GradeStatistics& other) {

    sum += other.sum;
    graded += other.graded;
    passed += other.passed;
    good += other.good;
}

double GradeStatistics::average() const {
    if (graded == 0) {
        return 0.0; // В выбранном семестре пока нет оценок.
    }

    return static_cast<double>(sum) / graded;
}

int GradeStatistics::failedExams() const {
    return graded - passed;
}

bool GradeStatistics::hasGrades() const {

    return graded > 0;
}

double GradeStatistics::examRate() const {

    if (hasGrades() == false) {
        return 0.0;
    }

    return 100.0 * passed / graded;
}

double GradeStatistics::GradeGoodRate() const {
    if (hasGrades() == false) {
        return 0.0;
    }

    // good — количество четвёрок и пятёрок.
    return 100.0 * good / graded;
}


template<std::size_t N>
static GradeStatistics collectGrades(const std::array<int, N>& grades){

    GradeStatistics stats; // Статистика

    for (int grade : grades){
        stats.addGrade(grade);
    }

    return stats;
}

GradeStatistics collectStatistics(const Student& student, int numberSemester){

    switch (numberSemester){
        case 0: {
        GradeStatistics total{}; // Общая статистика за три семестра.

        total.merge(collectGrades(student.First));
        total.merge(collectGrades(student.Second));
        total.merge(collectGrades(student.Third));

        return total;
        }
        case 1:
            return collectGrades(student.First);
        case 2:
            return collectGrades(student.Second);
        case 3:
            return collectGrades(student.Third);
    }

   throw std::out_of_range("Номер семестра должен быть от 0 до 3.");
}

int countDebts(const Student& student) {
    // 0 означает, что собираем статистику по всем трём семестрам.
    const GradeStatistics stats = collectStatistics(student, 0);

    return stats.failedExams();
}

GradeStatistics collectGroupStatistics(const Group& group, int numberSemester) {

    if (numberSemester < 0 || numberSemester > 3) {
        throw std::out_of_range("Номер семестра должен быть от 0 до 3.");
    }

    GradeStatistics total{}; // Общие счётчики по группе.

    for (const Student& student : group.getStudents()) {
        // studentStats — статистика одного студента за выбранный период.
        const GradeStatistics studentStats =
            collectStatistics(student, numberSemester);

        total.merge(studentStats);
    }

    return total;
}

GradeStatistics collectAllGroupsStatistics(const std::string& filePath,int numberSemester) {

    if (numberSemester < 0 || numberSemester > 3) {
        throw std::out_of_range("Номер семестра должен быть от 0 до 3.");
    }

    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Не удалось открыть файл " + filePath + ".");
    }

    readFileHeader(input);

    GradeStatistics total{}; // Общий итог по всем группам.
    Group group("", 0);        // Очередная группа из файла.

    while (readNextGroup(input, group)) {
        const GradeStatistics groupStats =
            collectGroupStatistics(group, numberSemester);

        total.merge(groupStats);
    }

    return total;
}

double calculateStudent(const Student& student, int numberSemester){

    const GradeStatistics stats = collectStatistics(student,numberSemester);

    return stats.average();
}

StudentAverageExtremes findStudentAverageExtremes(const Group& group, int semester) {
    if (semester < 0 || semester > 3) {
        throw std::out_of_range("Номер семестра должен быть от 0 до 3.");
    }

    StudentAverageExtremes result;

    for (const Student& student : group.getStudents()) {
        const GradeStatistics stats = collectStatistics(student, semester);
        if (!stats.hasGrades()) {
            continue;
        }

        const double average = stats.average();

        if (result.bestStudents.empty() || average > result.highestAverage) {
            result.highestAverage = average;
            result.bestStudents.clear();
        }
        if (average == result.highestAverage) {
            result.bestStudents.push_back(student.fullname);
        }

        if (result.worstStudents.empty() || average < result.lowestAverage) {
            result.lowestAverage = average;
            result.worstStudents.clear();
        }
        if (average == result.lowestAverage) {
            result.worstStudents.push_back(student.fullname);
        }
    }

    return result;
}
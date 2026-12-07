#ifndef ANALYSIS_HPP
#define ANALYSIS_HPP

#include "structure.hpp"
#include <string>
#include <vector>

class GradeStatistics{
private:
    int sum = 0; // Сумма выставленных оценок
    int graded = 0; // Кол-во выставленных оценок
    int passed = 0; // Кол-во 3-5
    int good = 0; // Кол-во 4-5

public:
    void addGrade(int grade);
    double average() const; // Средний балл

    bool hasGrades() const; // Проверка есть ли хоть одна оценка
    double examRate() const; // Процент сданных экзаменов
    double GradeGoodRate() const; // Процент 4,5

    // other — статистика, которую прибавляем к текущей.
    void merge(const GradeStatistics& other);
    int failedExams() const;
};

GradeStatistics collectStatistics(const Student& student, int numberSemester); // номер семестра 0 - для всех семестров статистика

int countDebts(const Student& student);

// group — группа, для которой считаем статистику.
// numberSemester — 0 для всех семестров или номер от 1 до 3.
GradeStatistics collectGroupStatistics(const Group& group, int numberSemester);

GradeStatistics collectAllGroupsStatistics(
    const std::string& filePath,
    int numberSemester
);

double calculateStudent(const Student& student, int numberSemester);

struct StudentAverageExtremes {
    std::vector<std::string> bestStudents;
    std::vector<std::string> worstStudents;
    double highestAverage = 0.0;
    double lowestAverage = 0.0;
};

// semester = 0 означает все семестры.
StudentAverageExtremes findStudentAverageExtremes(const Group& group, int semester);

#endif
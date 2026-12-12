#ifndef ANALYSIS_HPP
#define ANALYSIS_HPP

#include "structure.hpp"
#include <string>
#include <vector>

class GradeStatistics{
private:
    int sum = 0; 
    int graded = 0; 
    int passed = 0; // Кол-во 3-5
    int good = 0; // Кол-во 4-5

public:
    void addGrade(int grade);
    double average() const; // Средний балл

    bool hasGrades() const; 
    double examRate() const; 
    double GradeGoodRate() const; 

    void merge(const GradeStatistics& other);
    int failedExams() const;
};

GradeStatistics collectStatistics(const Student& student, int numberSemester);

int countDebts(const Student& student);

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
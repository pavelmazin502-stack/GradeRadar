// Файл, с описанием структур для прогноза на 4 семестр
#ifndef REGRESSION_HPP
#define REGRESSION_HPP

#include <structure.hpp>

#include <vector>
#include <utility>


struct InfoSample{

    std::vector<int> Grades;
    int actualGrade;
};

class RegressionModel{
private:
    std::vector<double> weight;
    double base;
    double weightedScore(const std::vector<int>& grades) const;

public:
    RegressionModel(const std::vector<double>& Weights, double Base);

    static RegressionModel StudyModel(const std::vector<InfoSample>& GradesAll, const std::vector<double>& gradeWeights);

    double gradeReturn(const std::vector<int>& inputGrades) const; // Функция для прогноза
};

struct LinearModel{
    double weight; 
    double base;
};


LinearModel studyModelCircuitry(const std::vector<std::pair<int, int>>& samples);

double predictCircuitryGrade(const LinearModel& model, int electricalGrade);

enum class ForecastSubject {
    Circuitry = 0,   // Электротехника и схемотехника
    Programming = 1, // Технологии и методы программирования
    MathLogic = 2,   // Математическая логика и теория алгоритмов
    OsSecurity = 3  // Безопасность операционных систем
};

std::vector<int> getForecastGrades(const Student& student, ForecastSubject subject);

#endif

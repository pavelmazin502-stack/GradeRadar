#include "regression.hpp"
#include <cmath>
#include <algorithm>

#include <stdexcept>

RegressionModel::RegressionModel(const std::vector<double>& Weights,double Base) : weight(Weights), base(Base) {

    if (weight.empty()) {
        throw std::invalid_argument("Для создания модели нужен хотя бы один вес.");
    }
}

// Общий прогноз (принимает на вход все оценки и уже известный вес)
double RegressionModel::weightedScore(const std::vector<int>& inputGrades) const{

    if (inputGrades.size() != weight.size()){
        throw std::invalid_argument("Количество оценок должно совпадать с количеством весов");
    }

    double base_copy = base;

    for (std::size_t index = 0; index < inputGrades.size(); ++index){

        int grade = inputGrades[index];

        if (grade < 2 || grade > 5){
            throw std::invalid_argument("Входные оценки должны быть от 2 до 5");
        }

        base_copy += weight[index] * grade;// Умножение оценки на вес с той же позиции
    }

    return base_copy;
}

// Ограничиваем только прогноз. Обучение использует исходные взвешенные баллы.
double RegressionModel::gradeReturn(const std::vector<int>& grades) const {
    return std::clamp(weightedScore(grades), 2.0, 5.0);
}

// Обучение модели
RegressionModel RegressionModel::StudyModel(const std::vector<InfoSample>& GradesAll, const std::vector<double>& gradeWeights){
    
    if (GradesAll.size() < 2){
        throw std::invalid_argument("Для обучения модели нужны хотя бы две записи оценок");
    }

    double totalWeight = 0.0;

    for (double gradeWeight : gradeWeights){
        if (!(gradeWeight >= 0.0 && gradeWeight <= 1.0)){
            throw std::invalid_argument("Вес оценки должен быть от 0 до 1");
        }

        totalWeight += gradeWeight;
    }

    if (std::abs(totalWeight - 1.0) > 1e-9){

        throw std::invalid_argument("Сумма весов должна быть равна 1");
    }

    RegressionModel WeightedGrade(gradeWeights, 0.0); // Взвешенная сумма оценок

    std::vector<double> inputScores;

    double sumX = 0.0; // Сумма взвешенных баллов
    double sumY = 0.0; // Сумма фактических оценок

    for (const InfoSample& sample : GradesAll) {

        if (sample.actualGrade < 2 || sample.actualGrade > 5) {
            throw std::invalid_argument("Фактическая оценка должна быть от 2 до 5.");
        }

        double inputScore = WeightedGrade.weightedScore(sample.Grades);
        inputScores.push_back(inputScore);

        sumX += inputScore;
        sumY += sample.actualGrade;
    }
    
    double count = static_cast<double>(GradesAll.size()); // Число записей

    double meanX = sumX / count;
    double meanY = sumY / count;

    double sumXY = 0.0; // Сумма произведений отклонений.
    double sumXX = 0.0; // Сумма квадратов входных отклонений.

    // index — позиция одной и той же записи в обоих векторах.
    for (std::size_t index = 0; index < GradesAll.size(); ++index) {

        const double dx = inputScores[index] - meanX; // Отклонение входного балла
        const double dy = GradesAll[index].actualGrade - meanY; // Отклонение результата

        sumXY += dx * dy;
        sumXX += dx * dx;
    }

    if (sumXX <= 1e-12) {
        throw std::invalid_argument("Для обучения нужны разные взвешенные баллы.");
    }

    double modelWeight = sumXY / sumXX; // k — наклон прямой.
    double modelBase = meanY - modelWeight * meanX; // b — постоянная часть.


    // копируем входные веса
    std::vector<double> fittedWeights = gradeWeights;

    for (double& fittedWeight : fittedWeights) {
        fittedWeight *= modelWeight;
    }

    return RegressionModel(fittedWeights, modelBase);
}

// Далее идет обучение модели по схемотехнкие
LinearModel studyModelCircuitry(const std::vector<std::pair<int, int>>& samples) {
    
    if (samples.size() < 2){
        throw std::invalid_argument("Одной пары недостаточно для вычисления коэффициента наклона");
    }

    double sumX = 0.0;// Сумма оценок за 3 семстр
    double sumY = 0.0;// Сумма оценок за 4 семестр

    for (const std::pair<int, int>& sample : samples) {

        int electricalGrade = sample.first; 
        int circuitryGrade = sample.second; 

        if (electricalGrade < 2 || electricalGrade > 5 || circuitryGrade < 2 || circuitryGrade > 5) {
                throw std::invalid_argument("Оценки для обучения должны быть от 2 до 5.");
            }

        sumX += electricalGrade;
        sumY += circuitryGrade;
    }
    
    double count = static_cast<double>(samples.size());
    double meanX = sumX / count; //Средняя входная оценка.
    double meanY = sumY / count; //Средняя фактическая оценка за 4-й семестр.


    double sumXY = 0.0;// Сумма произведений отклонений.
    double sumXX = 0.0;// Сумма квадратов отклонений входной оценки.

    for (const std::pair<int, int>& sample : samples) {

        // Отклонения от средних оценок за семестры
        double dx = sample.first - meanX;
        double dy = sample.second - meanY; 

        sumXY += dx * dy;
        sumXX += dx * dx;
    }

    if (sumXX == 0.0) {
        throw std::invalid_argument("Для обучения нужны разные оценки за 3-й семестр.");
    }

    double weight = sumXY / sumXX;
    double base = meanY - weight * meanX;

    return {weight, base};
}

// Прогноз по схемотехнике
double predictCircuitryGrade(const LinearModel& model, int electricalGrade){
    if (electricalGrade < 2 || electricalGrade > 5){
        throw std::invalid_argument("Оценка по электротехнике должна быть от 2 до 5");
    }

    return std::clamp(model.base + model.weight * electricalGrade, 2.0, 5.0);
}

std::vector<int> getForecastGrades(const Student& student, ForecastSubject subject) {
    switch (subject) {
        case ForecastSubject::Circuitry:
            // Электротехника за 3-й семестр.
            return {student.Third[1]};

        case ForecastSubject::Programming:
            // Программирование за 2-й и 3-й семестры.
            return {student.Second[1], student.Third[0]};

        case ForecastSubject::MathLogic:
            // Матанализ за 1-й и 2-й семестры, затем теория вероятностей.
            return {student.First[0], student.Second[2], student.Second[0]};

        case ForecastSubject::OsSecurity:
            // ОИБ, затем электротехника за 3-й семестр.
            return {student.Third[3], student.Third[1]};
    }

    throw std::invalid_argument("Неизвестный предмет для прогноза.");
}

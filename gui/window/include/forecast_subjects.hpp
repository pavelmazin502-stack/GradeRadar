#pragma once

#include "regression.hpp"
#include <QStringList>
#include <array>

// Порядок входных оценок совпадает с getForecastGrades().
struct ForecastSettings {
    ForecastSubject subject;
    QString name;
    QStringList inputs;
    std::vector<double> weights;
};

inline const std::array<ForecastSettings, 4>& forecastSettings() {
    static const std::array<ForecastSettings, 4> settings{{
        {ForecastSubject::Circuitry, QStringLiteral("Электротехника и схемотехника"),
         {QStringLiteral("Электротехника — 3-й семестр")}, {1.0}},
        {ForecastSubject::Programming, QStringLiteral("Технологии и методы программирования"),
         {QStringLiteral("Программирование — 2-й семестр"),
          QStringLiteral("Программирование — 3-й семестр")}, {0.4, 0.6}},
        {ForecastSubject::MathLogic, QStringLiteral("Математическая логика и теория алгоритмов"),
         {QStringLiteral("Матанализ — 1-й семестр"), QStringLiteral("Матанализ — 2-й семестр"),
          QStringLiteral("Теория вероятностей — 2-й семестр")}, {0.3, 0.5, 0.2}},
        {ForecastSubject::OsSecurity, QStringLiteral("Безопасность операционных систем"),
         {QStringLiteral("ОИБ — 3-й семестр"), QStringLiteral("Электротехника — 3-й семестр")},
         {0.6, 0.4}}
    }};
    return settings;
}

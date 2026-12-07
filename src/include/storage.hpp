#ifndef STORAGE_HPP
#define STORAGE_HPP

#include "structure.hpp"
#include "regression.hpp"

#include <string>
#include <vector>
#include <cstddef>

// group — группа со списком студентов и их оценками.
void appendGroup(const std::string& filePath, const Group& group);

// Проверяет сигнатуру GRPS и версию формата.
void readFileHeader(std::istream& input);

// Читает следующую группу. Возвращает false при достижении конца файла.
bool readNextGroup(std::istream& input, Group& group);

bool findGroup(const std::string& FilePath, const std::string& groupCode, Group& result);

struct GroupSummary { // Структура для фильтрации и сортировки
    std::string code;    
    std::size_t studentCount;  
};

bool replaceGroup(const std::string& filePath, const Group& replacement);

bool removeGroup(const std::string& filePath, const std::string& groupCode);


bool exportGroup(const std::string& filePath, const std::string& groupCode, const std::string& selectedFilePath);

// Возвращает коды групп и число студентов в каждой.
std::vector<GroupSummary> readGroupSummaries(const std::string& filePath);

// sample — входные оценки и фактическая оценка одного прошлого студента.
void appendTrainingSample(const std::string& filePath,ForecastSubject subject,const InfoSample& sample);

std::vector<InfoSample> readTrainingSamples(const std::string& filePath,ForecastSubject subject);

// sampleIndex — индекс с нуля среди записей выбранной дисциплины.
bool removeTrainingSample(
    const std::string& filePath,
    ForecastSubject subject,
    std::size_t sampleIndex,
    const InfoSample& expected
);

#endif
#ifndef STORAGE_HPP
#define STORAGE_HPP

#include "structure.hpp"
#include "regression.hpp"

#include <istream>
#include <string>
#include <vector>
#include <cstddef>

void appendGroup(const std::string& filePath, const Group& group);

// Проверяет сигнатуру GRPS и версию формата.
void readFileHeader(std::istream& input);

bool readNextGroup(std::istream& input, Group& group);

bool findGroup(const std::string& FilePath, const std::string& groupCode, Group& result);

struct GroupSummary {
    std::string code;    
    std::size_t studentCount;  
};

bool replaceGroup(const std::string& filePath, const Group& replacement);

bool removeGroup(const std::string& filePath, const std::string& groupCode);


bool exportGroup(const std::string& filePath, const std::string& groupCode, const std::string& selectedFilePath);

std::vector<GroupSummary> readGroupSummaries(const std::string& filePath);

// Читает запись и возвращает false только при достижении конца файла.
bool readTrainingRecord(std::istream& input, ForecastSubject& subject, InfoSample& sample);

void appendTrainingSample(const std::string& filePath,ForecastSubject subject,const InfoSample& sample);

std::vector<InfoSample> readTrainingSamples(const std::string& filePath,ForecastSubject subject);

bool removeTrainingSample(
    const std::string& filePath,
    ForecastSubject subject,
    std::size_t sampleIndex,
    const InfoSample& expected
);

#endif
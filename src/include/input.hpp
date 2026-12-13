#ifndef INPUT_HPP
#define INPUT_HPP

#include <string>
#include <vector>

#include "structure.hpp"

double readGradeWeight(const std::string& namesubject); // название предмета и его вес заданный пользователем

std::vector<double> readGradeWeights(const std::vector<std::string>& subject); 

int readGrade(const std::string& subject);

std::string readGroupCode(); 

Student readStudentData(int completedSemesters = 3);// ФИО и оценки.
StudentInfo readStudentRecord();// Группа, ФИО и оценки.

// Запрашивает код группы, число завершённых семестров и данные студентов.
Group readGroupRecord();

#endif

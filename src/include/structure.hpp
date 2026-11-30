#ifndef STRUCTURE_HPP
#define STRUCTURE_HPP

#include <array>
#include <string>

struct Student{
    std::string fullname;

    // Оценки за каждый семестр
    std::array<int, 4> First{}; // 1-мат анализ 2-линейная алгебра 3-информатика 4-история россии
    std::array<int, 3> Second{}; // 1-мат анализ 2-тер вер 3-программирование
    std::array<int, 4> Third{}; // 1-электротехника 2-англ 3-программирование
};

struct StudentInfo{
    std::string groupCode;
    Student student;
};


#endif
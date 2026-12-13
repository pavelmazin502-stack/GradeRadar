#ifndef STRUCTURE_HPP
#define STRUCTURE_HPP

#include <algorithm>
#include <vector>
#include <array>
#include <string>

struct Student{
    std::string fullname;

    // Оценки за каждый семестр
    std::array<int, 4> First{}; // 0-мат анализ 1-линейная алгебра 2-информатика 3-история россии
    std::array<int, 3> Second{}; // 0-тер вер 1-программирование 2-мат анализ
    std::array<int, 4> Third{}; // 0-программирование 1-электротехника 2-англ 3-ОИБ
};

struct StudentInfo{
    std::string groupCode;
    Student student;
};

class Group {
private:
    std::string code;              // Код учебной группы.
    int completedSemesters;        // Число завершённых семестров.
    std::vector<Student> students; // Студенты этой группы.

public:
    // groupCode и semesterCount — значения, введённые пользователем.
    Group(const std::string& groupCode, int semesterCount) : code(groupCode), completedSemesters(semesterCount) {}

    // student — один студент, полученный из readStudentData().
    void addStudent(const Student& student) {
        students.push_back(student);
    }

    const std::string& getCode() const {
        return code;
    }

    int getCompletedSemesters() const {
        return completedSemesters;
    }

    // Старые файлы могут содержать оценки за ещё не завершённые семестры.
    // Проверяем только новые и изменяемые группы, без очистки исходных данных.
    bool hasGradesAfter(int semester) const {
        const auto graded = [](const auto& values) {
            return std::any_of(values.begin(), values.end(), [](int grade) { return grade != 0; });
        };
        for (const auto& student : students) {
            if ((semester < 1 && graded(student.First)) ||
                (semester < 2 && graded(student.Second)) ||
                (semester < 3 && graded(student.Third))) {
                return true;
            }
        }
        return false;
    }

    const std::vector<Student>& getStudents() const {
        return students;
    }
};


#endif

#ifndef STUDENT_DIALOGS_HPP
#define STUDENT_DIALOGS_HPP

#include "structure.hpp"

#include <cstddef>
#include <vector>

class QWidget;

bool chooseStudent(
    QWidget& window,
    const std::vector<Student>& students,
    std::size_t& studentIndex
);

#endif

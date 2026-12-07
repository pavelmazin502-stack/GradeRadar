#ifndef GRADE_TABLES_HPP
#define GRADE_TABLES_HPP

#include <QStringList>

class Group;
class QTableWidget;
class QWidget;

const QStringList& gradeTableHeaders();
void showGroupTable(QWidget& parent, const Group& group);
void fillSemesterTable(QTableWidget& table, const Group& group, int semester);

void fillAllStudentsTable(QTableWidget& table);

#endif

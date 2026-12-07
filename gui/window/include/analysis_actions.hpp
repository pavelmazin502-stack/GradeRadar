#ifndef ANALYSIS_ACTIONS_HPP
#define ANALYSIS_ACTIONS_HPP

class QPlainTextEdit;
class QString;
class QWidget;

void showGroupAnalysis(QWidget& window, QPlainTextEdit& output, const QString& groupCode);
void showStudentAnalysis(QWidget& window, QPlainTextEdit& output, const QString& groupCode);
void showAllGroupsAnalysis(QWidget& window, QPlainTextEdit& output);

#endif

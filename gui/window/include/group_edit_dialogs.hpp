#ifndef GROUP_EDIT_DIALOGS_HPP
#define GROUP_EDIT_DIALOGS_HPP

class QPlainTextEdit;
class QWidget;
class QString;

void addGroupFromDialog(QWidget& window, QPlainTextEdit& output);
void removeGroupFromDialog(QWidget& window, QPlainTextEdit& output);
bool editSelectedGroupGrade(QWidget& window, const QString& groupCode);
bool editSelectedGroup(QWidget& window, const QString& groupCode);

#endif

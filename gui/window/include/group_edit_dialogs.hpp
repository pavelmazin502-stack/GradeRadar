#ifndef GROUP_EDIT_DIALOGS_HPP
#define GROUP_EDIT_DIALOGS_HPP

class QPlainTextEdit;
class QWidget;
class QString;

bool addGroupFromDialog(QWidget& window, QPlainTextEdit& output);
bool removeGroupFromDialog(QWidget& window, const QString& groupCode);
bool editSelectedGroupGrade(QWidget& window, const QString& groupCode);
bool editSelectedGroup(QWidget& window, const QString& groupCode);

#endif

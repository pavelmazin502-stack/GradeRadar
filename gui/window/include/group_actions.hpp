#ifndef GROUP_ACTIONS_HPP
#define GROUP_ACTIONS_HPP

#include <QStringList>

class QPlainTextEdit;
class QWidget;

const QStringList& availableGroupCodes();
void showGroups(QPlainTextEdit& output);
void findGroupFromDialog(QWidget& window, QPlainTextEdit& output);
void exportSelectedGroup(QWidget& window, const QString& groupCode);
void showExportedGroup(QWidget& window);
void showSortedGroups(QWidget& window, QPlainTextEdit& output);

#endif

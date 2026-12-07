#ifndef FORECAST_ACTIONS_HPP
#define FORECAST_ACTIONS_HPP

class QPlainTextEdit;
class QString;
class QWidget;

void addTrainingSampleFromDialog(QWidget& window);
void showStudentForecast(QWidget& window, QPlainTextEdit& output, const QString& groupCode);

void showTrainingSamplesFromDialog(QWidget& window, QPlainTextEdit& output);
void removeTrainingSampleFromDialog(QWidget& window);

#endif

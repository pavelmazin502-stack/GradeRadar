#include "auth.hpp"
#include "window/mainwindow.hpp"

#include <QApplication>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QString>

#include <exception>

// Возвращает true, только если введён правильный пароль.
static bool askForPassword() {
    const std::string accountPath = "data/account.bin";

    while (true) {
        bool accepted = false; // Нажал ли пользователь «ОК».
        const QString password = QInputDialog::getText(
            nullptr,
            QStringLiteral("Вход в GradeRadar"),
            QStringLiteral("Введите пароль"),
            QLineEdit::Password,
            QString(),
            &accepted
        );

        if (!accepted) {
            return false;
        }

        try {
            if (verifyPassword(accountPath, password.toStdString())) {
                return true;
            }
        } catch (const std::exception& error) {
            QMessageBox::critical(
                nullptr,
                QStringLiteral("Вход недоступен"),
                QString::fromUtf8(error.what())
            );
            return false;
        }

        QMessageBox::warning(
            nullptr,
            QStringLiteral("Вход в GradeRadar"),
            QStringLiteral("Неверный пароль. Попробуйте ещё раз.")
        );
    }
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    if (!askForPassword()) {
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
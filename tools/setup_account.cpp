#include "auth.hpp"

#include <csignal>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include <termios.h>
#include <unistd.h>

// Флаг, который обработчик Ctrl+C может безопасно изменить.
static volatile std::sig_atomic_t interrupted = 0;

static void onInterrupt(int) {
    interrupted = 1;
}

// На время ввода скрываем символы и восстанавливаем настройки при выходе.
class HiddenInput {
public:
    HiddenInput() {
        if (tcgetattr(STDIN_FILENO, &originalTerminal) == -1) {
            throw std::runtime_error("Запустите утилиту в терминале.");
        }

        struct sigaction action {};
        action.sa_handler = onInterrupt;
        sigemptyset(&action.sa_mask);
        if (sigaction(SIGINT, &action, &originalInterrupt) == -1) {
            throw std::runtime_error("Не удалось настроить обработку Ctrl+C.");
        }

        termios hiddenTerminal = originalTerminal;
        hiddenTerminal.c_lflag &= ~ECHO;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &hiddenTerminal) == -1) {
            sigaction(SIGINT, &originalInterrupt, nullptr);
            throw std::runtime_error("Не удалось скрыть ввод пароля.");
        }
    }

    ~HiddenInput() {
        tcsetattr(STDIN_FILENO, TCSANOW, &originalTerminal);
        sigaction(SIGINT, &originalInterrupt, nullptr);
    }

    HiddenInput(const HiddenInput&) = delete;
    HiddenInput& operator=(const HiddenInput&) = delete;

private:
    termios originalTerminal{};
    struct sigaction originalInterrupt {};
};

static std::string readPassword(const char* prompt) {
    std::cout << prompt << std::flush;

    std::string password;
    const bool read = !interrupted && static_cast<bool>(std::getline(std::cin, password));
    std::cout << '\n';

    if (interrupted || !read) {
        throw std::runtime_error("Ввод пароля прерван.");
    }
    return password;
}

int main() {
    try {
        const std::string accountPath = "data/account.bin";
        std::string password;
        std::string confirmation;

        {
            const HiddenInput hiddenInput;
            password = readPassword("Введите пароль: ");
            confirmation = readPassword("Повторите пароль: ");
        }

        if (interrupted) {
            throw std::runtime_error("Ввод пароля прерван.");
        }
        if (password != confirmation) {
            throw std::invalid_argument("Пароли не совпадают.");
        }

        prepareAccountFile(accountPath, password);
        std::cout << "Файл " << accountPath << " создан.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
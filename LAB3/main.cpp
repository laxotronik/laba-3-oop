#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "CommandCenter.h"
#include "Demo.h"
#include "Lab2Scenarios.h"
#include "StationFacade.h"
#include "Tests.h"

// Режимы запуска:
//   station            интерактивное управление станцией
//   station --demo     сценарии ЛР №3 (текстовые команды через фасад)
//   station --lab2     сценарии ЛР №2 (прежняя работа сохранена)
//   station --test     автоматические проверки
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--lab2") { runLab2Scenarios(); return 0; }
    if (mode == "--demo") { runLab3Demo(); return 0; }
    if (mode == "--test") return runTests();
    if (!mode.empty()) {
        std::cerr << "Неизвестный режим '" << mode << "'. Доступны: --demo, --lab2, --test или без аргументов\n";
        return 2;
    }

    CommandCenter center(1000.0, 500.0, 10, 6);
    StationFacade facade(center);
    std::cout << "Управление орбитальной станцией. Введите help (выход: exit).\n";
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        if (line == "exit" || line == "quit") break;
        const Result r = facade.processInput(line);
        if (!r.message.empty()) std::cout << (r.ok ? "" : "ОШИБКА: ") << r.message << "\n";
    }
    return 0;
}

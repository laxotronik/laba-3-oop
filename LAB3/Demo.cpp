#include "Demo.h"

#include <iostream>
#include <string>

#include "CommandCenter.h"
#include "Damage.h"
#include "Operators.h"
#include "StationFacade.h"

namespace {
    void section(const std::string& title) { std::cout << "\n########## " << title << " ##########\n"; }

    // Выполняет одну текстовую команду и показывает результат.
    Result run(StationFacade& f, const std::string& line) {
        std::cout << "\n> " << line << "\n";
        Result r = f.processInput(line);
        if (!r.message.empty()) std::cout << (r.ok ? "" : "ОШИБКА: ") << r.message << "\n";
        return r;
    }

    std::string snapshot(StationFacade& f) { return f.getStatus().message; }

    void scenario1() {
        section("СЦЕНАРИЙ 1: создание и активация модулей");
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade f(center);
        run(f, "help");
        run(f, "build solar \"Солнечная панель\"");
        run(f, "build crew \"Жилой отсек А\"");
        run(f, "activate 0");
        run(f, "activate 1");
        run(f, "status");
    }

    void scenario2() {
        section("СЦЕНАРИЙ 2: повреждение, ремонт и распределение энергии");
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade f(center);
        run(f, "build reactor \"Основной реактор\"");
        run(f, "build crew \"Жилой отсек А\"");
        run(f, "activate 0");
        run(f, "activate 1");
        run(f, "tick 2");
        run(f, "event storm");          // повреждение через внешнее событие ЛР №2
        run(f, "status");
        run(f, "repair 1");
        run(f, "energy 1 15");
        run(f, "status 1");
    }

    void scenario3() {
        section("СЦЕНАРИЙ 3: исследование и перемещение модулей");
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade f(center);
        run(f, "build reactor");
        run(f, "build crew \"Жилой отсек А\"");
        run(f, "build biology \"Биолаборатория\"");
        run(f, "activate 0");
        run(f, "activate 2");
        run(f, "move 2 0");             // лаборатория становится первой, id не меняются
        run(f, "research 0");
        run(f, "tick 3");
        run(f, "status 0");
        run(f, "status");
    }

    void scenario4() {
        section("СЦЕНАРИЙ 4: взаимодействие через посредника");
        CommandCenter center(1000.0, 500.0, 10, 6);
        StationFacade f(center);
        run(f, "build reactor \"Реактор\"");
        run(f, "build biology \"Биолаборатория\"");
        run(f, "build crew \"Жилой отсек А\"");
        run(f, "activate 0");
        run(f, "activate 1");
        run(f, "activate 2");
        run(f, "tick 2");                        // реактор накапливает собственный запас
        std::cout << "\n-- тяжёлое повреждение жилого модуля (подготовлено кодом, не командой) --\n";
        (void)(*center.moduleAt(2) - Damage{ 100.0, DamageType::Physical });
        run(f, "status 2");                      // посредник сам выделил поддержку из запаса реактора
        std::cout << "\n-- лаборатория запрашивает энергию у реактора --\n";
        run(f, "request 1 10");
        run(f, "transfer 0 2 5");
        run(f, "status");
    }

    void scenario5() {
        section("СЦЕНАРИЙ 5: отказы без побочных изменений");
        CommandCenter center(250.0, 500.0, 10, 3);
        StationFacade f(center);
        run(f, "build crew \"Жилой отсек А\"");
        run(f, "activate 0");
        const std::string before = snapshot(f);
        const char* bad[] = {
            "fly 0", "activate", "activate abc", "move 0", "energy 0 -5", "energy 0 много",
            "activate #99", "repair 7", "build tower", "research 0", "energy 0 5000",
            "build \"без закрытой кавычки",
        };
        for (const char* line : bad) run(f, line);
        std::cout << "\nМодуль и ресурсы после всех отказов не изменились: "
                  << (snapshot(f) == before ? "да" : "НЕТ") << "\n";
        std::cout << "\n-- нехватка энергии, затем лимит модулей --\n";
        run(f, "build crew");           // 100 энергии, остаётся 50
        run(f, "build energy");         // нужно 60: энергии не хватает
        run(f, "event cargo");          // +300 энергии
        run(f, "build energy");         // теперь можно: 3 из 3
        run(f, "build energy");         // свободной позиции нет
        std::cout << "\n-- повтор события: каждое применяется один раз --\n";
        run(f, "event cargo");
        run(f, "event cargo");
    }
}  // namespace

void runLab3Demo() {
    scenario1();
    scenario2();
    scenario3();
    scenario4();
    scenario5();
}

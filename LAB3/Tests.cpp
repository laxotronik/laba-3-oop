#include "Tests.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "CommandCenter.h"
#include "Damage.h"
#include "IObserver.h"
#include "LoggingProxy.h"
#include "Modules.h"
#include "Operators.h"
#include "StationFacade.h"

namespace {
    int g_total = 0;
    int g_failed = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++g_total;                                                                     \
        if (cond) std::cout << "  [ OK ] " << #cond << "\n";                           \
        else { ++g_failed; std::cout << "  [FAIL] " << #cond << "  (строка " << __LINE__ << ")\n"; } \
    } while (0)

    void section(const std::string& title) { std::cout << "\n==================== " << title << " ====================\n"; }

    bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
    bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

    // Центр + фасад над ним: одно хранилище модулей и ресурсов, как в приложении.
    struct Fixture {
        CommandCenter center;
        StationFacade facade;
        explicit Fixture(double energy = 1000.0, std::size_t maxModules = 6)
            : center(energy, 500.0, 10, maxModules), facade(center) {}
        Result run(const std::string& line) { return facade.processInput(line); }
        std::string snap() { return facade.getStatus().message; }   // полное состояние для сравнения «до/после»
    };

    struct Recorder : IObserver {
        std::vector<ModuleEventType> got;
        void onModuleEvent(const ModuleEvent& e) override { got.push_back(e.type); }
        int count(ModuleEventType t) const {
            int n = 0;
            for (auto x : got) if (x == t) ++n;
            return n;
        }
    };

    // ---------------------------------------------------------------------------------
    void testChain() {
        section("Цепочка обязанностей: разбор ввода");
        Fixture fx;
        const std::string before = fx.snap();
        Result r = fx.run("fly 0");
        CHECK(!r.ok && contains(r.message, "Неизвестная"));
        const char* known[] = { "activate", "activate x", "activate 1 2", "move 0", "energy 0 abc", "energy 0 -3",
                                "build", "research", "tick 0", "env", "event", "status 1 2", "help me" };
        for (const char* line : known) {
            r = fx.run(line);
            CHECK(!r.ok && !contains(r.message, "Неизвестная"));   // известная команда с плохим аргументом != неизвестная
        }
        CHECK(fx.snap() == before);                                // и ничего не изменилось
        CHECK(fx.run("build crew \"Жилой отсек А\"").ok);
        CHECK(fx.center.moduleAt(0) && fx.center.moduleAt(0)->getName() == "Жилой отсек А");
        CHECK(!fx.run("build \"нет кавычки").ok);
        CHECK(fx.run("   ").ok && fx.run("").message.empty());
        CHECK(fx.run("  BUILD   Energy  ").ok);                   // регистр и пробелы
        CHECK(contains(fx.run("help").message, "build"));
    }

    void testBuild() {
        section("Строительство через прежние фабрики");
        Fixture fx;
        CHECK(fx.run("build crew").ok);
        CHECK(fx.center.getModuleCount() == 1 && near(fx.center.getEnergy(), 900.0));
        CHECK(!fx.center.moduleAt(0)->isActive());
        std::string before = fx.snap();
        CHECK(!fx.run("build tower").ok && fx.snap() == before);

        Fixture poor(50.0);
        CHECK(!poor.run("build crew").ok);
        CHECK(poor.center.getModuleCount() == 0 && near(poor.center.getEnergy(), 50.0));

        Fixture small(1000.0, 2);
        small.run("build crew");
        small.run("build energy");
        before = small.snap();
        Result r = small.run("build energy");
        CHECK(!r.ok && contains(r.message, "лимит") && small.snap() == before);
    }

    void testActivation() {
        section("Активация и деактивация");
        Fixture fx;
        fx.run("build crew");
        fx.run("build research");
        Module* crew = fx.center.moduleAt(0);
        CHECK(fx.run("activate 0").ok && crew->isActive());
        CHECK(fx.run("deactivate 0").ok && !crew->isActive());
        std::string before = fx.snap();
        CHECK(!fx.run("activate #99").ok);
        CHECK(!fx.run("activate 9").ok);
        CHECK(fx.snap() == before);

        (void)(*crew - Damage{ 1000.0 });                          // уничтожен, но ещё в списке
        CHECK(crew->isDestroyed());
        before = fx.snap();
        CHECK(!fx.run("activate 0").ok && fx.snap() == before);    // документированное правило: уничтоженный не включается

        Fixture fz;
        fz.run("build research");
        fz.run("activate 0");
        fz.run("env asteroid");
        fz.run("tick");
        Module* lab = fz.center.moduleAt(0);
        CHECK(lab->isBlocked());
        CHECK(!fz.run("activate 0").ok);                           // заблокированный окружением не включается
        fz.run("env earth");
        CHECK(!lab->isBlocked());
    }

    void testMove() {
        section("Перемещение сохраняет id");
        Fixture fx;
        fx.run("build crew");
        fx.run("build energy");
        fx.run("build research");
        const int id0 = fx.center.moduleAt(0)->getId();
        const int id2 = fx.center.moduleAt(2)->getId();
        CHECK(fx.run("move 2 0").ok);
        CHECK(fx.center.moduleAt(0)->getId() == id2 && fx.center.moduleAt(1)->getId() == id0);
        CHECK(fx.run("move #" + std::to_string(id2) + " 2").ok && fx.center.moduleAt(2)->getId() == id2);
        const std::string before = fx.snap();
        CHECK(!fx.run("move 0 5").ok);
        CHECK(!fx.run("move 7 0").ok);
        CHECK(!fx.run("move #99 0").ok);
        CHECK(fx.snap() == before);
        std::size_t i = 0;
        bool sameOrder = true;
        for (Module& m : fx.center) { sameOrder = sameOrder && (&m == fx.center.moduleAt(i)); ++i; }   // итератор ЛР №1
        CHECK(sameOrder && i == 3);
    }

    void testRepair() {
        section("Ремонт: всё или ничего");
        Fixture fx;
        fx.run("build crew");
        fx.run("activate 0");
        Module* m = fx.center.moduleAt(0);
        CHECK(fx.run("repair 0").ok && near(fx.center.getEnergy(), 900.0));   // чинить нечего: ничего не списано
        (void)(*m - Damage{ 50.0 });
        CHECK(near(m->getHealth(), 100.0));
        CHECK(fx.run("repair 0").ok);
        CHECK(near(m->getHealth(), 150.0) && near(fx.center.getEnergy(), 875.0));   // 50 HP * 0.5 = 25 энергии

        (void)(*m - Damage{ 100.0 });
        fx.center.spendEnergy(fx.center.getEnergy() - 10.0);
        const std::string before = fx.snap();
        CHECK(!fx.run("repair 0").ok);
        CHECK(fx.snap() == before);
        CHECK(near(m->getHealth(), 50.0) && near(fx.center.getEnergy(), 10.0));

        (void)(*m - Damage{ 1000.0 });
        CHECK(!fx.run("repair 0").ok);                             // уничтоженный не чинится
    }

    void testEnergyDistribution() {
        section("Распределение энергии из общего запаса");
        Fixture fx;
        fx.run("build crew");
        Module* m = fx.center.moduleAt(0);
        const double total0 = fx.center.getEnergy() + m->getReserve();
        CHECK(fx.run("energy 0 30").ok);
        CHECK(near(m->getReserve(), 30.0) && near(fx.center.getEnergy(), 870.0));
        CHECK(near(fx.center.getEnergy() + m->getReserve(), total0));          // получение = списание
        const std::string before = fx.snap();
        CHECK(!fx.run("energy 0 80").ok);                                       // в запасе модуля места только 70
        CHECK(fx.snap() == before);

        Fixture poor(250.0);
        poor.run("build crew");
        poor.center.spendEnergy(poor.center.getEnergy() - 5.0);
        const std::string b2 = poor.snap();
        CHECK(!poor.run("energy 0 10").ok && poor.snap() == b2);
        CHECK(poor.center.getEnergy() >= 0.0);
    }

    void testSourcesAndTransfer() {
        section("Посредник: запрос энергии и передача между модулями");
        Fixture fx;
        fx.run("build reactor");
        fx.run("build energy");
        fx.run("build research");
        fx.run("activate 0");
        fx.run("activate 1");
        fx.run("activate 2");
        fx.run("tick 2");
        Module* reactor = fx.center.moduleAt(0);
        Module* panel = fx.center.moduleAt(1);
        Module* lab = fx.center.moduleAt(2);
        const double rr = reactor->getReserve();
        const double sum0 = rr + panel->getReserve() + lab->getReserve();
        CHECK(fx.run("request 2 10").ok);
        CHECK(near(lab->getReserve(), 10.0) && near(reactor->getReserve(), rr - 10.0));   // донор: у кого запас больше
        CHECK(near(sum0, reactor->getReserve() + panel->getReserve() + lab->getReserve()));
        std::string before = fx.snap();
        CHECK(!fx.run("request 2 500").ok && fx.snap() == before);                         // не помещается
        CHECK(!fx.run("request 2 85").ok && fx.snap() == before);                          // источники не покроют

        CHECK(fx.run("transfer 0 1 5").ok);
        CHECK(near(sum0, reactor->getReserve() + panel->getReserve() + lab->getReserve()));
        before = fx.snap();
        CHECK(!fx.run("transfer 0 0 1").ok);
        CHECK(!fx.run("transfer 0 1 500").ok);
        CHECK(!fx.run("transfer 0 #99 1").ok);
        CHECK(fx.snap() == before);
        (void)(*panel - Damage{ 1000.0 });
        before = fx.snap();
        CHECK(!fx.run("transfer 0 1 1").ok && fx.snap() == before);                        // получатель уничтожен
    }

    void testResearch() {
        section("Запуск исследования");
        Fixture fx;
        fx.run("build crew");
        fx.run("build research");
        CHECK(!fx.run("research 1").ok);                           // не активен
        fx.run("activate 1");
        CHECK(!fx.run("research 0").ok);                           // не исследовательский
        const double e0 = fx.center.getEnergy();
        CHECK(fx.run("research 1").ok && near(fx.center.getEnergy(), e0 - 25.0));
        auto* lab = dynamic_cast<ResearchModule*>(fx.center.moduleAt(1));
        CHECK(lab != nullptr && lab->researchSessionTicks() == 3);
        const std::string before = fx.snap();
        CHECK(!fx.run("research 1").ok && fx.snap() == before);    // уже идёт
        fx.run("tick 3");
        CHECK(lab->researchSessionTicks() == 0 && near(lab->getResearchPoints(), 6.0));   // 3 хода по 2.0

        Fixture poor(130.0);
        poor.run("build research");
        poor.run("activate 0");
        poor.center.spendEnergy(poor.center.getEnergy() - 10.0);
        const std::string b2 = poor.snap();
        CHECK(!poor.run("research 0").ok && poor.snap() == b2);
    }

    void testMediatorObservesDamage() {
        section("Посредник получает уведомления о повреждении");
        Fixture fx;
        fx.run("build reactor");
        fx.run("build crew");
        fx.run("activate 0");
        fx.run("activate 1");
        fx.run("tick 2");
        Module* reactor = fx.center.moduleAt(0);
        Module* crew = fx.center.moduleAt(1);
        const double rr = reactor->getReserve();
        (void)(*crew - Damage{ 10.0 });                            // лёгкое повреждение: поддержки нет
        CHECK(near(crew->getReserve(), 0.0));
        (void)(*crew - Damage{ 100.0 });                           // критическое: автоматическое распределение
        CHECK(near(crew->getReserve(), 10.0) && near(reactor->getReserve(), rr - 10.0));

        Fixture lone;
        lone.run("build crew");
        lone.run("activate 0");
        (void)(*lone.center.moduleAt(0) - Damage{ 140.0 });        // источников нет: ничего не падает и не списывается
        CHECK(near(lone.center.moduleAt(0)->getReserve(), 0.0));
    }

    void testDestroyedOnce() {
        section("Повторное событие Destroyed не освобождает место дважды");
        Fixture fx(1000.0, 2);
        fx.run("build crew");
        fx.run("activate 0");
        Module* m = fx.center.moduleAt(0);
        Recorder rec;
        m->subscribe(&rec);
        (void)(*m - Damage{ 1e6 });
        (void)(*m - Damage{ 10.0 });                               // по уничтоженному ничего не происходит
        CHECK(rec.count(ModuleEventType::Destroyed) == 1 && rec.count(ModuleEventType::Damaged) == 1);
        CHECK(fx.center.getModuleCount() == 1);                    // удаление отложено до безопасного момента
        fx.run("tick");
        CHECK(fx.center.getModuleCount() == 0);
        CHECK(fx.run("build energy").ok && fx.run("build energy").ok && !fx.run("build energy").ok);   // лимит 2, а не 3
    }

    void testInvariants() {
        section("Инварианты: энергия не отрицательна, смена окружения, просмотр");
        Fixture fx(150.0);
        fx.run("build crew");
        fx.run("activate 0");
        fx.run("tick 20");
        CHECK(fx.center.getEnergy() >= 0.0 && fx.center.getOxygen() >= 0.0);

        Fixture env;
        env.run("env deep");
        env.run("env deep");
        env.run("env deep");
        CHECK(near(env.center.getEnvironment().getEnergyModifier(), 1.5));   // не 1.5^3
        env.run("env earth");
        CHECK(near(env.center.getEnvironment().getEnergyModifier(), 1.0));
        CHECK(!env.run("env mars").ok);

        Fixture view;
        view.run("build crew");
        view.run("activate 0");
        const std::string before = view.snap();
        view.run("status");
        view.run("status 0");
        CHECK(view.snap() == before && view.center.getTurn() == 0 && near(view.center.getTotalDamage(), 0.0));
        CHECK(!view.run("status 5").ok);
    }

    void testEventsApplyOnce() {
        section("Одно событие учитывается один раз");
        Fixture fx;
        fx.run("build reactor");
        fx.run("build crew");
        fx.run("build research");
        fx.run("build energy");
        for (int i = 0; i < 4; ++i) fx.run("activate " + std::to_string(i));
        std::vector<double> before;
        for (Module& m : fx.center) before.push_back(m.getHealth());
        const double d0 = fx.center.getTotalDamage();
        CHECK(fx.run("event storm").ok);
        double lost = 0.0;
        std::size_t i = 0;
        for (Module& m : fx.center) lost += before[i++] - m.getHealth();
        CHECK(near(fx.center.getTotalDamage() - d0, lost));        // урон в учёте центра равен потере здоровья

        const double e0 = fx.center.getEnergy(), o0 = fx.center.getOxygen();
        const int s0 = fx.center.getSafetyLevel();
        CHECK(fx.run("event cargo").ok);
        CHECK(near(fx.center.getEnergy(), e0 + 300.0) && near(fx.center.getOxygen(), o0 + 100.0) &&
              fx.center.getSafetyLevel() == s0 + 2);
        CHECK(fx.run("event cargo").ok && near(fx.center.getEnergy(), e0 + 600.0));   // новое событие даёт новый эффект
        CHECK(!fx.run("event comet").ok);
    }

    void testCopyIsIndependent() {
        section("Копия центра независима и не получает чужих подписок");
        Fixture fx;
        fx.run("build reactor");
        fx.run("build crew");
        fx.run("activate 0");
        fx.run("activate 1");
        fx.run("tick 2");
        CommandCenter copy(fx.center);
        const double crewReserve = fx.center.findModule(2)->getReserve();
        const double reactorReserve = fx.center.findModule(1)->getReserve();
        (void)(*copy.findModule(2) - Damage{ 100.0 });
        CHECK(near(fx.center.findModule(2)->getReserve(), crewReserve));      // посредник оригинала событий копии не видит
        CHECK(near(fx.center.findModule(1)->getReserve(), reactorReserve));
        CHECK(near(fx.center.getTotalDamage(), 0.0) && near(copy.getTotalDamage(), 100.0));
    }
}  // namespace

int runTests() {
    LoggingProxy::setEnabled(false);   // тесты не засоряют вывод журналом
    testChain();
    testBuild();
    testActivation();
    testMove();
    testRepair();
    testEnergyDistribution();
    testSourcesAndTransfer();
    testResearch();
    testMediatorObservesDamage();
    testDestroyedOnce();
    testInvariants();
    testEventsApplyOnce();
    testCopyIsIndependent();
    LoggingProxy::setEnabled(true);
    std::cout << "\nПроверок: " << g_total << ", провалено: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
}

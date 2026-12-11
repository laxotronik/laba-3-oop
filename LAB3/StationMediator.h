#pragma once
#include <string>

#include "IObserver.h"
#include "ModuleRef.h"
#include "Result.h"

class CommandCenter;
class Module;
class ModuleFactory;

// Посредник: единственное место, где модули «взаимодействуют» друг с другом и с общим запасом станции.
// Модули не держат ссылок друг на друга: энергия идёт «модуль → посредник → модуль».
// Каждая операция сначала проверяет возможность целиком, затем меняет состояние (всё или ничего).
class StationMediator : public IObserver {
public:
    explicit StationMediator(CommandCenter& center);

    Result repair(const ModuleRef& ref);                                              // общий запас -> здоровье
    Result distributeEnergy(const ModuleRef& ref, double amount);                     // общий запас -> запас модуля
    Result requestEnergy(const ModuleRef& requester, double amount);                  // источники энергии -> запас модуля
    Result transferEnergy(const ModuleRef& from, const ModuleRef& to, double amount); // модуль -> модуль
    Result startResearch(const ModuleRef& ref);                                       // общий запас -> сессия исследования
    Result build(const ModuleFactory& factory, const std::string& name);              // общий запас -> новый модуль

    // Наблюдатель: на повреждение посредник реагирует автоматической поддержкой энергией.
    void onModuleEvent(const ModuleEvent& event) override;

    // Стоимость и пороги: единицы энергии те же, что у центра (учебные у.е.)
    static constexpr double kRepairCostPerHp = 0.5;
    static constexpr double kResearchCost = 25.0;
    static constexpr int kResearchTicks = 3;
    static constexpr double kCriticalHealthRatio = 0.5;
    static constexpr double kAutoSupportEnergy = 10.0;

private:
    bool pullFromSources(Module& target, double amount, std::string& report, std::string& error);
    static std::string notFound(const ModuleRef& ref);

    CommandCenter& center_;
};

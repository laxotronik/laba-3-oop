#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <string>

#include "CommandCenter.h"
#include "Handler.h"
#include "ModuleCatalog.h"
#include "ModuleRef.h"
#include "Result.h"
#include "StationMediator.h"

// Фасад: единый прикладной вход управления станцией.
// Сам ничего не считает: простые действия отдаёт центру, согласование нескольких объектов посреднику,
// разбор текста цепочке обязанностей. Центр один (внедряется снаружи), второго хранилища нет.
class StationFacade {
public:
    explicit StationFacade(CommandCenter& center);
    ~StationFacade();
    StationFacade(const StationFacade&) = delete;             // фасад привязан к конкретному центру
    StationFacade& operator=(const StationFacade&) = delete;

    // --- модули ---
    Result activateModule(const ModuleRef& ref);
    Result deactivateModule(const ModuleRef& ref);
    Result moveModule(const ModuleRef& ref, std::size_t toIndex);
    Result repairModule(const ModuleRef& ref);

    // --- станция ---
    Result distributeEnergy(const ModuleRef& ref, double amount);
    Result requestEnergy(const ModuleRef& requester, double amount);
    Result transferEnergy(const ModuleRef& from, const ModuleRef& to, double amount);
    Result startResearch(const ModuleRef& ref);
    Result buildModule(const std::string& type, const std::string& name);
    Result getStatus(const std::optional<ModuleRef>& ref = std::nullopt);

    // --- окружение и события ЛР №2 ---
    Result advance(int ticks);
    Result setEnvironment(const std::string& name);
    Result triggerEvent(const std::string& name);

    Result help() const;

    // Точка входа для текстовых команд: цепочка разбирает, команда выполняется здесь.
    Result processInput(const std::string& input);

private:
    static std::string notFound(const ModuleRef& ref);

    CommandCenter& center_;
    StationMediator mediator_;
    ModuleCatalog catalog_;
    std::unique_ptr<Handler> chain_;
    unsigned eventSeed_ = 1;
};

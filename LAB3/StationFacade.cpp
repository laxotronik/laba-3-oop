#include "StationFacade.h"

#include <exception>
#include <sstream>

#include "Environments.h"
#include "ExternalObjects.h"
#include "Handlers.h"
#include "LoggingProxy.h"

using LP = LoggingProxy;

StationFacade::StationFacade(CommandCenter& center) : center_(center), mediator_(center) {
    center_.setAuxObserver(&mediator_);   // посредник получает те же события, что и центр

    // Цепочка: модули -> станция -> мир -> справка/состояние -> (неизвестная команда)
    auto first = std::make_unique<ModuleCommandsHandler>();
    Handler& station = first->setNext(std::make_unique<StationCommandsHandler>());
    Handler& world = station.setNext(std::make_unique<WorldCommandsHandler>());
    world.setNext(std::make_unique<InfoCommandsHandler>());
    chain_ = std::move(first);
}

StationFacade::~StationFacade() { center_.setAuxObserver(nullptr); }

std::string StationFacade::notFound(const ModuleRef& ref) { return "Модуль не найден: " + ref.toString(); }

// ---------------- простые действия: прямое делегирование центру ----------------
Result StationFacade::activateModule(const ModuleRef& ref) {
    Module* m = ref.resolve(center_);
    if (!m) return Result::failure(notFound(ref));
    if (m->isDestroyed()) return Result::failure(m->label() + " уничтожен: активация невозможна");
    if (m->isBlocked())
        return Result::failure(m->label() + " заблокирован окружением: активация невозможна до смены окружения");
    if (m->isActive()) return Result::success(m->label() + " уже активен");
    m->activate();
    return Result::success(m->label() + " активирован");
}

Result StationFacade::deactivateModule(const ModuleRef& ref) {
    Module* m = ref.resolve(center_);
    if (!m) return Result::failure(notFound(ref));
    if (m->isDestroyed()) return Result::failure(m->label() + " уничтожен");
    if (!m->isActive()) return Result::success(m->label() + " уже выключен");
    m->deactivate();
    return Result::success(m->label() + " выключен");
}

Result StationFacade::moveModule(const ModuleRef& ref, std::size_t toIndex) {
    Module* m = ref.resolve(center_);
    if (!m) return Result::failure(notFound(ref));
    if (toIndex >= center_.getModuleCount())
        return Result::failure("Позиция " + std::to_string(toIndex) + " вне диапазона 0.." +
            std::to_string(center_.getModuleCount() - 1));
    const std::size_t from = *center_.indexOf(m->getId());
    if (from == toIndex) return Result::success(m->label() + " уже на позиции " + std::to_string(toIndex));
    center_.moveModule(from, toIndex);
    return Result::success(m->label() + " перемещён: позиция " + std::to_string(from) + " → " + std::to_string(toIndex));
}

// ---------------- согласование нескольких объектов: посредник ----------------
Result StationFacade::repairModule(const ModuleRef& ref) { return mediator_.repair(ref); }
Result StationFacade::distributeEnergy(const ModuleRef& ref, double amount) { return mediator_.distributeEnergy(ref, amount); }
Result StationFacade::requestEnergy(const ModuleRef& r, double amount) { return mediator_.requestEnergy(r, amount); }
Result StationFacade::transferEnergy(const ModuleRef& from, const ModuleRef& to, double amount) {
    return mediator_.transferEnergy(from, to, amount);
}
Result StationFacade::startResearch(const ModuleRef& ref) { return mediator_.startResearch(ref); }

Result StationFacade::buildModule(const std::string& type, const std::string& name) {
    const ModuleFactory* factory = catalog_.find(type);
    if (!factory) return Result::failure("Неизвестный тип модуля '" + type + "'. Доступны: " + catalog_.typesList());
    return mediator_.build(*factory, name);
}

// ---------------- состояние (ничего не меняет) ----------------
Result StationFacade::getStatus(const std::optional<ModuleRef>& ref) {
    if (ref) {
        Module* m = ref->resolve(center_);
        if (!m) return Result::failure(notFound(*ref));
        return Result::success(m->describe());
    }
    std::ostringstream os;
    os << "===== Состояние станции =====\n"
       << "Ход: " << center_.getTurn() << " | Окружение: " << center_.getEnvironment().getName()
       << " (энергия ×" << LP::fmt(center_.getEnvironment().getEnergyModifier(), 2) << ")\n"
       << "Энергия: " << LP::fmt(center_.getEnergy()) << " | Кислород: " << LP::fmt(center_.getOxygen())
       << " | Безопасность: " << center_.getSafetyLevel() << "\n"
       << "Урон всего: " << LP::fmt(center_.getTotalDamage()) << " | Модули: "
       << center_.getModuleCount() << "/" << center_.getMaxModules() << "\n";
    std::size_t i = 0;
    for (const Module& m : static_cast<const CommandCenter&>(center_)) {
        if (i > 0) os << "\n";
        os << "  [" << i << "] " << m.describe();
        ++i;
    }
    return Result::success(os.str());
}

// ---------------- окружение и внешние события ----------------
Result StationFacade::advance(int ticks) {
    if (ticks < 1 || ticks > 100) return Result::failure("Число ходов должно быть от 1 до 100");
    for (int i = 0; i < ticks; ++i) center_.tick();
    return Result::success("Прошло ходов: " + std::to_string(ticks) + ". Сейчас ход " + std::to_string(center_.getTurn()));
}

Result StationFacade::setEnvironment(const std::string& name) {
    std::shared_ptr<Environment> env;
    if (name == "earth") env = std::make_shared<EarthOrbit>();
    else if (name == "deep") env = std::make_shared<DeepSpace>();
    else if (name == "asteroid") env = std::make_shared<AsteroidField>();
    else return Result::failure("Неизвестное окружение '" + name + "'. Доступны: earth, deep, asteroid");
    center_.setEnvironment(std::move(env));   // новый прокси: модификаторы не накапливаются
    return Result::success("Окружение: " + center_.getEnvironment().getName());
}

Result StationFacade::triggerEvent(const std::string& name) {
    std::unique_ptr<ExternalObject> object;
    if (name == "storm") object = std::make_unique<SolarStorm>(6.0);
    else if (name == "meteors") object = std::make_unique<MeteorShower>(60.0, eventSeed_++);
    else if (name == "cargo") object = std::make_unique<CargoContainer>(ResourcePackage{ 300.0, 100.0, 2 });
    else if (name == "anomaly") object = std::make_unique<SpaceAnomaly>(2.0, eventSeed_++);
    else return Result::failure("Неизвестное событие '" + name + "'. Доступны: storm, meteors, cargo, anomaly");
    const double damageBefore = center_.getTotalDamage();
    const double energyBefore = center_.getEnergy();
    center_.handleExternalObject(*object);   // каждое событие применяется ровно один раз
    return Result::success("Событие " + name + " обработано. Урон: +" + LP::fmt(center_.getTotalDamage() - damageBefore) +
        ", энергия станции: " + LP::fmt(center_.getEnergy() - energyBefore));
}

Result StationFacade::help() const {
    return Result::success(
        "Модуль задаётся позицией в списке (0, 1, ...) или id (#5).\n"
        "  build <тип> [\"Название\"]       построить модуль (типы: " + catalog_.typesList() + ")\n"
        "  activate <модуль>              включить\n"
        "  deactivate <модуль>            выключить\n"
        "  move <модуль> <позиция>        переместить на позицию в списке\n"
        "  repair <модуль>                полный ремонт (0.5 энергии за 1 HP)\n"
        "  energy <модуль> <кол-во>       выдать энергию из общего запаса в запас модуля\n"
        "  request <модуль> <кол-во>      запросить энергию у источников (реактор, панели)\n"
        "  transfer <откуда> <куда> <кол-во>  передать энергию между модулями\n"
        "  research <модуль>              запустить исследование (25 энергии, 3 хода)\n"
        "  status [модуль]                состояние станции или одного модуля\n"
        "  tick [n]                       пройти n ходов\n"
        "  env <earth|deep|asteroid>      сменить окружение\n"
        "  event <storm|meteors|cargo|anomaly>  внешнее событие\n"
        "  help                           эта справка\n"
        "  exit                           выход");
}

// ---------------- текстовый вход ----------------
Result StationFacade::processInput(const std::string& input) {
    if (input.find_first_not_of(" \t\r\n") == std::string::npos) return Result::success();
    try {
        ParseResult parsed = chain_->handle(input);
        if (!parsed.ok()) return Result::failure(parsed.error);
        return parsed.command->execute(*this);
    }
    catch (const std::exception& e) {
        return Result::failure(std::string("Внутренняя ошибка: ") + e.what());
    }
}

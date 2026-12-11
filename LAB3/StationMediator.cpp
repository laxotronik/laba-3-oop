#include "StationMediator.h"

#include <algorithm>
#include <sstream>
#include <vector>

#include "CommandCenter.h"
#include "LoggingProxy.h"
#include "ModuleFactory.h"

using LS = LogSource;
using LP = LoggingProxy;

namespace {
    constexpr double kEps = 1e-9;
}

StationMediator::StationMediator(CommandCenter& center) : center_(center) {}

std::string StationMediator::notFound(const ModuleRef& ref) { return "Модуль не найден: " + ref.toString(); }

// ---------- ремонт ----------
Result StationMediator::repair(const ModuleRef& ref) {
    Module* m = ref.resolve(center_);
    if (!m) return Result::failure(notFound(ref));
    if (m->isDestroyed()) return Result::failure(m->label() + " уничтожен: ремонт невозможен");
    const double missing = m->getMaxHealth() - m->getHealth();
    if (missing <= kEps) return Result::success(m->label() + " не нуждается в ремонте");
    const double cost = missing * kRepairCostPerHp;
    if (center_.getEnergy() + kEps < cost)
        return Result::failure("Недостаточно энергии для ремонта " + m->label() + ": нужно " + LP::fmt(cost) +
            ", есть " + LP::fmt(center_.getEnergy()));
    center_.spendEnergy(std::min(cost, center_.getEnergy()));
    m->repair(missing);
    LP::log(LS::CENTER, "Mediator: " + m->label() + " отремонтирован (+" + LP::fmt(missing) + " HP)");
    return Result::success(m->label() + " отремонтирован: +" + LP::fmt(missing) + " HP за " + LP::fmt(cost) + " энергии");
}

// ---------- выдача энергии из общего запаса ----------
Result StationMediator::distributeEnergy(const ModuleRef& ref, double amount) {
    Module* m = ref.resolve(center_);
    if (!m) return Result::failure(notFound(ref));
    if (m->isDestroyed()) return Result::failure(m->label() + " уничтожен: энергию выделить нельзя");
    const double room = Module::reserveCapacity() - m->getReserve();
    if (amount > room + kEps)
        return Result::failure("В запасе " + m->label() + " нет места: свободно " + LP::fmt(room) + ", просили " + LP::fmt(amount));
    if (amount > center_.getEnergy() + kEps)
        return Result::failure("Недостаточно энергии на станции: есть " + LP::fmt(center_.getEnergy()) + ", просили " + LP::fmt(amount));
    center_.spendEnergy(std::min(amount, center_.getEnergy()));
    m->addReserve(amount);
    LP::log(LS::CENTER, "Mediator: " + m->label() + " получил " + LP::fmt(amount) + " энергии из общего запаса");
    return Result::success(m->label() + " получил " + LP::fmt(amount) + " энергии (запас модуля " + LP::fmt(m->getReserve()) + ")");
}

// ---------- запрос энергии у источников ----------
// Сначала собираем доноров и проверяем, хватит ли всем вместе; списываем только после проверки.
bool StationMediator::pullFromSources(Module& target, double amount, std::string& report, std::string& error) {
    const double room = Module::reserveCapacity() - target.getReserve();
    if (amount > room + kEps) {
        error = "В запасе " + target.label() + " нет места: свободно " + LP::fmt(room) + ", просили " + LP::fmt(amount);
        return false;
    }
    std::vector<Module*> donors;
    for (Module& m : center_)
        if (&m != &target && !m.isDestroyed() && m.isEnergySource() && m.getReserve() > 0.0) donors.push_back(&m);
    std::stable_sort(donors.begin(), donors.end(), [](const Module* a, const Module* b) { return a->getReserve() > b->getReserve(); });
    double total = 0.0;
    for (const Module* d : donors) total += d->getReserve();
    if (total + kEps < amount) {
        error = "Источники энергии не могут выдать " + LP::fmt(amount) + ": в запасах всего " + LP::fmt(total);
        return false;
    }
    double left = amount;
    std::ostringstream os;
    for (Module* d : donors) {
        if (left <= kEps) break;
        const double take = std::min(left, d->getReserve());
        d->withdrawReserve(take);
        target.addReserve(take);
        left -= take;
        os << (os.tellp() > 0 ? ", " : "") << d->label() << " (" << LP::fmt(take) << ")";
    }
    report = os.str();
    return true;
}

Result StationMediator::requestEnergy(const ModuleRef& requester, double amount) {
    Module* m = requester.resolve(center_);
    if (!m) return Result::failure(notFound(requester));
    if (m->isDestroyed()) return Result::failure(m->label() + " уничтожен: энергию получить нельзя");
    std::string report, error;
    if (!pullFromSources(*m, amount, report, error)) return Result::failure(error);
    LP::log(LS::CENTER, "Mediator: " + m->label() + " запросил " + LP::fmt(amount) + " энергии у источников: " + report);
    return Result::success(m->label() + " получил " + LP::fmt(amount) + " энергии от: " + report);
}

// ---------- передача между двумя модулями ----------
Result StationMediator::transferEnergy(const ModuleRef& fromRef, const ModuleRef& toRef, double amount) {
    Module* from = fromRef.resolve(center_);
    Module* to = toRef.resolve(center_);
    if (!from) return Result::failure(notFound(fromRef));
    if (!to) return Result::failure(notFound(toRef));
    if (from == to) return Result::failure("Отправитель и получатель совпадают: " + from->label());
    if (from->isDestroyed()) return Result::failure(from->label() + " уничтожен: передача невозможна");
    if (to->isDestroyed()) return Result::failure(to->label() + " уничтожен: передача невозможна");
    if (amount > from->getReserve() + kEps)
        return Result::failure("В запасе " + from->label() + " только " + LP::fmt(from->getReserve()) + ", просили " + LP::fmt(amount));
    const double room = Module::reserveCapacity() - to->getReserve();
    if (amount > room + kEps)
        return Result::failure("В запасе " + to->label() + " нет места: свободно " + LP::fmt(room) + ", просили " + LP::fmt(amount));
    from->withdrawReserve(std::min(amount, from->getReserve()));
    to->addReserve(amount);
    LP::log(LS::CENTER, "Mediator: " + from->label() + " → " + to->label() + ": " + LP::fmt(amount) + " энергии");
    return Result::success(from->label() + " передал " + LP::fmt(amount) + " энергии модулю " + to->label());
}

// ---------- исследование ----------
Result StationMediator::startResearch(const ModuleRef& ref) {
    Module* m = ref.resolve(center_);
    if (!m) return Result::failure(notFound(ref));
    if (m->isDestroyed()) return Result::failure(m->label() + " уничтожен: исследование невозможно");
    if (!m->isResearch()) return Result::failure(m->label() + " не исследовательский модуль");
    if (m->isBlocked()) return Result::failure(m->label() + " заблокирован окружением: исследование невозможно");
    if (!m->isActive()) return Result::failure(m->label() + " не активен: сначала activate");
    if (m->researchSessionTicks() > 0)
        return Result::failure("Исследование в " + m->label() + " уже идёт (осталось ходов: " + std::to_string(m->researchSessionTicks()) + ")");
    if (center_.getEnergy() + kEps < kResearchCost)
        return Result::failure("Недостаточно энергии для исследования: нужно " + LP::fmt(kResearchCost) + ", есть " + LP::fmt(center_.getEnergy()));
    center_.spendEnergy(std::min(kResearchCost, center_.getEnergy()));
    if (!m->startResearchSession(kResearchTicks)) {          // после проверок не должно случаться
        center_.receiveResources(ResourcePackage{ kResearchCost, 0.0, 0 });   // откат: ничего не потеряно
        return Result::failure("Не удалось запустить исследование в " + m->label());
    }
    LP::log(LS::CENTER, "Mediator: запущено исследование в " + m->label());
    return Result::success("Исследование запущено в " + m->label() + ": " + std::to_string(kResearchTicks) +
        " хода с удвоенным выходом, списано " + LP::fmt(kResearchCost) + " энергии");
}

// ---------- строительство ----------
Result StationMediator::build(const ModuleFactory& factory, const std::string& name) {
    if (center_.getModuleCount() >= center_.getMaxModules())
        return Result::failure("Свободной позиции нет: достигнут лимит модулей (" + std::to_string(center_.getMaxModules()) + ")");
    const double cost = factory.cost();
    if (center_.getEnergy() + kEps < cost)
        return Result::failure("Недостаточно энергии для постройки " + factory.typeName() + ": нужно " + LP::fmt(cost) +
            ", есть " + LP::fmt(center_.getEnergy()));
    Module* m = center_.createModule(factory, /*activate=*/false);
    if (!m) return Result::failure("Не удалось построить " + factory.typeName());
    m->setName(name.empty() ? factory.typeName() : name);
    return Result::success("Построен " + m->label() + " «" + m->getName() + "» на позиции " +
        std::to_string(center_.getModuleCount() - 1) + ", списано " + LP::fmt(cost) + " энергии. Модуль выключен: activate");
}

// ---------- реакция на события ----------
void StationMediator::onModuleEvent(const ModuleEvent& e) {
    if (e.type != ModuleEventType::Damaged) return;
    LP::log(LS::CENTER, "Mediator: уведомление о повреждении модуля #" + std::to_string(e.moduleId) + " (урон " + LP::fmt(e.damage) + ")");
    Module* m = center_.findModule(e.moduleId);
    if (!m || m->isDestroyed()) return;
    // Автоматическая поддержка: сильно повреждённый модуль с пустым запасом получает энергию от источников.
    // Здесь только переносится энергия: модули не добавляются и не удаляются, обход центра не ломается.
    if (m->getHealthRatio() < kCriticalHealthRatio && m->getReserve() < kAutoSupportEnergy) {
        std::string report, error;
        if (pullFromSources(*m, kAutoSupportEnergy, report, error))
            LP::log(LS::CENTER, "Mediator: автоматическое распределение: " + m->label() + " +" + LP::fmt(kAutoSupportEnergy) + " от " + report);
        else
            LP::log(LS::CENTER, "Mediator: автоматическая поддержка " + m->label() + " невозможна: " + error);
    }
}

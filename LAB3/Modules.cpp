#include "Modules.h"

#include "LoggingProxy.h"

EnergyModule::EnergyModule(int id) : Module(id, ModuleTypeRegistry::get("Energy"), ModuleKind::Energy) {}
double EnergyModule::energyProduction() const {
    return isOperational() ? 30.0 * getEfficiency() * getHealthRatio() : 0.0;
}

ReactorModule::ReactorModule(int id) : Module(id, ModuleTypeRegistry::get("Reactor"), ModuleKind::Reactor) {}
double ReactorModule::energyProduction() const {
    return isOperational() ? 80.0 * getEfficiency() * getHealthRatio() : 0.0;
}

CrewModule::CrewModule(int id) : Module(id, ModuleTypeRegistry::get("Crew"), ModuleKind::Crew) {}

ResearchModule::ResearchModule(int id) : Module(id, ModuleTypeRegistry::get("Research"), ModuleKind::Research) {}
void ResearchModule::work() {
    if (!isOperational()) return;
    points_ += getEfficiency() * getHealthRatio() * (sessionTicks_ > 0 ? kSessionBoost : 1.0);
    if (sessionTicks_ > 0) --sessionTicks_;
}

bool ResearchModule::startResearchSession(int ticks) {
    if (ticks <= 0 || sessionTicks_ > 0 || !isOperational()) return false;
    sessionTicks_ = ticks;
    return true;
}

std::string ResearchModule::describe() const {
    return Module::describe() + " {очки " + LoggingProxy::fmt(points_, 2) +
        ", сессия " + std::to_string(sessionTicks_) + "}";
}
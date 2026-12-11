#include "ModuleCatalog.h"

ModuleCatalog::ModuleCatalog() {
    factories_["energy"] = std::make_unique<EnergyModuleFactory>();
    factories_["reactor"] = std::make_unique<ReactorModuleFactory>();
    factories_["crew"] = std::make_unique<CrewModuleFactory>();
    factories_["research"] = std::make_unique<ResearchModuleFactory>();
    aliases_["solar"] = "energy";
    aliases_["biology"] = "research";
}

const ModuleFactory* ModuleCatalog::find(const std::string& type) const {
    auto alias = aliases_.find(type);
    auto it = factories_.find(alias == aliases_.end() ? type : alias->second);
    return it == factories_.end() ? nullptr : it->second.get();
}

std::string ModuleCatalog::typesList() const {
    return "energy (solar), reactor, crew, research (biology)";
}

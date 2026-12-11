#pragma once
#include <map>
#include <memory>
#include <string>

#include "ModuleFactory.h"

// Какие типы модулей можно строить: прежние фабрики ЛР №2 по именам из команды build.
class ModuleCatalog {
public:
    ModuleCatalog();
    const ModuleFactory* find(const std::string& type) const;   // nullptr, если типа нет
    std::string typesList() const;

private:
    std::map<std::string, std::unique_ptr<ModuleFactory>> factories_;
    std::map<std::string, std::string> aliases_;   // solar -> energy, biology -> research
};

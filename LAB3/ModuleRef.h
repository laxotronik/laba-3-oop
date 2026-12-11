#pragma once
#include <string>

class CommandCenter;
class Module;

// Ссылка на модуль из пользовательского ввода: "2" = позиция в списке станции, "#5" = id модуля.
struct ModuleRef {
    enum class Kind { Index, Id };
    Kind kind = Kind::Index;
    long value = 0;

    static ModuleRef byIndex(long v) { return ModuleRef{ Kind::Index, v }; }
    static ModuleRef byId(long v) { return ModuleRef{ Kind::Id, v }; }

    Module* resolve(CommandCenter& center) const;   // nullptr, если такого модуля нет
    std::string toString() const;
};

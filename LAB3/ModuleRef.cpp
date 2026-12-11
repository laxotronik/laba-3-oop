#include "ModuleRef.h"

#include <climits>

#include "CommandCenter.h"

Module* ModuleRef::resolve(CommandCenter& center) const {
    if (value < 0) return nullptr;
    if (kind == Kind::Index) return center.moduleAt(static_cast<std::size_t>(value));
    if (value > INT_MAX) return nullptr;
    return center.findModule(static_cast<int>(value));
}

std::string ModuleRef::toString() const {
    return kind == Kind::Id ? "#" + std::to_string(value) : "позиция " + std::to_string(value);
}

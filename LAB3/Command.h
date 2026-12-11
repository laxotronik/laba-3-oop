#pragma once
#include <string>

#include "Result.h"

class StationFacade;

// Команда: действие пользователя как объект с параметрами.
// Разбирает ввод цепочка обязанностей, выполняет фасад; бизнес-логики в команде нет.
class Command {
public:
    virtual ~Command() = default;
    virtual Result execute(StationFacade& facade) const = 0;
    virtual std::string name() const = 0;
};

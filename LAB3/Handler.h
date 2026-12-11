#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Command.h"

// Итог разбора строки: либо готовая команда, либо понятная ошибка.
struct ParseResult {
    std::unique_ptr<Command> command;
    std::string error;
    bool ok() const { return command != nullptr; }
};

// Цепочка обязанностей: каждый обработчик знает свою группу команд.
// Не своя команда передаётся дальше; в конце цепочки команда считается неизвестной.
class Handler {
public:
    virtual ~Handler() = default;

    Handler& setNext(std::unique_ptr<Handler> next);   // возвращает следующего: цепочку можно строить подряд
    ParseResult handle(const std::string& line) const;

protected:
    virtual bool owns(const std::string& verb) const = 0;
    virtual ParseResult parse(const std::string& verb, const std::vector<std::string>& args) const = 0;

    static ParseResult fail(std::string message);
    static ParseResult done(std::unique_ptr<Command> command);

private:
    ParseResult dispatch(const std::string& verb, const std::vector<std::string>& args) const;
    std::unique_ptr<Handler> next_;
};

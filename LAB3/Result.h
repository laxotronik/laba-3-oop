#pragma once
#include <string>
#include <utility>

// Результат любой прикладной операции: успех/отказ и понятное сообщение.
// Ошибки пользователя (нет модуля, мало энергии) не исключения, а обычный отказ без побочных эффектов.
struct Result {
    bool ok = true;
    std::string message;

    static Result success(std::string message = {}) { return Result{ true, std::move(message) }; }
    static Result failure(std::string message) { return Result{ false, std::move(message) }; }
};

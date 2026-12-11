#include "Handler.h"

#include <cctype>

namespace {
    // Делит строку на слова; текст в двойных кавычках остаётся одним словом.
    bool tokenize(const std::string& line, std::vector<std::string>& out, std::string& error) {
        std::string cur;
        bool inQuotes = false, hasToken = false;
        for (char c : line) {
            if (c == '"') { inQuotes = !inQuotes; hasToken = true; continue; }
            if (!inQuotes && std::isspace(static_cast<unsigned char>(c))) {
                if (hasToken) { out.push_back(cur); cur.clear(); hasToken = false; }
                continue;
            }
            cur += c;
            hasToken = true;
        }
        if (inQuotes) { error = "Незакрытая кавычка в команде"; return false; }
        if (hasToken) out.push_back(cur);
        return true;
    }

    std::string lower(std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));   // только ASCII
        return s;
    }
}  // namespace

Handler& Handler::setNext(std::unique_ptr<Handler> next) {
    next_ = std::move(next);
    return *next_;
}

ParseResult Handler::fail(std::string message) { return ParseResult{ nullptr, std::move(message) }; }
ParseResult Handler::done(std::unique_ptr<Command> command) { return ParseResult{ std::move(command), {} }; }

ParseResult Handler::handle(const std::string& line) const {
    std::vector<std::string> tokens;
    std::string error;
    if (!tokenize(line, tokens, error)) return fail(error);
    if (tokens.empty()) return fail("Пустая команда. Введите help.");
    const std::string verb = lower(tokens.front());
    tokens.erase(tokens.begin());
    return dispatch(verb, tokens);
}

ParseResult Handler::dispatch(const std::string& verb, const std::vector<std::string>& args) const {
    if (owns(verb)) return parse(verb, args);                      // своя группа: разбираем здесь
    if (next_) return next_->dispatch(verb, args);                 // чужая: передаём дальше
    return fail("Неизвестная команда: '" + verb + "'. Введите help.");   // конец цепочки
}

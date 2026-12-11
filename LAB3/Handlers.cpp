#include "Handlers.h"

#include <cctype>
#include <cmath>
#include <cstdlib>

#include "Commands.h"

namespace {
    bool parseNonNegative(const std::string& s, long& out) {
        if (s.empty() || s.size() > 9) return false;
        for (char c : s) if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        out = std::stol(s);
        return true;
    }

    bool parseRef(const std::string& s, ModuleRef& out) {
        long v = 0;
        if (!s.empty() && s[0] == '#') {
            if (!parseNonNegative(s.substr(1), v)) return false;
            out = ModuleRef::byId(v);
            return true;
        }
        if (!parseNonNegative(s, v)) return false;
        out = ModuleRef::byIndex(v);
        return true;
    }

    bool parseAmount(std::string s, double& out) {
        for (char& c : s) if (c == ',') c = '.';   // «12,5» тоже понятно
        if (s.empty()) return false;
        char* end = nullptr;
        const double v = std::strtod(s.c_str(), &end);
        if (end != s.c_str() + s.size() || !std::isfinite(v) || v <= 0.0) return false;
        out = v;
        return true;
    }

    std::string lowerAscii(std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    std::string badRef(const std::string& s) {
        return "Некорректная ссылка на модуль '" + s + "': нужна позиция (0, 1, ...) или #id";
    }
    std::string badAmount(const std::string& s) {
        return "Некорректное количество '" + s + "': нужно положительное число";
    }
    std::string usage(const std::string& verb, const std::string& form, const std::string& example) {
        return "Команда " + verb + ": неверные аргументы. Формат: " + verb + " " + form + ". Пример: " + example;
    }
}  // namespace

// ---------------- модули ----------------
bool ModuleCommandsHandler::owns(const std::string& v) const {
    return v == "activate" || v == "deactivate" || v == "move" || v == "repair";
}

ParseResult ModuleCommandsHandler::parse(const std::string& verb, const std::vector<std::string>& args) const {
    if (verb == "move") {
        if (args.size() != 2) return fail(usage(verb, "<модуль> <позиция>", "move 2 0"));
        ModuleRef ref;
        long to = 0;
        if (!parseRef(args[0], ref)) return fail(badRef(args[0]));
        if (!parseNonNegative(args[1], to))
            return fail("Некорректная позиция '" + args[1] + "': нужно неотрицательное целое число");
        return done(std::make_unique<MoveCommand>(ref, static_cast<std::size_t>(to)));
    }
    if (args.size() != 1) return fail(usage(verb, "<модуль>", verb + " 0"));
    ModuleRef ref;
    if (!parseRef(args[0], ref)) return fail(badRef(args[0]));
    if (verb == "activate") return done(std::make_unique<ActivateCommand>(ref));
    if (verb == "deactivate") return done(std::make_unique<DeactivateCommand>(ref));
    return done(std::make_unique<RepairCommand>(ref));
}

// ---------------- станция ----------------
bool StationCommandsHandler::owns(const std::string& v) const {
    return v == "energy" || v == "request" || v == "transfer" || v == "research" || v == "build";
}

ParseResult StationCommandsHandler::parse(const std::string& verb, const std::vector<std::string>& args) const {
    if (verb == "build") {
        if (args.empty() || args.size() > 2)
            return fail(usage(verb, "<тип> [\"Название\"]", "build crew \"Жилой отсек А\"") +
                ". Название из нескольких слов берите в кавычки");
        return done(std::make_unique<BuildCommand>(lowerAscii(args[0]), args.size() == 2 ? args[1] : std::string()));
    }
    if (verb == "research") {
        if (args.size() != 1) return fail(usage(verb, "<модуль>", "research 0"));
        ModuleRef ref;
        if (!parseRef(args[0], ref)) return fail(badRef(args[0]));
        return done(std::make_unique<StartResearchCommand>(ref));
    }
    if (verb == "transfer") {
        if (args.size() != 3) return fail(usage(verb, "<откуда> <куда> <количество>", "transfer #1 0 10"));
        ModuleRef from, to;
        double amount = 0.0;
        if (!parseRef(args[0], from)) return fail(badRef(args[0]));
        if (!parseRef(args[1], to)) return fail(badRef(args[1]));
        if (!parseAmount(args[2], amount)) return fail(badAmount(args[2]));
        return done(std::make_unique<TransferEnergyCommand>(from, to, amount));
    }
    // energy, request: <модуль> <количество>
    if (args.size() != 2) return fail(usage(verb, "<модуль> <количество>", verb + " 0 20"));
    ModuleRef ref;
    double amount = 0.0;
    if (!parseRef(args[0], ref)) return fail(badRef(args[0]));
    if (!parseAmount(args[1], amount)) return fail(badAmount(args[1]));
    if (verb == "energy") return done(std::make_unique<DistributeEnergyCommand>(ref, amount));
    return done(std::make_unique<RequestEnergyCommand>(ref, amount));
}

// ---------------- мир (ЛР №2) ----------------
bool WorldCommandsHandler::owns(const std::string& v) const { return v == "tick" || v == "env" || v == "event"; }

ParseResult WorldCommandsHandler::parse(const std::string& verb, const std::vector<std::string>& args) const {
    if (verb == "tick") {
        long n = 1;
        if (args.size() > 1) return fail(usage(verb, "[число ходов]", "tick 3"));
        if (args.size() == 1 && (!parseNonNegative(args[0], n) || n < 1 || n > 100))
            return fail("Некорректное число ходов '" + args[0] + "': нужно целое от 1 до 100");
        return done(std::make_unique<TickCommand>(static_cast<int>(n)));
    }
    if (args.size() != 1)
        return fail(usage(verb, verb == "env" ? "<earth|deep|asteroid>" : "<storm|meteors|cargo|anomaly>",
                          verb == "env" ? "env deep" : "event storm"));
    if (verb == "env") return done(std::make_unique<EnvironmentCommand>(lowerAscii(args[0])));
    return done(std::make_unique<ExternalEventCommand>(lowerAscii(args[0])));
}

// ---------------- справка и состояние ----------------
bool InfoCommandsHandler::owns(const std::string& v) const { return v == "status" || v == "help"; }

ParseResult InfoCommandsHandler::parse(const std::string& verb, const std::vector<std::string>& args) const {
    if (verb == "help") {
        if (!args.empty()) return fail("Команда help не принимает аргументов");
        return done(std::make_unique<HelpCommand>());
    }
    if (args.size() > 1) return fail(usage(verb, "[модуль]", "status 0"));
    if (args.empty()) return done(std::make_unique<StatusCommand>());
    ModuleRef ref;
    if (!parseRef(args[0], ref)) return fail(badRef(args[0]));
    return done(std::make_unique<StatusCommand>(ref));
}

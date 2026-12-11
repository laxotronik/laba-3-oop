#pragma once
#include <cstddef>
#include <optional>
#include <string>

#include "Command.h"
#include "ModuleRef.h"

// --- действия над модулями ---
class ActivateCommand : public Command {
public:
    explicit ActivateCommand(ModuleRef ref) : ref_(ref) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "activate"; }
private:
    ModuleRef ref_;
};

class DeactivateCommand : public Command {
public:
    explicit DeactivateCommand(ModuleRef ref) : ref_(ref) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "deactivate"; }
private:
    ModuleRef ref_;
};

class MoveCommand : public Command {
public:
    MoveCommand(ModuleRef ref, std::size_t toIndex) : ref_(ref), to_(toIndex) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "move"; }
private:
    ModuleRef ref_;
    std::size_t to_;
};

class RepairCommand : public Command {
public:
    explicit RepairCommand(ModuleRef ref) : ref_(ref) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "repair"; }
private:
    ModuleRef ref_;
};

// --- действия станции ---
class DistributeEnergyCommand : public Command {
public:
    DistributeEnergyCommand(ModuleRef ref, double amount) : ref_(ref), amount_(amount) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "energy"; }
private:
    ModuleRef ref_;
    double amount_;
};

class RequestEnergyCommand : public Command {
public:
    RequestEnergyCommand(ModuleRef ref, double amount) : ref_(ref), amount_(amount) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "request"; }
private:
    ModuleRef ref_;
    double amount_;
};

class TransferEnergyCommand : public Command {
public:
    TransferEnergyCommand(ModuleRef from, ModuleRef to, double amount) : from_(from), to_(to), amount_(amount) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "transfer"; }
private:
    ModuleRef from_;
    ModuleRef to_;
    double amount_;
};

class StartResearchCommand : public Command {
public:
    explicit StartResearchCommand(ModuleRef ref) : ref_(ref) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "research"; }
private:
    ModuleRef ref_;
};

class BuildCommand : public Command {
public:
    BuildCommand(std::string type, std::string name) : type_(std::move(type)), name_(std::move(name)) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "build"; }
private:
    std::string type_;
    std::string name_;
};

// --- запросы ---
class StatusCommand : public Command {
public:
    explicit StatusCommand(std::optional<ModuleRef> ref = std::nullopt) : ref_(ref) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "status"; }
private:
    std::optional<ModuleRef> ref_;
};

class HelpCommand : public Command {
public:
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "help"; }
};

// --- сценарии ЛР №2, доступные интерактивно ---
class TickCommand : public Command {
public:
    explicit TickCommand(int ticks) : ticks_(ticks) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "tick"; }
private:
    int ticks_;
};

class EnvironmentCommand : public Command {
public:
    explicit EnvironmentCommand(std::string environment) : environment_(std::move(environment)) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "env"; }
private:
    std::string environment_;
};

class ExternalEventCommand : public Command {
public:
    explicit ExternalEventCommand(std::string event) : event_(std::move(event)) {}
    Result execute(StationFacade& facade) const override;
    std::string name() const override { return "event"; }
private:
    std::string event_;
};

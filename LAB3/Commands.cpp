#include "Commands.h"

#include "StationFacade.h"

// Каждая команда только передаёт свои параметры прикладному входу (фасаду).
Result ActivateCommand::execute(StationFacade& f) const { return f.activateModule(ref_); }
Result DeactivateCommand::execute(StationFacade& f) const { return f.deactivateModule(ref_); }
Result MoveCommand::execute(StationFacade& f) const { return f.moveModule(ref_, to_); }
Result RepairCommand::execute(StationFacade& f) const { return f.repairModule(ref_); }
Result DistributeEnergyCommand::execute(StationFacade& f) const { return f.distributeEnergy(ref_, amount_); }
Result RequestEnergyCommand::execute(StationFacade& f) const { return f.requestEnergy(ref_, amount_); }
Result TransferEnergyCommand::execute(StationFacade& f) const { return f.transferEnergy(from_, to_, amount_); }
Result StartResearchCommand::execute(StationFacade& f) const { return f.startResearch(ref_); }
Result BuildCommand::execute(StationFacade& f) const { return f.buildModule(type_, name_); }
Result StatusCommand::execute(StationFacade& f) const { return f.getStatus(ref_); }
Result HelpCommand::execute(StationFacade& f) const { return f.help(); }
Result TickCommand::execute(StationFacade& f) const { return f.advance(ticks_); }
Result EnvironmentCommand::execute(StationFacade& f) const { return f.setEnvironment(environment_); }
Result ExternalEventCommand::execute(StationFacade& f) const { return f.triggerEvent(event_); }

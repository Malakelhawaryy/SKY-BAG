#include "Bag.h"
#include <iomanip>
#include <sstream>

namespace skybag {

BaseBag::BaseBag(std::string id,
                 std::string passengerName,
                 std::string flightNumber,
                 double weightKg,
                 BagType type)
    : id_(std::move(id)),
      passengerName_(std::move(passengerName)),
      flightNumber_(std::move(flightNumber)),
      weightKg_(weightKg),
      type_(type) {}

std::string BaseBag::getId() const { return id_; }
std::string BaseBag::getPassengerName() const { return passengerName_; }
std::string BaseBag::getFlightNumber() const { return flightNumber_; }
double BaseBag::getWeightKg() const { return weightKg_; }
BagType BaseBag::getType() const { return type_; }

std::vector<HandlingTag> BaseBag::getTags() const { return {}; }
bool BaseBag::hasTag(HandlingTag) const { return false; }
int BaseBag::getPriorityScore() const { return 0; }
int BaseBag::getExtraHandlingMinutes() const { return 0; }
bool BaseBag::requiresInspectionHold() const { return false; }

std::string BaseBag::getHandlingNotes() const {
    return "Standard conveyor handling";
}

std::string BaseBag::describe() const {
    std::ostringstream oss;
    oss << id_ << " [" << toString(type_) << ", "
        << std::fixed << std::setprecision(1) << weightKg_ << " kg] "
        << passengerName_ << " (" << flightNumber_ << ")";
    return oss.str();
}

StandardBag::StandardBag(std::string id, std::string passengerName, std::string flightNumber, double weightKg)
    : BaseBag(std::move(id), std::move(passengerName), std::move(flightNumber), weightKg, BagType::Standard) {}

std::string StandardBag::getHandlingNotes() const {
    return "Automated standard belt";
}

OversizeBag::OversizeBag(std::string id, std::string passengerName, std::string flightNumber, double weightKg)
    : BaseBag(std::move(id), std::move(passengerName), std::move(flightNumber), weightKg, BagType::Oversize) {}

int OversizeBag::getExtraHandlingMinutes() const {
    return 6;
}

std::string OversizeBag::getHandlingNotes() const {
    return "Wide-belt / manual oversize cart";
}

FragileBag::FragileBag(std::string id, std::string passengerName, std::string flightNumber, double weightKg)
    : BaseBag(std::move(id), std::move(passengerName), std::move(flightNumber), weightKg, BagType::Fragile) {}

int FragileBag::getExtraHandlingMinutes() const {
    return 4;
}

std::string FragileBag::getHandlingNotes() const {
    return "Cushioned tray & gentle transfer";
}

} // namespace skybag

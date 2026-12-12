#pragma once

#include "IBag.h"
#include <string>
#include <vector>

namespace skybag {

class BaseBag : public IBag {
public:
    BaseBag(std::string id,
            std::string passengerName,
            std::string flightNumber,
            double weightKg,
            BagType type);

    std::string getId() const override;
    std::string getPassengerName() const override;
    std::string getFlightNumber() const override;
    double getWeightKg() const override;
    BagType getType() const override;

    std::vector<HandlingTag> getTags() const override;
    bool hasTag(HandlingTag tag) const override;
    int getPriorityScore() const override;
    int getExtraHandlingMinutes() const override;
    bool requiresInspectionHold() const override;
    std::string getHandlingNotes() const override;
    std::string describe() const override;

protected:
    std::string id_;
    std::string passengerName_;
    std::string flightNumber_;
    double weightKg_;
    BagType type_;
};

class StandardBag : public BaseBag {
public:
    StandardBag(std::string id, std::string passengerName, std::string flightNumber, double weightKg);
    std::string getHandlingNotes() const override;
};

class OversizeBag : public BaseBag {
public:
    OversizeBag(std::string id, std::string passengerName, std::string flightNumber, double weightKg);
    int getExtraHandlingMinutes() const override;
    std::string getHandlingNotes() const override;
};

class FragileBag : public BaseBag {
public:
    FragileBag(std::string id, std::string passengerName, std::string flightNumber, double weightKg);
    int getExtraHandlingMinutes() const override;
    std::string getHandlingNotes() const override;
};

} 

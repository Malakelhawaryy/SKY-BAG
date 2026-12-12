#pragma once

#include "IBag.h"
#include <memory>
#include <string>
#include <vector>

namespace skybag {

// DECORATOR PATTERN:
// Dynamically wraps an IBag with handling tags (Priority, Fragile, Hold for Inspection)

class BagDecorator : public IBag {
public:
    explicit BagDecorator(std::unique_ptr<IBag> inner);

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
    std::unique_ptr<IBag> inner_;
};

class PriorityTagDecorator : public BagDecorator {
public:
    explicit PriorityTagDecorator(std::unique_ptr<IBag> inner);

    std::vector<HandlingTag> getTags() const override;
    bool hasTag(HandlingTag tag) const override;
    int getPriorityScore() const override;
    int getExtraHandlingMinutes() const override;
    std::string getHandlingNotes() const override;
    std::string describe() const override;
};

class FragileTagDecorator : public BagDecorator {
public:
    explicit FragileTagDecorator(std::unique_ptr<IBag> inner);

    std::vector<HandlingTag> getTags() const override;
    bool hasTag(HandlingTag tag) const override;
    int getExtraHandlingMinutes() const override;
    std::string getHandlingNotes() const override;
    std::string describe() const override;
};

class HoldForInspectionDecorator : public BagDecorator {
public:
    explicit HoldForInspectionDecorator(std::unique_ptr<IBag> inner);

    std::vector<HandlingTag> getTags() const override;
    bool hasTag(HandlingTag tag) const override;
    int getExtraHandlingMinutes() const override;
    bool requiresInspectionHold() const override;
    std::string getHandlingNotes() const override;
    std::string describe() const override;
};

// Convenience helper to apply any combination of tags cleanly
std::unique_ptr<IBag> applyHandlingTag(std::unique_ptr<IBag> bag, HandlingTag tag);

} 

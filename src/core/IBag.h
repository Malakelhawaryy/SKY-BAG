#pragma once

#include "Types.h"
#include <string>
#include <vector>

namespace skybag {

// Component interface shared by concrete bags (Factory) and bag decorators (Decorator)
class IBag {
public:
    virtual ~IBag() = default;

    virtual std::string getId() const = 0;
    virtual std::string getPassengerName() const = 0;
    virtual std::string getFlightNumber() const = 0;
    virtual double getWeightKg() const = 0;
    virtual BagType getType() const = 0;

    virtual std::vector<HandlingTag> getTags() const = 0;
    virtual bool hasTag(HandlingTag tag) const = 0;
    virtual int getPriorityScore() const = 0;
    virtual int getExtraHandlingMinutes() const = 0;
    virtual bool requiresInspectionHold() const = 0;
    virtual std::string getHandlingNotes() const = 0;
    virtual std::string describe() const = 0;
};

} 

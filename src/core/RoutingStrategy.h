#pragma once

#include "IBag.h"
#include "Types.h"
#include <string>
#include <vector>

namespace skybag {

// STRATEGY PATTERN:
// Encapsulates interchangeable baggage routing algorithms at runtime.
class IRoutingStrategy {
public:
    virtual ~IRoutingStrategy() = default;

    virtual std::string getName() const = 0;
    virtual std::string getDescription() const = 0;
    virtual std::vector<Checkpoint> computeRoute(const IBag& bag) const = 0;
    virtual int estimateMinutes(const IBag& bag) const = 0;
};

// Minimizes total transit stages (direct Check-In -> Security -> Sorting -> Loading -> Carousel;
// Priority bags can even fast-track directly past general Sorting when not oversize).
class FastestRouteStrategy : public IRoutingStrategy {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::vector<Checkpoint> computeRoute(const IBag& bag) const override;
    int estimateMinutes(const IBag& bag) const override;
};

// Routes bags through the dedicated Transfer Hub for connecting flights before Aircraft Loading.
class TransferPriorityRouteStrategy : public IRoutingStrategy {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    std::vector<Checkpoint> computeRoute(const IBag& bag) const override;
    int estimateMinutes(const IBag& bag) const override;
};

} // namespace skybag

#include "RoutingStrategy.h"
#include <algorithm>

namespace skybag {

std::string FastestRouteStrategy::getName() const {
    return "Fastest Route";
}

std::string FastestRouteStrategy::getDescription() const {
    return "Direct express conveyor path minimizing hops to aircraft loading and carousel.";
}

std::vector<Checkpoint> FastestRouteStrategy::computeRoute(const IBag& bag) const {
    // Priority standard/fragile bags take an express lane straight from Security to Loading
    if (bag.hasTag(HandlingTag::Priority) && bag.getType() != BagType::Oversize) {
        return {
            Checkpoint::CheckIn,
            Checkpoint::SecurityScreening,
            Checkpoint::Loading,
            Checkpoint::Carousel
        };
    }

    return {
        Checkpoint::CheckIn,
        Checkpoint::SecurityScreening,
        Checkpoint::Sorting,
        Checkpoint::Loading,
        Checkpoint::Carousel
    };
}

int FastestRouteStrategy::estimateMinutes(const IBag& bag) const {
    int base = (bag.hasTag(HandlingTag::Priority) && bag.getType() != BagType::Oversize) ? 14 : 20;
    return std::max(8, base + bag.getExtraHandlingMinutes());
}

std::string TransferPriorityRouteStrategy::getName() const {
    return "Transfer-Priority";
}

std::string TransferPriorityRouteStrategy::getDescription() const {
    return "Prioritizes interline/connecting Transfer Hub routing before aircraft loading.";
}

std::vector<Checkpoint> TransferPriorityRouteStrategy::computeRoute(const IBag& bag) const {
    if (bag.hasTag(HandlingTag::Priority)) {
        // Priority transfer skips general sorting straight to Transfer Hub
        return {
            Checkpoint::CheckIn,
            Checkpoint::SecurityScreening,
            Checkpoint::Transfer,
            Checkpoint::Loading,
            Checkpoint::Carousel
        };
    }

    return {
        Checkpoint::CheckIn,
        Checkpoint::SecurityScreening,
        Checkpoint::Sorting,
        Checkpoint::Transfer,
        Checkpoint::Loading,
        Checkpoint::Carousel
    };
}

int TransferPriorityRouteStrategy::estimateMinutes(const IBag& bag) const {
    int base = bag.hasTag(HandlingTag::Priority) ? 18 : 26;
    return std::max(10, base + bag.getExtraHandlingMinutes());
}

} // namespace skybag

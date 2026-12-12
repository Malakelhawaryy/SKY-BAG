#pragma once

#include "IBag.h"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace skybag {

// FACTORY PATTERN:
// Creates concrete bag instances (Standard, Oversize, Fragile) behind IBag

class BagFactory {
public:
    using CreatorFn = std::function<std::unique_ptr<IBag>(
        const std::string& id,
        const std::string& passengerName,
        const std::string& flightNumber,
        double weightKg)>;

    static std::unique_ptr<IBag> createBag(BagType type,
                                           const std::string& id,
                                           const std::string& passengerName,
                                           const std::string& flightNumber,
                                           double weightKg);

    // Allows extending the factory with custom creators without altering check-in logic
    static void registerCreator(BagType type, CreatorFn creator);

private:
    static std::unordered_map<int, CreatorFn>& registry();
    static void ensureDefaultsRegistered();
};

} 

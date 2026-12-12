#include "BagFactory.h"
#include "Bag.h"
#include <stdexcept>

namespace skybag {

std::unordered_map<int, BagFactory::CreatorFn>& BagFactory::registry() {
    static std::unordered_map<int, CreatorFn> reg;
    return reg;
}

void BagFactory::ensureDefaultsRegistered() {
    auto& reg = registry();
    if (!reg.empty()) {
        return;
    }

    reg[static_cast<int>(BagType::Standard)] = [](const std::string& id,
                                                  const std::string& passenger,
                                                  const std::string& flight,
                                                  double weight) {
        return std::make_unique<StandardBag>(id, passenger, flight, weight);
    };

    reg[static_cast<int>(BagType::Oversize)] = [](const std::string& id,
                                                  const std::string& passenger,
                                                  const std::string& flight,
                                                  double weight) {
        return std::make_unique<OversizeBag>(id, passenger, flight, weight);
    };

    reg[static_cast<int>(BagType::Fragile)] = [](const std::string& id,
                                                 const std::string& passenger,
                                                 const std::string& flight,
                                                 double weight) {
        return std::make_unique<FragileBag>(id, passenger, flight, weight);
    };
}

void BagFactory::registerCreator(BagType type, CreatorFn creator) {
    ensureDefaultsRegistered();
    registry()[static_cast<int>(type)] = std::move(creator);
}

std::unique_ptr<IBag> BagFactory::createBag(BagType type,
                                            const std::string& id,
                                            const std::string& passengerName,
                                            const std::string& flightNumber,
                                            double weightKg) {
    ensureDefaultsRegistered();
    auto& reg = registry();
    auto it = reg.find(static_cast<int>(type));
    if (it == reg.end()) {
        throw std::invalid_argument("Unsupported bag type requested in BagFactory");
    }
    return it->second(id, passengerName, flightNumber, weightKg);
}

} 

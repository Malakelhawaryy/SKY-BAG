#include "BaggageControlSystem.h"
#include "BagDecorator.h"
#include "BagFactory.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace skybag {

BaggageControlSystem::BaggageControlSystem()
    : routingStrategy_(std::make_shared<FastestRouteStrategy>()) {}

BaggageControlSystem& BaggageControlSystem::instance() {
    static BaggageControlSystem sys;
    return sys;
}

void BaggageControlSystem::setRoutingStrategy(std::shared_ptr<IRoutingStrategy> strategy) {
    if (strategy) {
        routingStrategy_ = std::move(strategy);
    }
}

std::shared_ptr<IRoutingStrategy> BaggageControlSystem::getRoutingStrategy() const {
    return routingStrategy_;
}

void BaggageControlSystem::reroutePendingBags() {
    if (!routingStrategy_) return;
    for (auto& record : bags_) {
        if (record.status == BagStatus::CheckedIn && record.currentStepIndex == 0) {
            record.route = routingStrategy_->computeRoute(*record.bag);
            record.routeStrategyName = routingStrategy_->getName();
            record.estimatedMinutes = routingStrategy_->estimateMinutes(*record.bag);
            notifyBag(record, "Route updated via " + record.routeStrategyName +
                                  " (ETA ~" + std::to_string(record.estimatedMinutes) + " min).");
        }
    }
}

void BaggageControlSystem::addGlobalObserver(std::shared_ptr<IBagObserver> observer) {
    if (observer) {
        globalObservers_.push_back(std::move(observer));
    }
}

void BaggageControlSystem::clearGlobalObservers() {
    globalObservers_.clear();
}

std::string BaggageControlSystem::currentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%H:%M:%S");
    return oss.str();
}

std::string BaggageControlSystem::checkInBag(BagType type,
                                             const std::string& passengerName,
                                             const std::string& flightNumber,
                                             double weightKg,
                                             const std::vector<HandlingTag>& tags,
                                             bool printPassengerNotifications) {
    std::string bagId = "SBG-" + std::to_string(nextBagNumber_++);

    // 1. Factory creates the concrete bag
    std::unique_ptr<IBag> bag = BagFactory::createBag(type, bagId, passengerName, flightNumber, weightKg);

    // 2. Decorator dynamically wraps handling tags in any combination
    for (HandlingTag tag : tags) {
        bag = applyHandlingTag(std::move(bag), tag);
    }

    // 3. Strategy computes the route
    if (!routingStrategy_) {
        routingStrategy_ = std::make_shared<FastestRouteStrategy>();
    }

    ManagedBag record;
    record.route = routingStrategy_->computeRoute(*bag);
    record.routeStrategyName = routingStrategy_->getName();
    record.estimatedMinutes = routingStrategy_->estimateMinutes(*bag);
    record.currentStepIndex = 0;
    record.status = BagStatus::CheckedIn;
    record.bag = std::move(bag);

    // 4. Observer: subscribe the passenger automatically
    record.observers.push_back(std::make_shared<PassengerObserver>(passengerName, printPassengerNotifications));

    std::string ts = currentTimestamp();
    record.history.push_back({ts, Checkpoint::CheckIn,
                              "Checked in (" + record.bag->getHandlingNotes() + "), strategy: " + record.routeStrategyName});

    bags_.push_back(std::move(record));
    ManagedBag& stored = bags_.back();

    notifyBag(stored, "Checked in successfully. Route: " + stored.routeStrategyName +
                          " (ETA ~" + std::to_string(stored.estimatedMinutes) + " min).");

    return bagId;
}

bool BaggageControlSystem::attachTag(const std::string& bagId, HandlingTag tag) {
    ManagedBag* record = findBagMutable(bagId);
    if (!record || record->isDelivered()) {
        return false;
    }
    if (record->bag->hasTag(tag)) {
        return false;
    }

    record->bag = applyHandlingTag(std::move(record->bag), tag);
    if (record->status == BagStatus::CheckedIn && routingStrategy_) {
        record->route = routingStrategy_->computeRoute(*record->bag);
        record->estimatedMinutes = routingStrategy_->estimateMinutes(*record->bag);
    }

    notifyBag(*record, "Handling tag applied: [" + toString(tag) + "].");
    return true;
}

bool BaggageControlSystem::subscribeObserver(const std::string& bagId, std::shared_ptr<IBagObserver> observer) {
    ManagedBag* record = findBagMutable(bagId);
    if (!record || !observer) {
        return false;
    }
    record->observers.push_back(std::move(observer));
    return true;
}

bool BaggageControlSystem::advanceBag(const std::string& bagId) {
    ManagedBag* record = findBagMutable(bagId);
    if (!record || record->isDelivered()) {
        return false;
    }

    // If currently held for inspection, do not advance until cleared
    if (record->status == BagStatus::HeldForInspection) {
        return false;
    }

    // Check if there is a next checkpoint
    if (record->currentStepIndex + 1 >= record->route.size()) {
        record->status = BagStatus::Delivered;
        return false;
    }

    record->currentStepIndex++;
    Checkpoint cp = record->currentCheckpoint();
    std::string ts = currentTimestamp();

    if (cp == Checkpoint::SecurityScreening &&
        record->bag->requiresInspectionHold() &&
        !record->inspectionCleared) {
        record->status = BagStatus::HeldForInspection;
        record->history.push_back({ts, cp, "Held for secondary security inspection"});
        notifyBag(*record, "Held at Security Screening for secondary inspection.");
        return true;
    }

    if (record->currentStepIndex + 1 >= record->route.size()) {
        record->status = BagStatus::Delivered;
        record->history.push_back({ts, cp, "Arrived at destination carousel - ready for pickup"});
        notifyBag(*record, "Arrived at Baggage Carousel and ready for pickup!");
    } else {
        record->status = BagStatus::InTransit;
        std::string note = "Processed at " + toString(cp);
        if (record->bag->hasTag(HandlingTag::Priority)) {
            note += " (Express Priority)";
        }
        if (record->bag->hasTag(HandlingTag::Fragile)) {
            note += " (Fragile Care)";
        }
        record->history.push_back({ts, cp, note});
        notifyBag(*record, note + ".");
    }

    return true;
}

int BaggageControlSystem::advanceAll() {
    int moved = 0;
    for (auto& record : bags_) {
        if (!record.isDelivered() && record.status != BagStatus::HeldForInspection) {
            if (advanceBag(record.bag->getId())) {
                moved++;
            }
        }
    }
    return moved;
}

bool BaggageControlSystem::clearInspectionHold(const std::string& bagId) {
    ManagedBag* record = findBagMutable(bagId);
    if (!record || record->status != BagStatus::HeldForInspection) {
        return false;
    }

    record->inspectionCleared = true;
    record->status = BagStatus::InTransit;
    std::string ts = currentTimestamp();
    record->history.push_back({ts, record->currentCheckpoint(), "Inspection cleared by security officer"});
    notifyBag(*record, "Security inspection cleared! Resuming journey.");
    return true;
}

bool BaggageControlSystem::hasActiveBags() const {
    for (const auto& record : bags_) {
        if (!record.isDelivered()) {
            return true;
        }
    }
    return false;
}

const std::vector<ManagedBag>& BaggageControlSystem::getBags() const {
    return bags_;
}

const ManagedBag* BaggageControlSystem::findBag(const std::string& bagId) const {
    for (const auto& record : bags_) {
        if (record.bag && record.bag->getId() == bagId) {
            return &record;
        }
    }
    return nullptr;
}

ManagedBag* BaggageControlSystem::findBagMutable(const std::string& bagId) {
    for (auto& record : bags_) {
        if (record.bag && record.bag->getId() == bagId) {
            return &record;
        }
    }
    return nullptr;
}

const std::vector<NotificationRecord>& BaggageControlSystem::getNotificationLog() const {
    return notificationLog_;
}

SystemStats BaggageControlSystem::getStats() const {
    SystemStats stats;
    stats.totalBags = bags_.size();
    for (const auto& record : bags_) {
        switch (record.status) {
            case BagStatus::CheckedIn:         stats.checkedIn++; break;
            case BagStatus::InTransit:         stats.inTransit++; break;
            case BagStatus::HeldForInspection: stats.heldForInspection++; break;
            case BagStatus::Delivered:         stats.delivered++; break;
        }
    }
    return stats;
}

void BaggageControlSystem::notifyBag(ManagedBag& record, const std::string& message) {
    NotificationRecord notif{
        currentTimestamp(),
        record.bag->getId(),
        record.bag->getPassengerName(),
        record.bag->getFlightNumber(),
        record.currentCheckpoint(),
        message
    };
    notificationLog_.push_back(notif);

    for (auto& obs : record.observers) {
        if (obs) {
            obs->onBagEvent(notif);
        }
    }
    for (auto& obs : globalObservers_) {
        if (obs) {
            obs->onBagEvent(notif);
        }
    }
}

std::string BaggageControlSystem::generateFinalReport() const {
    std::ostringstream oss;
    auto stats = getStats();

    oss << "====================================================================\n";
    oss << "                 SKYBAG - FINAL BAGGAGE JOURNEY REPORT              \n";
    oss << "====================================================================\n";
    oss << "Total Bags: " << stats.totalBags
        << " | Delivered: " << stats.delivered
        << " | In Transit: " << stats.inTransit
        << " | Held: " << stats.heldForInspection
        << " | Checked In: " << stats.checkedIn << "\n";
    oss << "Active Routing Strategy: "
        << (routingStrategy_ ? routingStrategy_->getName() : "None") << "\n";
    oss << "--------------------------------------------------------------------\n";

    if (bags_.empty()) {
        oss << "No bags registered in the system.\n";
    }

    for (const auto& record : bags_) {
        oss << "\nBag: " << record.bag->describe() << "\n";
        oss << "  Status   : " << toString(record.status) << "\n";
        oss << "  Strategy : " << record.routeStrategyName
            << " (Est. " << record.estimatedMinutes << " min)\n";
        oss << "  Handling : " << record.bag->getHandlingNotes() << "\n";
        oss << "  Route    : ";
        for (size_t i = 0; i < record.route.size(); ++i) {
            if (i > 0) oss << " -> ";
            oss << toString(record.route[i]);
        }
        oss << "\n  Journey History:\n";
        for (const auto& ev : record.history) {
            oss << "    [" << ev.timestamp << "] "
                << std::left << std::setw(20) << toString(ev.checkpoint)
                << " | " << ev.note << "\n";
        }
    }

    oss << "\n====================================================================\n";
    return oss.str();
}

void BaggageControlSystem::reset() {
    bags_.clear();
    notificationLog_.clear();
    nextBagNumber_ = 1001;
}

} 

#pragma once

#include "IBag.h"
#include "Observer.h"
#include "RoutingStrategy.h"
#include "Types.h"
#include <memory>
#include <string>
#include <vector>

namespace skybag {

struct ManagedBag {
    std::unique_ptr<IBag> bag;
    std::vector<Checkpoint> route;
    size_t currentStepIndex = 0;
    BagStatus status = BagStatus::CheckedIn;
    std::string routeStrategyName;
    int estimatedMinutes = 0;
    bool inspectionCleared = false;
    std::vector<CheckpointEvent> history;
    std::vector<std::shared_ptr<IBagObserver>> observers;

    Checkpoint currentCheckpoint() const {
        if (route.empty()) return Checkpoint::CheckIn;
        size_t idx = currentStepIndex < route.size() ? currentStepIndex : route.size() - 1;
        return route[idx];
    }

    bool isDelivered() const {
        return status == BagStatus::Delivered;
    }
};

struct SystemStats {
    size_t totalBags = 0;
    size_t checkedIn = 0;
    size_t inTransit = 0;
    size_t heldForInspection = 0;
    size_t delivered = 0;
};

// SINGLETON PATTERN:

class BaggageControlSystem {
public:
    static BaggageControlSystem& instance();

    BaggageControlSystem(const BaggageControlSystem&) = delete;
    BaggageControlSystem& operator=(const BaggageControlSystem&) = delete;
    BaggageControlSystem(BaggageControlSystem&&) = delete;
    BaggageControlSystem& operator=(BaggageControlSystem&&) = delete;

    // Strategy management
    void setRoutingStrategy(std::shared_ptr<IRoutingStrategy> strategy);
    std::shared_ptr<IRoutingStrategy> getRoutingStrategy() const;
    void reroutePendingBags();

    // Global observers (e.g., GUI notification panel or airport audit feed)
    void addGlobalObserver(std::shared_ptr<IBagObserver> observer);
    void clearGlobalObservers();

    // Check-in & dynamic decoration
    std::string checkInBag(BagType type,
                           const std::string& passengerName,
                           const std::string& flightNumber,
                           double weightKg,
                           const std::vector<HandlingTag>& tags,
                           bool printPassengerNotifications = false);

    bool attachTag(const std::string& bagId, HandlingTag tag);
    bool subscribeObserver(const std::string& bagId, std::shared_ptr<IBagObserver> observer);

    // Simulation progression
    bool advanceBag(const std::string& bagId);
    int advanceAll();
    bool clearInspectionHold(const std::string& bagId);
    bool hasActiveBags() const;

    // Queries & reporting
    const std::vector<ManagedBag>& getBags() const;
    const ManagedBag* findBag(const std::string& bagId) const;
    const std::vector<NotificationRecord>& getNotificationLog() const;
    SystemStats getStats() const;
    std::string generateFinalReport() const;

    void reset();

private:
    BaggageControlSystem();

    ManagedBag* findBagMutable(const std::string& bagId);
    void notifyBag(ManagedBag& record, const std::string& message);
    static std::string currentTimestamp();

    std::shared_ptr<IRoutingStrategy> routingStrategy_;
    std::vector<ManagedBag> bags_;
    std::vector<std::shared_ptr<IBagObserver>> globalObservers_;
    std::vector<NotificationRecord> notificationLog_;
    int nextBagNumber_ = 1001;
};

} 

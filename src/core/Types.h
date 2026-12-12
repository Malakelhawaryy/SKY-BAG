#pragma once
#include <string>
#include <vector>

namespace skybag {

enum class BagType {
    Standard,
    Oversize,
    Fragile
};

enum class HandlingTag {
    Priority,
    Fragile,
    HoldForInspection
};

enum class Checkpoint {
    CheckIn,
    SecurityScreening,
    Sorting,
    Transfer,
    Loading,
    Carousel
};

enum class BagStatus {
    CheckedIn,
    InTransit,
    HeldForInspection,
    Delivered
};

struct CheckpointEvent {
    std::string timestamp;
    Checkpoint checkpoint;
    std::string note;
};

struct NotificationRecord {
    std::string timestamp;
    std::string bagId;
    std::string passengerName;
    std::string flightNumber;
    Checkpoint checkpoint;
    std::string message;
};

inline std::string toString(BagType type) {
    switch (type) {
        case BagType::Standard: return "Standard";
        case BagType::Oversize: return "Oversize";
        case BagType::Fragile:  return "Fragile";
    }
    return "Unknown";
}

inline std::string toString(HandlingTag tag) {
    switch (tag) {
        case HandlingTag::Priority:          return "PRIORITY";
        case HandlingTag::Fragile:           return "FRAGILE";
        case HandlingTag::HoldForInspection: return "HOLD-INSPECT";
    }
    return "TAG";
}

inline std::string toString(Checkpoint cp) {
    switch (cp) {
        case Checkpoint::CheckIn:           return "Check-In";
        case Checkpoint::SecurityScreening: return "Security Screening";
        case Checkpoint::Sorting:           return "Sorting";
        case Checkpoint::Transfer:          return "Transfer";
        case Checkpoint::Loading:           return "Aircraft Loading";
        case Checkpoint::Carousel:          return "Baggage Carousel";
    }
    return "Unknown";
}

inline std::string toString(BagStatus status) {
    switch (status) {
        case BagStatus::CheckedIn:         return "Checked In";
        case BagStatus::InTransit:         return "In Transit";
        case BagStatus::HeldForInspection: return "Held (Inspection)";
        case BagStatus::Delivered:         return "Delivered";
    }
    return "Unknown";
}

} 

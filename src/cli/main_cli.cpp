#include "core/BaggageControlSystem.h"
#include "core/RoutingStrategy.h"
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

using namespace skybag;

namespace {

void printBanner() {
    std::cout << "============================================================\n";
    std::cout << "        SkyBag - Airport Baggage Handling Simulator         \n";
    std::cout << "  Patterns: Factory | Strategy | Decorator | Observer | Singleton\n";
    std::cout << "============================================================\n";
}

void printStatusTable() {
    auto& sys = BaggageControlSystem::instance();
    const auto& bags = sys.getBags();

    std::cout << "\n--- Live Baggage Status (" << bags.size() << " bags) ---\n";
    if (bags.empty()) {
        std::cout << "  (No bags checked in yet)\n";
        return;
    }

    std::cout << std::left
              << std::setw(10) << "Bag ID"
              << std::setw(16) << "Passenger"
              << std::setw(9)  << "Flight"
              << std::setw(10) << "Type"
              << std::setw(20) << "Current Stage"
              << std::setw(18) << "Status"
              << "Tags\n";
    std::cout << std::string(95, '-') << "\n";

    for (const auto& rec : bags) {
        std::string tagsStr;
        for (auto t : rec.bag->getTags()) {
            if (!tagsStr.empty()) tagsStr += ",";
            tagsStr += toString(t);
        }
        if (tagsStr.empty()) tagsStr = "-";

        std::cout << std::left
                  << std::setw(10) << rec.bag->getId()
                  << std::setw(16) << rec.bag->getPassengerName()
                  << std::setw(9)  << rec.bag->getFlightNumber()
                  << std::setw(10) << toString(rec.bag->getType())
                  << std::setw(20) << toString(rec.currentCheckpoint())
                  << std::setw(18) << toString(rec.status)
                  << tagsStr << "\n";
    }
}

void runAutomatedDemo() {
    auto& sys = BaggageControlSystem::instance();
    sys.reset();

    std::cout << "\n[DEMO] 1. Strategy set to Fastest Route\n";
    sys.setRoutingStrategy(std::make_shared<FastestRouteStrategy>());

    std::string b1 = sys.checkInBag(BagType::Standard, "Alex Carter", "SB-402", 18.5,
                                    {HandlingTag::Priority}, true);
    std::string b2 = sys.checkInBag(BagType::Fragile, "Maya Lin", "SB-118", 11.2,
                                    {HandlingTag::Fragile, HandlingTag::HoldForInspection}, true);

    std::cout << "\n[DEMO] 2. Switching Strategy at runtime to Transfer-Priority\n";
    sys.setRoutingStrategy(std::make_shared<TransferPriorityRouteStrategy>());

    std::string b3 = sys.checkInBag(BagType::Oversize, "Omar Hassan", "SB-775", 31.0,
                                    {}, true);
    std::string b4 = sys.checkInBag(BagType::Standard, "Elena Novak", "SB-775", 16.0,
                                    {HandlingTag::Priority, HandlingTag::Fragile}, true);

    (void)b1; (void)b3; (void)b4;

    int step = 1;
    while (sys.hasActiveBags()) {
        std::cout << "\n[DEMO] --- Simulation Step " << step++ << " ---\n";
        int moved = sys.advanceAll();
        if (moved == 0) {
            std::cout << "  [Security] Clearing inspection hold for " << b2 << "...\n";
            sys.clearInspectionHold(b2);
            sys.advanceAll();
        }
        printStatusTable();
        if (step > 20) break;
    }

    std::cout << "\n" << sys.generateFinalReport();
}

void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void interactiveCheckIn() {
    auto& sys = BaggageControlSystem::instance();
    std::string passenger, flight;
    int typeChoice = 1;
    double weight = 20.0;

    std::cout << "Passenger name: ";
    std::getline(std::cin, passenger);
    if (passenger.empty()) passenger = "Guest Passenger";

    std::cout << "Flight number (e.g. SB-402): ";
    std::getline(std::cin, flight);
    if (flight.empty()) flight = "SB-100";

    std::cout << "Bag type (1=Standard, 2=Oversize, 3=Fragile): ";
    if (!(std::cin >> typeChoice)) {
        clearInput();
        typeChoice = 1;
    }
    BagType type = BagType::Standard;
    if (typeChoice == 2) type = BagType::Oversize;
    else if (typeChoice == 3) type = BagType::Fragile;

    std::cout << "Weight (kg): ";
    if (!(std::cin >> weight) || weight <= 0.0) {
        clearInput();
        weight = 18.0;
    }
    clearInput();

    std::vector<HandlingTag> tags;
    char ans = 'n';
    std::cout << "Add PRIORITY tag? (y/n): ";
    std::cin >> ans; clearInput();
    if (ans == 'y' || ans == 'Y') tags.push_back(HandlingTag::Priority);

    std::cout << "Add FRAGILE tag? (y/n): ";
    std::cin >> ans; clearInput();
    if (ans == 'y' || ans == 'Y') tags.push_back(HandlingTag::Fragile);

    std::cout << "Add HOLD FOR INSPECTION tag? (y/n): ";
    std::cin >> ans; clearInput();
    if (ans == 'y' || ans == 'Y') tags.push_back(HandlingTag::HoldForInspection);

    std::string id = sys.checkInBag(type, passenger, flight, weight, tags, true);
    std::cout << "Checked in bag " << id << "!\n";
}

} // namespace

int main(int argc, char* argv[]) {
    printBanner();

    if (argc > 1 && std::string(argv[1]) == "--demo") {
        runAutomatedDemo();
        return 0;
    }

    auto& sys = BaggageControlSystem::instance();
    bool running = true;

    while (running) {
        std::cout << "\nCurrent Routing Strategy: " << sys.getRoutingStrategy()->getName() << "\n";
        std::cout << "1. Check in a new bag\n";
        std::cout << "2. Switch routing strategy (Fastest / Transfer-Priority)\n";
        std::cout << "3. Advance all bags one checkpoint\n";
        std::cout << "4. Clear inspection hold for a bag\n";
        std::cout << "5. View live baggage status\n";
        std::cout << "6. View final journey report\n";
        std::cout << "7. Run full automated demo\n";
        std::cout << "0. Exit\n";
        std::cout << "Select option: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            clearInput();
            continue;
        }
        clearInput();

        switch (choice) {
            case 1:
                interactiveCheckIn();
                break;
            case 2: {
                std::cout << "Choose strategy (1=Fastest Route, 2=Transfer-Priority): ";
                int s = 1;
                if (!(std::cin >> s)) { clearInput(); break; }
                clearInput();
                if (s == 2) {
                    sys.setRoutingStrategy(std::make_shared<TransferPriorityRouteStrategy>());
                } else {
                    sys.setRoutingStrategy(std::make_shared<FastestRouteStrategy>());
                }
                sys.reroutePendingBags();
                std::cout << "Strategy set to: " << sys.getRoutingStrategy()->getName() << "\n";
                break;
            }
            case 3: {
                int moved = sys.advanceAll();
                std::cout << "Advanced " << moved << " bag(s).\n";
                printStatusTable();
                break;
            }
            case 4: {
                std::string bagId;
                std::cout << "Enter Bag ID to clear hold (e.g. SBG-1002): ";
                std::getline(std::cin, bagId);
                if (sys.clearInspectionHold(bagId)) {
                    std::cout << "Hold cleared for " << bagId << ".\n";
                } else {
                    std::cout << "Bag not found or not currently held.\n";
                }
                break;
            }
            case 5:
                printStatusTable();
                break;
            case 6:
                std::cout << "\n" << sys.generateFinalReport();
                break;
            case 7:
                runAutomatedDemo();
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "Invalid choice.\n";
                break;
        }
    }

    return 0;
}

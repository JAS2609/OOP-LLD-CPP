#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <optional>
#include <ctime>
#include <algorithm>
#include <mutex>
#include <thread>
using namespace std;

enum class VehicleType { Bike, Car, Truck };
enum class SpotType { Bike, Compact, Large };
enum class SpotStatus { Available, Occupied };
enum class TicketStatus { Active, Closed };
enum class PaymentMethod { Cash, Card, UPI };

class Vehicle {
public:
    string plate;
    VehicleType type;

    Vehicle(string p, VehicleType t) : plate(p), type(t) {}
};

struct Allocation {
    int floorId, spotId;
    SpotType type;
};

class ParkingSpot {
    int id;
    SpotType type;
    SpotStatus status = SpotStatus::Available;

public:
    ParkingSpot(int i, SpotType t) : id(i), type(t) {}

    int getId() const { return id; }
    SpotType getType() const { return type; }
    bool isAvailable() const {
        return status == SpotStatus::Available;
    }

    bool occupy() {
        if (!isAvailable()) return false;
        status = SpotStatus::Occupied;
        return true;
    }

    void free() {
        status = SpotStatus::Available;
    }
};

class Floor {
    int id;
    vector<ParkingSpot> spots;

public:
    Floor(int i) : id(i) {}

    int getId() const { return id; }

    void addSpot(ParkingSpot spot) {
        spots.push_back(spot);
    }

    optional<int> occupyFirst(SpotType type) {
        for (auto& spot : spots) {
            if (spot.getType() == type && spot.isAvailable()) {
                spot.occupy();
                return spot.getId();
            }
        }
        return nullopt;
    }

    bool freeSpot(int spotId) {
        for (auto& spot : spots) {
            if (spot.getId() == spotId && !spot.isAvailable()) {
                spot.free();
                return true;
            }
        }
        return false;
    }
};

class ParkingLot {
    vector<Floor> floors;

public:
    void addFloor(Floor floor) {
        floors.push_back(floor);
    }

    optional<Allocation> allocate(VehicleType vehicle) {
        vector<SpotType> priority;

        if (vehicle == VehicleType::Bike)
            priority = {SpotType::Bike, SpotType::Compact, SpotType::Large};
        else if (vehicle == VehicleType::Car)
            priority = {SpotType::Compact, SpotType::Large};
        else
            priority = {SpotType::Large};

        // Spot type priority comes before floor priority.
        for (SpotType type : priority) {
            for (auto& floor : floors) {
                auto spotId = floor.occupyFirst(type);

                if (spotId) {
                    return Allocation{
                        floor.getId(), *spotId, type
                    };
                }
            }
        }
        return nullopt;
    }

    bool freeSpot(int floorId, int spotId) {
        for (auto& floor : floors) {
            if (floor.getId() == floorId)
                return floor.freeSpot(spotId);
        }
        return false;
    }
};

struct ParkingTicket {
    int id;
    string plate;
    int floorId, spotId;
    SpotType spotType;
    time_t entryTime;
    TicketStatus status = TicketStatus::Active;
};

class PaymentProcessor {
public:
    bool processPayment(int amount, PaymentMethod method) {
        // Replace with actual payment integration.
        // Return false when payment fails.
        cout << "Processing payment: Rs. " << amount << endl;
        return true;
    }
};

class ParkingSystem {
    ParkingLot lot;
    unordered_map<int, ParkingTicket> tickets;
    PaymentProcessor payment;
    mutex systemMutex;
    int nextTicketId = 1;

    int getRate(SpotType type) {
        if (type == SpotType::Bike) return 10;
        if (type == SpotType::Compact) return 20;
        return 40;
    }

    int getMinimumCharge(SpotType type) {
        if (type == SpotType::Bike) return 20;
        if (type == SpotType::Compact) return 40;
        return 80;
    }

    int calculateFee(const ParkingTicket& ticket, time_t exitTime) {
        if (exitTime < ticket.entryTime) return -1;

        long long seconds = exitTime - ticket.entryTime;
        long long hours = max(1LL, (seconds + 3599) / 3600);

        int rate = getRate(ticket.spotType);
        int minimum = getMinimumCharge(ticket.spotType);

        return max(minimum, static_cast<int>(hours * rate));
    }

public:
    void addFloor(Floor floor) {
        lock_guard<mutex> lock(systemMutex);
         lot.addFloor(floor);
    }

    optional<int> enterVehicle(const Vehicle& vehicle) {
         lock_guard<mutex> lock(systemMutex);
        auto allocation = lot.allocate(vehicle.type);

        if (!allocation) return nullopt;

        int id = nextTicketId++;

        ParkingTicket ticket{
            id, vehicle.plate,
            allocation->floorId, allocation->spotId,
            allocation->type, time(nullptr),
            TicketStatus::Active
        };

        auto [it, inserted] = tickets.emplace(id, ticket);

        if (!inserted) {
            lot.freeSpot(allocation->floorId, allocation->spotId);
            return nullopt;
        }

        return id;
    }

    bool exitVehicle(int ticketId, PaymentMethod method) {
         lock_guard<mutex> lock(systemMutex);
        auto it = tickets.find(ticketId);

        if (it == tickets.end() ||
            it->second.status != TicketStatus::Active)
            return false;

        ParkingTicket& ticket = it->second;
        int fee = calculateFee(ticket, time(nullptr));

        if (fee < 0) return false;

        // Failed payment: ticket and spot remain unchanged.
        if (!payment.processPayment(fee, method))
            return false;

        if (!lot.freeSpot(ticket.floorId, ticket.spotId))
            return false;

        ticket.status = TicketStatus::Closed;
        return true;
    }
};

int main() {
    ParkingSystem system;

    Floor floor(1);
    floor.addSpot(ParkingSpot(101, SpotType::Bike));
    floor.addSpot(ParkingSpot(102, SpotType::Compact));
    floor.addSpot(ParkingSpot(103, SpotType::Large));

    system.addFloor(floor);

    Vehicle bike("DL01AB1234", VehicleType::Bike);
    Vehicle car("DL02CD5678", VehicleType::Car);

    auto bikeTicket = system.enterVehicle(bike);
    auto carTicket = system.enterVehicle(car);

    if (bikeTicket)
        cout << "Bike parked. Ticket: " << *bikeTicket << endl;

    if (carTicket)
        cout << "Car parked. Ticket: " << *carTicket << endl;

    if (bikeTicket)
        cout << "Bike exit: "
             << system.exitVehicle(*bikeTicket, PaymentMethod::UPI)
             << endl;

    if (carTicket)
        cout << "Car exit: "
             << system.exitVehicle(*carTicket, PaymentMethod::Cash)
             << endl;

    return 0;
}
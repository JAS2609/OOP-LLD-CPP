#include <iostream>
#include <string>
#include <vector>
#include <optional>
#include <ctime>
#include <unordered_map>
using namespace std;


enum class VehicleType{
    Bike,
    Car,
    Truck       
};
enum class SpotType{
    Bike,
    Compact,
    Large,
};
enum class SpotStatus{
    Available,
    Occupied,
    Reserved
};
enum class TicketStatus{
    Active,
    Closed
};
class Vehicle{
    private:
    VehicleType type;
    string licensePlate;
public:
    Vehicle(VehicleType vehicleType, const string& plate):
        type(vehicleType), licensePlate(plate) {};
    VehicleType getType() const{
        return type;
    }
   const string& getLicensePlate() const{
        return licensePlate;
    }
};
class ParkingSpot{
    private:
    SpotType type;
    SpotStatus status;
    int spotId;
    public:
    ParkingSpot(SpotType spotType, int id):
        type(spotType), status(SpotStatus::Available), spotId(id) {};
    SpotStatus getStatus() const{
        return status;
    }
    SpotType getType() const{
        return type;
    }
    int getSpotId() const{
        return spotId;
    }
    bool occupySpot() {
        if (status != SpotStatus::Reserved)
            return false;

        status = SpotStatus::Occupied;
        return true;
    }

    bool freeSpot() {
        if (status == SpotStatus::Available)
            return false;

        status = SpotStatus::Available;
        return true;
    }

    bool reserveSpot() {
        if (status != SpotStatus::Available)
            return false;

        status = SpotStatus::Reserved;
        return true;
    }
};
class Floor{
    private:
    int floorId;
    vector<ParkingSpot> spots;
    public:
     explicit Floor(int id) : floorId(id) {}
    int getFloorId() const{
        return floorId;
    }
    const vector<ParkingSpot>& getSpots() const{
        return spots;
    }
    bool addSpot(const ParkingSpot& spot){
         for (const auto& existing : spots) {
        if (existing.getSpotId() == spot.getSpotId())
            return false;
    }
        spots.push_back(spot);
        return true;
    }
     const ParkingSpot* findSpot(int spotId) const {
        for (const auto& spot : spots) {
            if (spot.getSpotId() == spotId) {
                return &spot;
            }
        }
        return nullptr;
    }
    bool occupySpot(int spotId) {
        for (auto& spot : spots) {
            if (spot.getSpotId() == spotId) {
                return spot.occupySpot();
            }
        }
        return false;
    }
    bool freeSpot(int spotId) {
        for (auto& spot : spots) {
            if (spot.getSpotId() == spotId) {
                return spot.freeSpot();
            }
        }
        return false;
    }
    bool reserveSpot(int spotId) {
        for (auto& spot : spots) {
            if (spot.getSpotId() == spotId) {
                return spot.reserveSpot();
            }
        }
        return false;
    }
};

struct SpotAllocation {
    int floorId;
    int spotId;
    SpotType spotType;
};
class VehicleSpotCompatibility {
public:
    bool canFit(VehicleType vehicle, SpotType spot) const {
        switch (vehicle) {
            case VehicleType::Bike:
                return true;

            case VehicleType::Car:
                return spot == SpotType::Compact ||
                       spot == SpotType::Large;

            case VehicleType::Truck:
                return spot == SpotType::Large;

            default:
                return false;
        }
    }
};
class SpotAllocationStrategy {
    public:
    virtual optional<SpotAllocation> allocate(
        vector<Floor>& floors,
        VehicleType vehicleType
    ) = 0;

    virtual ~SpotAllocationStrategy() = default;
};
class SmallestSpotAllocationStrategy : public SpotAllocationStrategy {
private:
    const VehicleSpotCompatibility& compatibility;

public:
    explicit SmallestSpotAllocationStrategy(const VehicleSpotCompatibility& compatibility)
        : compatibility(compatibility) {}

    optional<SpotAllocation> allocate(
        vector<Floor>& floors,
        VehicleType vehicleType
    ) override {
        for (SpotType spotType : {SpotType::Bike, SpotType::Compact, SpotType::Large}) {
            if (!compatibility.canFit(vehicleType, spotType)) {
                continue;
            }

            for (auto& floor : floors) {
                for (const auto& spot : floor.getSpots()) {
                    if (spot.getType() == spotType &&
                        spot.getStatus() == SpotStatus::Available) {
                        if (floor.reserveSpot(spot.getSpotId())) {
                            return SpotAllocation{
                                floor.getFloorId(),
                                spot.getSpotId(),
                                spotType
                            };
                        }
                    }
                }
            }
        }

        return nullopt;
    }
};
class ParkingLot{
    private:
    vector<Floor> floors;
    VehicleSpotCompatibility compatibility;
    SmallestSpotAllocationStrategy strategy{compatibility};
    public:
    bool addFloor(const Floor& floor){
        for (const auto& existing : floors) {
            if (existing.getFloorId() == floor.getFloorId())
                return false;
        }
        floors.push_back(floor);
        return true;
    }
    const Floor* getFloor(int floorId) const {
        for (const auto& existing : floors) {
            if (existing.getFloorId() == floorId) {
                return &existing;
            }
        }
        return nullptr;
    }
    optional<SpotAllocation> reserveSpot(VehicleType vehicleType) {
        return strategy.allocate(floors, vehicleType);
    }
    bool occupySpot(int floorId, int spotId) {
        for (auto& floor : floors) {
            if (floor.getFloorId() == floorId) {
                return floor.occupySpot(spotId);
            }
        }
        return false;
    }
    bool freeSpot(int floorId, int spotId) {
        for (auto& floor : floors) {
            if (floor.getFloorId() == floorId) {
                return floor.freeSpot(spotId);
            }
        }
        return false;
    }
};
class ParkingTicket{
    private:
    int ticketId;
    int floorId;
    int spotId;
    SpotType spotType;
    time_t entryTime;
    int hourlyRate;
    int minimumCharge;
    TicketStatus status;
    string licensePlate;
    public:
    ParkingTicket(int id, int fId, int sId, SpotType sType, time_t entry, int rate, int minCharge, const string& plate):
        ticketId(id), floorId(fId), spotId(sId), spotType(sType),
        entryTime(entry), hourlyRate(rate), minimumCharge(minCharge),
        status(TicketStatus::Active), licensePlate(plate) {};
    TicketStatus getStatus()const{
        return status;
    }
    int getTicketId() const{
        return ticketId;
    }
    int getHourlyRate() const{
        return hourlyRate;
    }
    int getMinimumCharge() const{
        return minimumCharge;
    }
    int getFloorId() const{
        return floorId;
    }
    int getSpotId() const{
        return spotId;
    }
    SpotType getSpotType() const{
        return spotType;
    }
    time_t getEntryTime() const{
        return entryTime;
    }
    const string& getLicensePlate() const{
        return licensePlate;
    }
    void closeTicket() {
        status = TicketStatus::Closed;
    }
};
class ParkingTicketManager{
    private:
   unordered_map<int, ParkingTicket> tickets;
    int nextTicketId = 1;
    public:

    const ParkingTicket* createTicket(
    int floorId,
    int spotId,
    SpotType spotType,
    time_t entryTime,
    int hourlyRate,
    int minimumCharge,
    const string& licensePlate
) {
    int ticketId = nextTicketId++;

    ParkingTicket ticket(
        ticketId, floorId, spotId, spotType,
        entryTime, hourlyRate, minimumCharge, licensePlate
    );

    auto [it, inserted] = tickets.emplace(ticketId, ticket);

    if (!inserted)
        return nullptr;

    return &it->second;
}
    const ParkingTicket* getTicket(int ticketId) const {
        auto it = tickets.find(ticketId);
        if (it != tickets.end()) {
            return &(it->second);
        }
        return nullptr;
    }
    bool closeTicket(int ticketId) {
        auto it = tickets.find(ticketId);
        if (it != tickets.end()) {
            it->second.closeTicket();
            return true;
        }
        return false;
    }
};
class ParkingSystem{
    private:
    ParkingLot parkingLot;
    ParkingTicketManager ticketManager;
    public:
    ParkingLot& getParkingLot() {
        return parkingLot;
    }
    ParkingTicketManager& getTicketManager() {
        return ticketManager;
    }
    const ParkingTicket* parkVehicle(const Vehicle& vehicle) {
        auto allocation = parkingLot.reserveSpot(vehicle.getType());
        if (!allocation) {
            cout << "No available spot for vehicle type: " << static_cast<int>(vehicle.getType()) << endl;
            return nullptr;
        }
        int minimumCharge;
        if (allocation->spotType == SpotType::Bike) {
            minimumCharge = 2;
        } else if (allocation->spotType == SpotType::Compact) {
            minimumCharge = 5;
        } else {
            minimumCharge = 10;
        }
        int hourlyRate ;
        if (allocation->spotType == SpotType::Bike) {
            hourlyRate = 1;
        } else if (allocation->spotType == SpotType::Compact) {
            hourlyRate = 3;
        } else {
            hourlyRate = 5;
        }
        time_t entryTime = time(nullptr);
        const ParkingTicket* ticket = ticketManager.createTicket(
            allocation->floorId,
            allocation->spotId,
            allocation->spotType,
            entryTime,
            hourlyRate, 
            minimumCharge,
            vehicle.getLicensePlate()
        );

        if (ticket) {
            cout << "Vehicle parked. Ticket ID: " << ticket->getTicketId() << endl;
            parkingLot.occupySpot(allocation->floorId, allocation->spotId);
            return ticket;
        } else {
            cout << "Failed to create parking ticket." << endl;
            parkingLot.freeSpot(allocation->floorId, allocation->spotId);
            return nullptr;
        }
    }

};
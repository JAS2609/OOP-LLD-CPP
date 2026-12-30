#include <iostream>
#include <string>
#include <vector>
#include <optional>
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

class ParkingLot{
    private:
    vector<Floor> floors;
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
       vector<SpotType> preference;
        switch (vehicleType) {
            case VehicleType::Bike:
                preference = {SpotType::Bike, SpotType::Compact, SpotType::Large};
                break;

            case VehicleType::Car:
                preference = {SpotType::Compact, SpotType::Large};
                break;

            case VehicleType::Truck:
                preference = {SpotType::Large};
                break;
                default:
                return nullopt;
        }
        for(SpotType spotType : preference) {
            for (auto& floor : floors) {
                for (const auto& spot : floor.getSpots()) {
                    if (spot.getType() == spotType && spot.getStatus() == SpotStatus::Available) {
                        if (floor.reserveSpot(spot.getSpotId())) {
                            return SpotAllocation{floor.getFloorId(), spot.getSpotId(), spotType};
                        }
                    }
                }
            }
        }
        return nullopt;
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

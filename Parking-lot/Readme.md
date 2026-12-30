# Parking Lot Management System (C++)

A low-level design and C++17 implementation of a Parking Lot Management System. The project demonstrates object-oriented design, SOLID principles, design patterns, object relationships, and handling of failure scenarios.

## 1. Problem Statement

Design a parking lot management system that supports multiple floors, different vehicle types, and different parking spot types.

The system should allocate compatible parking spots, issue parking tickets, calculate parking fees, process payments, and release spots when vehicles exit.

The system should also handle payment failures and partial failures without charging customers twice.

## 2. Functional Requirements

- Support multiple parking floors.
- Support three vehicle types: Bike, Car, and Truck.
- Support three parking spot types: Bike, Compact, and Large.
- Allocate the smallest compatible available spot.
- Allow smaller vehicles to occupy larger spots when necessary.
- Prevent larger vehicles from occupying smaller spots.
- Generate a parking ticket at entry.
- Calculate fees based on parking duration and the actual spot type.
- Support Cash, Card, and UPI payments.
- Release parking spots after successful payment.
- Maintain ticket and payment transaction records.
- Support payment retries without duplicate successful charges.

## 3. Vehicle and Spot Compatibility

| Vehicle | Bike Spot | Compact Spot | Large Spot |
|---|---|---|---|
| Bike | Yes | Yes | Yes |
| Car | No | Yes | Yes |
| Truck | No | No | Yes |

### Spot allocation priority

The system always prefers the smallest compatible spot type.

- Bike: Bike → Compact → Large
- Car: Compact → Large
- Truck: Large

Within each spot type, floors are checked in ascending order of their insertion order.

The implementation uses a linear scan because the exercise assumes a relatively small parking lot.

## 4. Entities and Class Responsibilities

### Vehicle
Represents a vehicle entering the parking lot.

Attributes:
- VehicleType
- License plate

### ParkingSpot
Represents an individual parking spot.

Attributes:
- Spot ID
- Spot type
- Spot status

Responsibilities:
- Reserve a spot.
- Occupy a reserved spot.
- Release an occupied or reserved spot.

### Floor
Represents a parking floor.

Attributes:
- Floor ID
- Collection of parking spots

Responsibilities:
- Add parking spots.
- Prevent duplicate spot IDs on the same floor.
- Find spots.
- Delegate spot state transitions.

### ParkingLot
Represents the complete parking facility.

Attributes:
- Collection of floors
- VehicleSpotCompatibility
- SmallestSpotAllocationStrategy

Responsibilities:
- Add floors.
- Allocate compatible spots.
- Reserve, occupy, and release spots.
- Check spot availability.

### VehicleSpotCompatibility
Determines whether a vehicle can fit into a particular spot type.

### SpotAllocationStrategy
Abstract interface for parking spot allocation policies.

### SmallestSpotAllocationStrategy
Implements the policy of selecting the smallest compatible available spot.

### ParkingTicket
Represents an active parking session.

Attributes:
- Ticket ID
- Floor ID
- Spot ID
- Spot type
- Vehicle license plate
- Entry time
- Hourly rate
- Minimum charge
- Ticket status

The ticket stores a snapshot of the pricing configuration at entry so that subsequent pricing changes do not affect an existing parking session.

### ParkingTicketManager
Responsible for:
- Creating tickets.
- Retrieving tickets.
- Closing tickets.
- Maintaining ticket records.

### PricingStrategy
Abstract interface responsible for pricing configuration and fee calculation.

### FixedPricingStrategy
Implements fixed pricing based on parking spot type.

### PaymentMethod
Abstract interface for payment methods.

Concrete implementations:
- CashPayment
- CardPayment
- UPIPayment

### PaymentTransaction
Represents an individual payment attempt.

Attributes:
- Transaction ID
- Ticket ID
- Amount
- Payment status

### PaymentProcessor
Responsible for:
- Executing payment methods.
- Recording payment transactions.
- Finding successful transactions.
- Preventing duplicate successful payments during retries.

### ParkingSystem
Acts as the main coordinator.

Responsibilities:
- Coordinate vehicle entry.
- Coordinate ticket generation.
- Coordinate fee calculation.
- Coordinate payment processing.
- Coordinate spot release and ticket closure.
- Handle rollback and retry scenarios.

## 5. Class Relationships

- ParkingLot **composes** multiple Floor objects.
- Floor **composes** multiple ParkingSpot objects.
- ParkingLot uses VehicleSpotCompatibility to validate vehicle-spot compatibility.
- ParkingLot uses SpotAllocationStrategy for allocation.
- SmallestSpotAllocationStrategy implements SpotAllocationStrategy.
- ParkingTicketManager manages ParkingTicket records.
- PricingStrategy is implemented by FixedPricingStrategy.
- PaymentMethod is implemented by CashPayment, CardPayment, and UPIPayment.
- PaymentProcessor manages PaymentTransaction records and invokes PaymentMethod.
- ParkingSystem coordinates ParkingLot, ParkingTicketManager, PricingStrategy, and PaymentProcessor.

## 6. Important Workflows

### Vehicle Entry

1. Vehicle arrives.
2. ParkingSystem requests a compatible spot from ParkingLot.
3. ParkingLot reserves the selected spot.
4. PricingStrategy provides the pricing configuration based on the actual spot type.
5. ParkingTicketManager creates a ticket.
6. ParkingLot changes the spot status from RESERVED to OCCUPIED.
7. The ticket is returned to the caller.

If ticket creation fails, the reservation is rolled back.

If occupancy fails, the ticket is closed and the reservation is released.

### Vehicle Exit

1. ParkingSystem retrieves and validates the ticket.
2. PricingStrategy calculates the parking fee.
3. PaymentProcessor processes the selected payment method.
4. On successful payment, ParkingLot releases the spot.
5. ParkingTicketManager closes the ticket.

If payment fails, the ticket remains ACTIVE and the spot remains OCCUPIED.

If payment succeeds but spot release fails, the successful transaction is retained. A retry skips payment and attempts spot release again.

## 7. Parking Spot Lifecycle

```text
AVAILABLE
    |
    | reserveSpot()
    v
RESERVED
    |
    | occupySpot()
    v
OCCUPIED
    |
    | freeSpot()
    v
AVAILABLE
```

A failed ticket creation causes the RESERVED spot to return to AVAILABLE.

## 8. Ticket and Payment Lifecycles

**Ticket lifecycle**

```text
ACTIVE → CLOSED
```

**Payment transaction lifecycle**

```text
PENDING → SUCCESS
        → FAILED
```

Each payment attempt has its own transaction record. A successful transaction associated with a ticket prevents another successful charge for that ticket during a retry.

## 9. Pricing Rules

The exercise uses the following fixed pricing configuration:

| Spot Type | Hourly Rate | Minimum Charge |
|---|---:|---:|
| Bike | ₹10 | ₹20 |
| Compact | ₹20 | ₹40 |
| Large | ₹40 | ₹80 |

Fee calculation:

```text
Billable Hours = Ceiling(Parking Duration in Hours)

Final Fee = Maximum(
    Minimum Charge,
    Billable Hours × Hourly Rate
)
```

Started-hour billing is used. For example, parking for 2 hours and 1 minute is charged as 3 hours.

The fee is based on the actual spot occupied, not the vehicle type.

## 10. Design Patterns and Principles

### Strategy Pattern
Used for:
- Spot allocation through SpotAllocationStrategy.
- Pricing through PricingStrategy.
- Payment methods through PaymentMethod.

These abstractions allow implementations to be replaced without changing the coordinating classes.

### Dependency Injection
ParkingSystem receives PricingStrategy through its constructor rather than creating a concrete pricing implementation internally.

### Composition
ParkingLot contains Floor objects, and Floor contains ParkingSpot objects.

### SOLID Principles

- **Single Responsibility Principle:** Separate responsibilities for allocation, compatibility, ticket management, pricing, and payments.
- **Open/Closed Principle:** New allocation, pricing, and payment strategies can be introduced through existing abstractions.
- **Liskov Substitution Principle:** Concrete strategies and payment methods implement their respective interfaces.
- **Dependency Inversion Principle:** High-level coordination depends on abstractions such as PricingStrategy and PaymentMethod.

## 11. Complexity Analysis

Let:
- F = Number of floors.
- S = Maximum number of spots per floor.
- T = Number of spot types (3 in this implementation).
- P = Number of payment transactions.

| Operation | Complexity |
|---|---|
| Spot allocation | O(T × F × S) |
| Spot lookup within a floor | O(S) |
| Floor lookup | O(F) |
| Ticket lookup | Average O(1) |
| Ticket creation | Average O(1) |
| Successful payment lookup | O(P) |

The allocation strategy uses linear scanning rather than additional indexing structures to keep the implementation straightforward.

## 12. Technologies

- C++17
- STL: vector, unordered_map, optional
- Object-Oriented Programming
- UML / Low-Level Design concepts

## 13. Build and Run

Compile using:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o parking_lot
```

Run:

```bash
./parking_lot
```

On Windows:

```bash
parking_lot.exe
```

## 14. Current Scope and Limitations

This is an educational LLD implementation, not a production parking platform.

Current simplifications:
- Fixed pricing configuration.
- Simulated payment processing.
- In-memory ticket and transaction storage.
- Linear spot allocation.
- No reservation system.
- No database persistence or distributed coordination.
- No explicit concurrent entry-gate handling.

Future improvements could include persistent storage, thread-safe allocation, payment-provider integration, additional pricing strategies, and automated unit tests.

---

**Project Goal:** Demonstrate practical C++ OOP, object relationships, design patterns, responsibility separation, and robust workflow handling through a Parking Lot Management System.
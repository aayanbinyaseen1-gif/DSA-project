#ifndef MODELS_H
#define MODELS_H

#include <string>
#include <vector>

// =============================================================
//  The plain records (structs) the system works with.
// =============================================================

struct Donor {
    int id;                 // e.g. 101
    std::string name;
    std::string type;       // Restaurant, Bakery, Grocery Store, ...
    int location;           // node number in the city graph
    int unitsDonated;       // total servings given so far
};

struct Organization {
    int id;                 // e.g. 201
    std::string name;
    std::string type;       // Shelter, Orphanage, Food Bank, ...
    int location;
    int peopleServed;
    int unitsReceived;
};

struct FoodItem {
    int id;
    int donorId;
    std::string name;
    std::string category;   // Cooked Meals, Bakery, Produce, Dairy, Packaged
    int quantity;           // servings
    int expiryDay;          // last day the food is safe to eat
    int addedDay;

    // The min-heap uses this: food that expires sooner is "smaller".
    bool operator<(const FoodItem& other) const {
        if (expiryDay != other.expiryDay) return expiryDay < other.expiryDay;
        return id < other.id;   // same day -> older donation first
    }
};

struct Request {
    int id;
    int orgId;
    std::string category;
    int quantity;           // servings asked for
    int fulfilled;          // servings delivered so far
    std::string status;     // Waiting, Partial, Completed
    int dayMade;
    int ticket;             // 0 = no ticket yet, so it can't be delivered
};

struct Delivery {
    int id;
    int requestId;
    int orgId;
    int donorId;
    std::string foodName;
    std::string category;
    int quantity;
    int distance;           // metres, from Dijkstra
    std::vector<int> route; // places along the way
    int day;
};

struct LogEntry {
    int day;
    std::string kind;       // donation, request, delivery, spoiled, partner, info
    std::string text;
};

#endif

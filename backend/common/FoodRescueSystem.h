#ifndef FOOD_RESCUE_SYSTEM_H
#define FOOD_RESCUE_SYSTEM_H

#include <string>
#include <vector>
#include "../Asma_Ibrahimi/Models.h"
#include "../Aayan_Bin_Yaseen/LinkedList.h"
#include "../Aayan_Bin_Yaseen/Queue.h"
#include "../Ahmed_Tariq/MinHeap.h"
#include "../Asma_Ibrahimi/HashTable.h"
#include "../Muhammad_Daniyal/Graph.h"

// Names for the map nodes (graph node numbers), so the sample data is readable.
// The order must match the order of addLocation() calls in buildCityMap().
enum Place { F10, F8, F7, F6, BLUE_AREA, G11, G10, G9, G8, G6, H12, H9, I10, I8 };

// The answer to every "action" (add donor, serve request, ...)
struct Result {
    bool ok;
    std::string message;
    std::string field;   // when input is wrong: the form field to fix
    Result(bool isOk, const std::string& msg, const std::string& badField = "")
        : ok(isOk), message(msg), field(badField) {}
};

// =============================================================
//  FoodRescueSystem: the whole project in one class.
//
//  Where each data structure is used:
//    HashTable<Donor>         donors          -> O(1) lookup by ID
//    HashTable<Organization>  organizations   -> O(1) lookup by ID
//    MinHeap<FoodItem>        inventory       -> soonest expiry on top
//    Queue<Request>           requestQueue    -> waiting for a ticket, first come first served
//    Queue<Request>           ticketQueue     -> has a ticket, waiting for delivery
//    LinkedList<...>          history / log   -> growing records
//    Graph                    cityMap         -> roads + Dijkstra
//    Merge sort (Sorting.h)                   -> sorted views
// =============================================================

class FoodRescueSystem {
private:
    HashTable<Donor> donors;
    HashTable<Organization> organizations;
    MinHeap<FoodItem> inventory;
    Queue<Request> requestQueue;
    Queue<Request> ticketQueue;
    LinkedList<Request> finishedRequests;
    LinkedList<Delivery> deliveries;
    LinkedList<FoodItem> spoiledItems;
    LinkedList<LogEntry> activityLog;
    Graph cityMap;

    int today;
    int nextDonorId, nextOrgId, nextItemId, nextRequestId, nextTicketId, nextDeliveryId;
    int unitsDelivered, unitsWasted;

    void buildCityMap();
    void loadSampleData();
    int servingsWaiting(int orgId);
    void addToLog(const std::string& kind, const std::string& text);
    int distanceToOrg(const FoodItem& item, Organization* org);
    void recordDelivery(const Request& request, Organization* org, const FoodItem& item, int amount);

    // JSON writers
    std::string donorJson(const Donor& d);
    std::string orgJson(const Organization& o);
    std::string itemJson(const FoodItem& item);
    std::string requestJson(const Request& r);
    std::string deliveryJson(const Delivery& d);
    std::string itemArrayJson(const std::vector<FoodItem>& items);
    std::string requestArrayJson(const std::vector<Request>& list);

public:
    FoodRescueSystem();
    void reset();

    // Actions
    Result addDonor(const std::string& name, const std::string& type, int location);
    Result addOrganization(const std::string& name, const std::string& type, int location, int peopleServed);
    Result addDonation(int donorId, const std::string& name, const std::string& category, int quantity, int expiresInDays);
    Result addRequest(int orgId, const std::string& category, int quantity);
    Result issueTicket();
    Result issueAllTickets();
    Result processNextRequest();
    Result processAllRequests();
    Result advanceDay();

    // Read-only views (returned as JSON text)
    std::string stateJson();
    std::string sortedInventoryJson(const std::string& sortBy);
    std::string routeJson(int from, int to);
    std::string lookupJson(const std::string& table, int id);
};

#endif

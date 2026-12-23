#include "FoodRescueSystem.h"
#include "../Ahmed_Tariq/Sorting.h"
#include "Json.h"
#include "Validation.h"

using std::string;
using std::vector;

// =============================================================
//  Shared setup and JSON output (not part of any one member's share).
//  Each member's own methods are in their folder.
// =============================================================

// Comparators used to order the lists shown on the page
static bool donorIdSmaller(const Donor& a, const Donor& b) { return a.id < b.id; }
static bool donatedMore(const Donor& a, const Donor& b) { return a.unitsDonated > b.unitsDonated; }
static bool orgIdSmaller(const Organization& a, const Organization& b) { return a.id < b.id; }

// =============================================================
//  Setup
// =============================================================

FoodRescueSystem::FoodRescueSystem() {
    buildCityMap();
    reset();
}

void FoodRescueSystem::reset() {
    donors.clear();
    organizations.clear();
    inventory.clear();
    requestQueue.clear();
    ticketQueue.clear();
    finishedRequests.clear();
    deliveries.clear();
    spoiledItems.clear();
    activityLog.clear();

    today = 1;
    nextDonorId = 101;
    nextOrgId = 201;
    nextItemId = 1;
    nextRequestId = 1;
    nextTicketId = 1;
    nextDeliveryId = 1;
    unitsDelivered = 0;
    unitsWasted = 0;

    loadSampleData();
    activityLog.clear();   // don't flood the diary with the sample entries
    addToLog("info", "Desk opened with sample donors, organisations and food.");
}

void FoodRescueSystem::loadSampleData() {
    addDonor("Tandoor House", "Restaurant", F7);              // 101
    addDonor("Butter & Crumb Bakery", "Bakery", F6);          // 102
    addDonor("Green Basket Grocers", "Grocery Store", G9);    // 103
    addDonor("Chai Khana Cafe", "Restaurant", BLUE_AREA);     // 104
    addDonor("Daily Fresh Mart", "Grocery Store", I8);        // 105
    addDonor("Saffron Caterers", "Caterer", F10);             // 106
    addDonor("Lahori Mithai Shop", "Bakery", G8);             // 107
    addDonor("Pind Dhaba", "Restaurant", G10);                // 108 -> same bucket as 101 (collision!)

    addOrganization("Hope Shelter Home", "Shelter", H9, 60);                // 201
    addOrganization("Little Stars Orphanage", "Orphanage", G11, 45);        // 202
    addOrganization("City Community Food Bank", "Food Bank", I10, 200);     // 203
    addOrganization("Sunrise Senior Home", "Elderly Care", G6, 30);         // 204
    addOrganization("Campus Food Drive", "Student Group", H12, 80);         // 205

    addDonation(101, "Daal chawal", "Cooked Meals", 30, 0);
    addDonation(101, "Chicken karahi", "Cooked Meals", 25, 1);
    addDonation(102, "Croissants", "Bakery", 24, 1);
    addDonation(102, "Sourdough loaves", "Bakery", 18, 2);
    addDonation(103, "Bananas", "Produce", 50, 3);
    addDonation(103, "Spinach bunches", "Produce", 20, 1);
    addDonation(103, "Milk cartons", "Dairy", 30, 4);
    addDonation(104, "Club sandwiches", "Cooked Meals", 15, 0);
    addDonation(105, "Yogurt tubs", "Dairy", 25, 5);
    addDonation(105, "Lentil packs", "Packaged", 40, 30);
    addDonation(105, "Rice bags", "Packaged", 20, 45);
    addDonation(106, "Chicken biryani", "Cooked Meals", 50, 1);
    addDonation(107, "Gulab jamun boxes", "Bakery", 20, 3);
    addDonation(108, "Aloo parathas", "Cooked Meals", 20, 0);

    addRequest(201, "Cooked Meals", 40);
    addRequest(202, "Dairy", 20);
    addRequest(203, "Packaged", 30);
    addRequest(204, "Bakery", 15);
    addRequest(205, "Produce", 25);
}

// =============================================================
//  JSON output
// =============================================================

string FoodRescueSystem::donorJson(const Donor& d) {
    return "{\"id\":" + num(d.id) +
           ",\"name\":" + jsonText(d.name) +
           ",\"type\":" + jsonText(d.type) +
           ",\"location\":" + num(d.location) +
           ",\"locationName\":" + jsonText(cityMap.getName(d.location)) +
           ",\"unitsDonated\":" + num(d.unitsDonated) +
           ",\"bucket\":" + num(donors.hash(d.id)) + "}";
}

string FoodRescueSystem::orgJson(const Organization& o) {
    return "{\"id\":" + num(o.id) +
           ",\"name\":" + jsonText(o.name) +
           ",\"type\":" + jsonText(o.type) +
           ",\"location\":" + num(o.location) +
           ",\"locationName\":" + jsonText(cityMap.getName(o.location)) +
           ",\"peopleServed\":" + num(o.peopleServed) +
           ",\"unitsReceived\":" + num(o.unitsReceived) +
           ",\"bucket\":" + num(organizations.hash(o.id)) + "}";
}

string FoodRescueSystem::itemJson(const FoodItem& item) {
    Donor* donor = donors.find(item.donorId);
    return "{\"id\":" + num(item.id) +
           ",\"donorId\":" + num(item.donorId) +
           ",\"donorName\":" + jsonText(donor ? donor->name : "Unknown") +
           ",\"name\":" + jsonText(item.name) +
           ",\"category\":" + jsonText(item.category) +
           ",\"quantity\":" + num(item.quantity) +
           ",\"expiryDay\":" + num(item.expiryDay) +
           ",\"daysLeft\":" + num(item.expiryDay - today) +
           ",\"addedDay\":" + num(item.addedDay) + "}";
}

string FoodRescueSystem::requestJson(const Request& r) {
    Organization* org = organizations.find(r.orgId);
    return "{\"id\":" + num(r.id) +
           ",\"orgId\":" + num(r.orgId) +
           ",\"orgName\":" + jsonText(org ? org->name : "Unknown") +
           ",\"category\":" + jsonText(r.category) +
           ",\"quantity\":" + num(r.quantity) +
           ",\"fulfilled\":" + num(r.fulfilled) +
           ",\"status\":" + jsonText(r.status) +
           ",\"ticket\":" + num(r.ticket) +
           ",\"day\":" + num(r.dayMade) + "}";
}

string FoodRescueSystem::deliveryJson(const Delivery& d) {
    Organization* org = organizations.find(d.orgId);
    Donor* donor = donors.find(d.donorId);
    return "{\"id\":" + num(d.id) +
           ",\"requestId\":" + num(d.requestId) +
           ",\"orgName\":" + jsonText(org ? org->name : "Unknown") +
           ",\"donorName\":" + jsonText(donor ? donor->name : "Unknown") +
           ",\"food\":" + jsonText(d.foodName) +
           ",\"category\":" + jsonText(d.category) +
           ",\"quantity\":" + num(d.quantity) +
           ",\"distance\":" + kmText(d.distance) +
           ",\"route\":" + jsonNumberArray(d.route) +
           ",\"day\":" + num(d.day) + "}";
}

string FoodRescueSystem::itemArrayJson(const vector<FoodItem>& items) {
    string out = "[";
    for (size_t i = 0; i < items.size(); i++) {
        if (i > 0) out += ",";
        out += itemJson(items[i]);
    }
    return out + "]";
}

string FoodRescueSystem::requestArrayJson(const vector<Request>& list) {
    string out = "[";
    for (size_t i = 0; i < list.size(); i++) {
        if (i > 0) out += ",";
        out += requestJson(list[i]);
    }
    return out + "]";
}

// Picture of a hash table: for every bucket, the keys in its chain
template <typename T>
static string bucketsJson(const HashTable<T>& table) {
    string out = "[";
    for (int b = 0; b < HashTable<T>::TABLE_SIZE; b++) {
        if (b > 0) out += ",";
        out += jsonNumberArray(table.keysInBucket(b));
    }
    return out + "]";
}

// Everything the front end needs in a single response
string FoodRescueSystem::stateJson() {
    const vector<FoodItem>& heapArray = inventory.getArray();

    int servingsInStock = 0, expiringToday = 0;
    for (size_t i = 0; i < heapArray.size(); i++) {
        servingsInStock += heapArray[i].quantity;
        if (heapArray[i].expiryDay == today) expiringToday++;
    }

    string s = "{";
    s += "\"today\":" + num(today);

    s += ",\"stats\":{";
    s += "\"donors\":" + num(donors.size());
    s += ",\"organizations\":" + num(organizations.size());
    s += ",\"itemsInStock\":" + num(inventory.size());
    s += ",\"unitsInStock\":" + num(servingsInStock);
    s += ",\"expiringToday\":" + num(expiringToday);
    s += ",\"pendingRequests\":" + num(requestQueue.size() + ticketQueue.size());
    s += ",\"completedRequests\":" + num(finishedRequests.size());
    s += ",\"deliveries\":" + num(deliveries.size());
    s += ",\"unitsDelivered\":" + num(unitsDelivered);
    s += ",\"unitsWasted\":" + num(unitsWasted);
    s += "}";

    // ---- the rules the forms follow (see Validation.cpp) ----
    s += ",\"donorRules\":{";
    for (size_t t = 0; t < donorTypes().size(); t++) {
        if (t > 0) s += ",";
        s += jsonText(donorTypes()[t]) + ":[";
        bool first = true;
        for (size_t c = 0; c < foodCategories().size(); c++) {
            if (!canDonate(donorTypes()[t], foodCategories()[c])) continue;
            if (!first) s += ",";
            first = false;
            s += jsonText(foodCategories()[c]);
        }
        s += "]";
    }
    s += "},\"shelfLife\":{";
    for (size_t c = 0; c < foodCategories().size(); c++) {
        if (c > 0) s += ",";
        s += jsonText(foodCategories()[c]) + ":" + num(maxShelfLife(foodCategories()[c]));
    }
    s += "},\"mealsPerPerson\":" + num(MEALS_PER_PERSON);

    // ---- city map (graph) ----
    s += ",\"locations\":[";
    for (int i = 0; i < cityMap.size(); i++) {
        if (i > 0) s += ",";
        s += "{\"id\":" + num(i) + ",\"name\":" + jsonText(cityMap.getName(i)) +
             ",\"x\":" + num(cityMap.getX(i)) + ",\"y\":" + num(cityMap.getY(i)) + "}";
    }
    s += "],\"roads\":[";
    bool firstRoad = true;
    for (int i = 0; i < cityMap.size(); i++) {
        for (ListNode<Edge>* road = cityMap.getRoads(i); road != nullptr; road = road->next) {
            if (road->data.to < i) continue;   // each road is stored twice; print it once
            if (!firstRoad) s += ",";
            firstRoad = false;
            s += "{\"from\":" + num(i) + ",\"to\":" + num(road->data.to) + ",\"km\":" + kmText(road->data.weight) + "}";
        }
    }
    s += "]";

    // ---- donors & organisations (hash tables, merge-sorted for display) ----
    vector<Donor> donorList = donors.getAll();
    sortItems(donorList, donorIdSmaller);
    s += ",\"donors\":[";
    for (size_t i = 0; i < donorList.size(); i++) {
        if (i > 0) s += ",";
        s += donorJson(donorList[i]);
    }
    s += "]";

    vector<Donor> leaderboard = donorList;
    sortItems(leaderboard, donatedMore);
    s += ",\"leaderboard\":[";
    for (size_t i = 0; i < leaderboard.size(); i++) {
        if (i > 0) s += ",";
        s += donorJson(leaderboard[i]);
    }
    s += "]";

    vector<Organization> orgList = organizations.getAll();
    sortItems(orgList, orgIdSmaller);
    s += ",\"organizations\":[";
    for (size_t i = 0; i < orgList.size(); i++) {
        if (i > 0) s += ",";
        s += orgJson(orgList[i]);
    }
    s += "]";

    s += ",\"donorBuckets\":" + bucketsJson(donors);
    s += ",\"orgBuckets\":" + bucketsJson(organizations);

    // ---- inventory (min-heap) ----
    s += ",\"heap\":" + itemArrayJson(heapArray);

    // Top 5 to give away first: extract from a COPY of the heap
    MinHeap<FoodItem> copy = inventory;
    vector<FoodItem> eatFirst;
    while (!copy.isEmpty() && eatFirst.size() < 5) {
        eatFirst.push_back(copy.extractMin());
    }
    s += ",\"eatFirst\":" + itemArrayJson(eatFirst);

    // ---- requests (queue) and history (linked lists) ----
    s += ",\"queue\":" + requestArrayJson(requestQueue.toVector());
    s += ",\"tickets\":" + requestArrayJson(ticketQueue.toVector());
    s += ",\"history\":" + requestArrayJson(finishedRequests.toVector());

    s += ",\"deliveries\":[";
    int shown = 0;
    for (ListNode<Delivery>* cur = deliveries.getHead(); cur != nullptr && shown < 50; cur = cur->next, shown++) {
        if (shown > 0) s += ",";
        s += deliveryJson(cur->data);
    }
    s += "]";

    s += ",\"spoiled\":" + itemArrayJson(spoiledItems.toVector());

    s += ",\"log\":[";
    shown = 0;
    for (ListNode<LogEntry>* cur = activityLog.getHead(); cur != nullptr && shown < 40; cur = cur->next, shown++) {
        if (shown > 0) s += ",";
        s += "{\"day\":" + num(cur->data.day) + ",\"kind\":" + jsonText(cur->data.kind) +
             ",\"text\":" + jsonText(cur->data.text) + "}";
    }
    s += "]";

    s += "}";
    return s;
}

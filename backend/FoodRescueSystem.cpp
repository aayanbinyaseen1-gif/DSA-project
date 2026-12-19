#include "FoodRescueSystem.h"
#include "Sorting.h"
#include "Json.h"
#include <cctype>

using std::string;
using std::vector;

// =============================================================
//  Comparators for merge sort
//  Each returns true when `a` should come before `b`.
// =============================================================

static string lowercase(string text) {
    for (size_t i = 0; i < text.size(); i++) {
        text[i] = (char)std::tolower((unsigned char)text[i]);
    }
    return text;
}

static bool expiresSooner(const FoodItem& a, const FoodItem& b) { return a.expiryDay < b.expiryDay; }
static bool hasMoreServings(const FoodItem& a, const FoodItem& b) { return a.quantity > b.quantity; }
static bool nameComesFirst(const FoodItem& a, const FoodItem& b) { return lowercase(a.name) < lowercase(b.name); }
static bool categoryComesFirst(const FoodItem& a, const FoodItem& b) {
    if (a.category != b.category) return a.category < b.category;
    return a.expiryDay < b.expiryDay;
}
static bool donorIdSmaller(const Donor& a, const Donor& b) { return a.id < b.id; }
static bool donatedMore(const Donor& a, const Donor& b) { return a.unitsDonated > b.unitsDonated; }
static bool orgIdSmaller(const Organization& a, const Organization& b) { return a.id < b.id; }

// A batch of food that could be used for a request
struct Candidate {
    FoodItem item;
    int distance;    // km from its donor to the organisation
};
static bool closerDonor(const Candidate& a, const Candidate& b) { return a.distance < b.distance; }

static string num(int n) { return std::to_string(n); }

// Names for the map nodes, so the sample data is readable.
// The order here must match the order of addLocation() calls.
enum Place { F10, F8, F7, F6, BLUE_AREA, G11, G10, G9, G8, G6, H12, H9, I10, I8 };

// =============================================================
//  Setup
// =============================================================

FoodRescueSystem::FoodRescueSystem() {
    buildCityMap();
    reset();
}

void FoodRescueSystem::buildCityMap() {
    // name, x, y   (x/y are only for drawing the map)
    cityMap.addLocation("F-10", 170, 135);
    cityMap.addLocation("F-8", 320, 125);
    cityMap.addLocation("F-7", 445, 115);
    cityMap.addLocation("F-6", 565, 105);
    cityMap.addLocation("Blue Area", 530, 195);
    cityMap.addLocation("G-11", 85, 245);
    cityMap.addLocation("G-10", 200, 250);
    cityMap.addLocation("G-9", 320, 260);
    cityMap.addLocation("G-8", 440, 270);
    cityMap.addLocation("G-6", 625, 225);
    cityMap.addLocation("H-12", 110, 375);
    cityMap.addLocation("H-9", 360, 375);
    cityMap.addLocation("I-10", 220, 465);
    cityMap.addLocation("I-8", 460, 465);

    // roads with distance in km
    cityMap.addRoad(F10, F8, 4);
    cityMap.addRoad(F8, F7, 3);
    cityMap.addRoad(F7, F6, 2);
    cityMap.addRoad(F7, BLUE_AREA, 2);
    cityMap.addRoad(F6, BLUE_AREA, 3);
    cityMap.addRoad(F6, G6, 4);
    cityMap.addRoad(BLUE_AREA, G6, 2);
    cityMap.addRoad(BLUE_AREA, G8, 2);
    cityMap.addRoad(F10, G10, 3);
    cityMap.addRoad(F10, G11, 4);
    cityMap.addRoad(F8, G9, 3);
    cityMap.addRoad(G11, G10, 2);
    cityMap.addRoad(G10, G9, 3);
    cityMap.addRoad(G9, G8, 3);
    cityMap.addRoad(G8, G6, 5);
    cityMap.addRoad(G11, H12, 3);
    cityMap.addRoad(H12, H9, 8);
    cityMap.addRoad(H12, I10, 6);
    cityMap.addRoad(G9, H9, 3);
    cityMap.addRoad(G8, H9, 4);
    cityMap.addRoad(H9, I10, 4);
    cityMap.addRoad(H9, I8, 3);
    cityMap.addRoad(I10, I8, 6);
}

void FoodRescueSystem::reset() {
    donors.clear();
    organizations.clear();
    inventory.clear();
    requestQueue.clear();
    finishedRequests.clear();
    deliveries.clear();
    spoiledItems.clear();
    activityLog.clear();

    today = 1;
    nextDonorId = 101;
    nextOrgId = 201;
    nextItemId = 1;
    nextRequestId = 1;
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

void FoodRescueSystem::addToLog(const string& kind, const string& text) {
    LogEntry entry;
    entry.day = today;
    entry.kind = kind;
    entry.text = text;
    activityLog.pushFront(entry);   // newest first
}

// =============================================================
//  Register donors and organisations  (Hash Table insert)
// =============================================================

Result FoodRescueSystem::addDonor(const string& name, const string& type, int location) {
    if (name.empty()) return Result(false, "Please give the donor a name.");
    if (!cityMap.isValid(location)) return Result(false, "Please pick where the donor is located.");

    Donor d;
    d.id = nextDonorId++;
    d.name = name;
    d.type = type.empty() ? "Restaurant" : type;
    d.location = location;
    d.unitsDonated = 0;
    donors.insert(d.id, d);

    addToLog("partner", d.name + " joined as a donor in " + cityMap.getName(location) + ".");
    return Result(true, d.name + " registered as donor D-" + num(d.id) + ".");
}

Result FoodRescueSystem::addOrganization(const string& name, const string& type, int location, int peopleServed) {
    if (name.empty()) return Result(false, "Please give the organisation a name.");
    if (!cityMap.isValid(location)) return Result(false, "Please pick where the organisation is located.");
    if (peopleServed <= 0) return Result(false, "People served must be at least 1.");

    Organization o;
    o.id = nextOrgId++;
    o.name = name;
    o.type = type.empty() ? "Shelter" : type;
    o.location = location;
    o.peopleServed = peopleServed;
    o.unitsReceived = 0;
    organizations.insert(o.id, o);

    addToLog("partner", o.name + " joined, serving " + num(peopleServed) + " people in " + cityMap.getName(location) + ".");
    return Result(true, o.name + " registered as organisation O-" + num(o.id) + ".");
}

// =============================================================
//  Donations  (Min-Heap insert)
// =============================================================

Result FoodRescueSystem::addDonation(int donorId, const string& name, const string& category,
                                     int quantity, int expiresInDays) {
    Donor* donor = donors.find(donorId);       // O(1) hash lookup
    if (donor == nullptr) return Result(false, "That donor does not exist.");
    if (name.empty()) return Result(false, "What food is it? Please enter a name.");
    if (category.empty()) return Result(false, "Please choose a category.");
    if (quantity <= 0 || quantity > 5000) return Result(false, "Quantity must be between 1 and 5000 servings.");
    if (expiresInDays < 0 || expiresInDays > 60) return Result(false, "Shelf life must be between 0 and 60 days.");

    FoodItem item;
    item.id = nextItemId++;
    item.donorId = donorId;
    item.name = name;
    item.category = category;
    item.quantity = quantity;
    item.expiryDay = today + expiresInDays;
    item.addedDay = today;
    inventory.insert(item);                    // O(log n)

    donor->unitsDonated += quantity;
    addToLog("donation", donor->name + " donated " + num(quantity) + " servings of " + name + ".");
    return Result(true, num(quantity) + " servings of " + name + " added to the pantry.");
}

// =============================================================
//  Requests  (Queue)
// =============================================================

Result FoodRescueSystem::addRequest(int orgId, const string& category, int quantity) {
    Organization* org = organizations.find(orgId);
    if (org == nullptr) return Result(false, "That organisation does not exist.");
    if (category.empty()) return Result(false, "Please choose what kind of food is needed.");
    if (quantity <= 0 || quantity > 5000) return Result(false, "Quantity must be between 1 and 5000 servings.");

    Request r;
    r.id = nextRequestId++;
    r.orgId = orgId;
    r.category = category;
    r.quantity = quantity;
    r.fulfilled = 0;
    r.status = "Waiting";
    r.dayMade = today;
    requestQueue.enqueue(r);                   // joins at the rear

    addToLog("request", org->name + " asked for " + num(quantity) + " servings of " + category + ".");
    return Result(true, "Request R-" + num(r.id) + " joined the queue at position " + num(requestQueue.size()) + ".");
}

void FoodRescueSystem::recordDelivery(const Request& request, Organization* org, const FoodItem& item, int amount) {
    Delivery d;
    d.id = nextDeliveryId++;
    d.requestId = request.id;
    d.orgId = org->id;
    d.donorId = item.donorId;
    d.foodName = item.name;
    d.category = item.category;
    d.quantity = amount;
    d.day = today;

    // Find the delivery route with Dijkstra: donor's location -> organisation
    Donor* donor = donors.find(item.donorId);
    int start = (donor != nullptr) ? donor->location : org->location;
    d.distance = cityMap.shortestPath(start, org->location, d.route);

    deliveries.pushFront(d);
    org->unitsReceived += amount;
    unitsDelivered += amount;

    string from = (donor != nullptr) ? donor->name : "a donor";
    addToLog("delivery", num(amount) + " servings of " + item.name + " sent from " + from +
             " to " + org->name + " (" + num(d.distance) + " km).");
}

// How far this food would travel (shortest route, in km)
int FoodRescueSystem::distanceToOrg(const FoodItem& item, Organization* org) {
    Donor* donor = donors.find(item.donorId);
    if (donor == nullptr) return 0;
    vector<int> path;   // not needed here, we only want the distance
    return cityMap.shortestPath(donor->location, org->location, path);
}

// Matching: take the request at the FRONT of the queue and give it
// the food that is closest to expiring (the top of the min-heap).
// If several batches expire on the same day, the closest donor goes first.
Result FoodRescueSystem::processNextRequest() {
    if (requestQueue.isEmpty()) return Result(false, "No requests are waiting in the queue.");

    Request request = requestQueue.dequeue();
    Organization* org = organizations.find(request.orgId);
    if (org == nullptr) return Result(false, "Request R-" + num(request.id) + " was dropped: organisation not found.");

    int stillNeeded = request.quantity - request.fulfilled;
    int givenNow = 0;
    int batchesUsed = 0;
    LinkedList<FoodItem> putBack;   // items we popped but must return to the heap

    // Work through the heap one expiry day at a time, soonest first.
    while (stillNeeded > 0 && !inventory.isEmpty()) {
        int day = inventory.peek().expiryDay;

        // 1. Pop everything that expires on this day, keeping the right kind of food
        vector<Candidate> sameDay;
        while (!inventory.isEmpty() && inventory.peek().expiryDay == day) {
            FoodItem item = inventory.extractMin();
            if (item.category != request.category) {
                putBack.pushBack(item);          // wrong kind of food, keep it for later
                continue;
            }
            Candidate c;
            c.item = item;
            c.distance = distanceToOrg(item, org);   // Dijkstra
            sameDay.push_back(c);
        }

        // 2. Closest donor first. Merge sort is stable, so if two donors are
        //    equally far, the older donation still goes first.
        sortItems(sameDay, closerDonor);

        // 3. Hand the food out in that order
        for (size_t i = 0; i < sameDay.size(); i++) {
            FoodItem item = sameDay[i].item;
            int take = (item.quantity < stillNeeded) ? item.quantity : stillNeeded;
            if (take > 0) {
                recordDelivery(request, org, item, take);
                item.quantity -= take;
                stillNeeded -= take;
                givenNow += take;
                batchesUsed++;
            }
            if (item.quantity > 0) putBack.pushBack(item);   // leftovers go back
        }
    }

    // Everything we skipped goes back into the heap
    while (!putBack.isEmpty()) {
        inventory.insert(putBack.popFront());
    }

    request.fulfilled += givenNow;

    if (request.fulfilled >= request.quantity) {
        request.status = "Completed";
        finishedRequests.pushFront(request);
        return Result(true, org->name + " received all " + num(request.quantity) + " servings of " +
                      request.category + " from " + num(batchesUsed) + " batch(es).");
    }

    // Not enough food: the request goes to the back of the line.
    request.status = (request.fulfilled > 0) ? "Partial" : "Waiting";
    requestQueue.enqueue(request);

    if (givenNow > 0) {
        return Result(true, org->name + " got " + num(givenNow) + " servings; still needs " +
                      num(request.quantity - request.fulfilled) + ". Moved to the back of the queue.");
    }
    return Result(false, "No " + request.category + " in the pantry for " + org->name +
                  ". Request moved to the back of the queue.");
}

Result FoodRescueSystem::processAllRequests() {
    int rounds = requestQueue.size();   // look at each request once
    if (rounds == 0) return Result(false, "No requests are waiting in the queue.");

    int before = finishedRequests.size();
    int deliveredBefore = unitsDelivered;
    for (int i = 0; i < rounds; i++) {
        processNextRequest();
    }
    int completed = finishedRequests.size() - before;
    int servings = unitsDelivered - deliveredBefore;

    return Result(true, "Served the queue: " + num(completed) + " request(s) completed, " +
                  num(servings) + " servings sent out, " + num(requestQueue.size()) + " still waiting.");
}

// =============================================================
//  Expiry  (Min-Heap: expired food is always at the top)
// =============================================================

Result FoodRescueSystem::advanceDay() {
    today++;
    addToLog("info", "Day " + num(today) + " started.");

    int spoiledBatches = 0;
    int spoiledServings = 0;
    while (!inventory.isEmpty() && inventory.peek().expiryDay < today) {
        FoodItem item = inventory.extractMin();
        spoiledItems.pushFront(item);
        spoiledBatches++;
        spoiledServings += item.quantity;
        addToLog("spoiled", item.name + " (" + num(item.quantity) + " servings) went past its expiry date.");
    }
    unitsWasted += spoiledServings;

    if (spoiledBatches == 0) return Result(true, "Day " + num(today) + ". Nothing spoiled overnight.");
    return Result(true, "Day " + num(today) + ". " + num(spoiledBatches) + " batch(es), " +
                  num(spoiledServings) + " servings, went off overnight.");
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
           ",\"distance\":" + num(d.distance) +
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
    s += ",\"pendingRequests\":" + num(requestQueue.size());
    s += ",\"completedRequests\":" + num(finishedRequests.size());
    s += ",\"deliveries\":" + num(deliveries.size());
    s += ",\"unitsDelivered\":" + num(unitsDelivered);
    s += ",\"unitsWasted\":" + num(unitsWasted);
    s += "}";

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
            s += "{\"from\":" + num(i) + ",\"to\":" + num(road->data.to) + ",\"km\":" + num(road->data.weight) + "}";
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

// The pantry, sorted with merge sort by the chosen field
string FoodRescueSystem::sortedInventoryJson(const string& sortBy) {
    vector<FoodItem> items = inventory.getArray();   // a copy

    string used = sortBy;
    if (sortBy == "quantity") sortItems(items, hasMoreServings);
    else if (sortBy == "name") sortItems(items, nameComesFirst);
    else if (sortBy == "category") sortItems(items, categoryComesFirst);
    else { sortItems(items, expiresSooner); used = "expiry"; }

    return "{\"sortBy\":" + jsonText(used) + ",\"items\":" + itemArrayJson(items) + "}";
}

string FoodRescueSystem::routeJson(int from, int to) {
    if (!cityMap.isValid(from) || !cityMap.isValid(to)) {
        return "{\"ok\":false,\"message\":\"Pick a valid start and destination.\"}";
    }
    vector<int> path;
    int distance = cityMap.shortestPath(from, to, path);
    if (distance < 0) {
        return "{\"ok\":false,\"message\":\"There is no road between those places.\"}";
    }
    return "{\"ok\":true,\"distance\":" + num(distance) +
           ",\"path\":" + jsonNumberArray(path) +
           ",\"explored\":" + jsonNumberArray(cityMap.getLastVisitOrder()) + "}";
}

// Shows how a hash lookup works: which bucket, how many comparisons
string FoodRescueSystem::lookupJson(const string& table, int id) {
    int comparisons = 0;
    bool found;
    int bucket;
    string name = "";

    if (table == "organizations") {
        bucket = organizations.hash(id);
        found = organizations.lookup(id, comparisons);
        if (found) name = organizations.find(id)->name;
    } else {
        bucket = donors.hash(id);
        found = donors.lookup(id, comparisons);
        if (found) name = donors.find(id)->name;
    }

    return "{\"ok\":true,\"id\":" + num(id) +
           ",\"bucket\":" + num(bucket) +
           ",\"found\":" + jsonBool(found) +
           ",\"comparisons\":" + num(comparisons) +
           ",\"name\":" + jsonText(name) + "}";
}

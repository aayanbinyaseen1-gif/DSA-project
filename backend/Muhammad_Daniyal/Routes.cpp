// =============================================================
//  City map (Graph) and delivery routes (Dijkstra)
//  Explained by: Muhammad Daniyal
//  FoodRescueSystem methods that use the Graph.
// =============================================================

#include "../common/FoodRescueSystem.h"
#include "../common/Json.h"

using std::string;
using std::vector;

void FoodRescueSystem::buildCityMap() {
    // name, x, y   (x/y are the sector's real position on the drawn map)
    cityMap.addLocation("F-10", 141, 307);
    cityMap.addLocation("F-8", 302, 191);
    cityMap.addLocation("F-7", 383, 139);
    cityMap.addLocation("F-6", 469, 91);
    cityMap.addLocation("Blue Area", 422, 182);
    cityMap.addLocation("G-11", 102, 443);
    cityMap.addLocation("G-10", 200, 390);
    cityMap.addLocation("G-9", 272, 332);
    cityMap.addLocation("G-8", 358, 278);
    cityMap.addLocation("G-6", 528, 168);
    cityMap.addLocation("H-12", 69, 588);
    cityMap.addLocation("H-9", 326, 419);
    cityMap.addLocation("I-10", 289, 564);
    cityMap.addLocation("I-8", 466, 442);

    // roads with their real driving distance in metres
    cityMap.addRoad(F10, F8, 5500);
    cityMap.addRoad(F8, F7, 2800);
    cityMap.addRoad(F7, F6, 2300);
    cityMap.addRoad(F7, BLUE_AREA, 3000);
    cityMap.addRoad(F6, BLUE_AREA, 3200);
    cityMap.addRoad(F6, G6, 2600);
    cityMap.addRoad(BLUE_AREA, G6, 3100);
    cityMap.addRoad(BLUE_AREA, G8, 3100);
    cityMap.addRoad(F10, G10, 4100);
    cityMap.addRoad(F10, G11, 4000);
    cityMap.addRoad(F8, G9, 4300);
    cityMap.addRoad(G11, G10, 2400);
    cityMap.addRoad(G10, G9, 2100);
    cityMap.addRoad(G9, G8, 2200);
    cityMap.addRoad(G8, G6, 4800);
    cityMap.addRoad(G11, H12, 5700);
    cityMap.addRoad(H12, H9, 9500);
    cityMap.addRoad(H12, I10, 5700);
    cityMap.addRoad(G9, H9, 3900);
    cityMap.addRoad(G8, H9, 4200);
    cityMap.addRoad(H9, I10, 5900);
    cityMap.addRoad(H9, I8, 4100);
    cityMap.addRoad(I10, I8, 4700);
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
             " to " + org->name + " (" + kmText(d.distance) + " km).");
}

// How far this food would travel (shortest route, in metres).
// -1 means it can't get there: unknown donor, or no road.
int FoodRescueSystem::distanceToOrg(const FoodItem& item, Organization* org) {
    Donor* donor = donors.find(item.donorId);
    if (donor == nullptr) return -1;
    vector<int> path;   // not needed here, we only want the distance
    return cityMap.shortestPath(donor->location, org->location, path);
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
    return "{\"ok\":true,\"distance\":" + kmText(distance) +
           ",\"path\":" + jsonNumberArray(path) +
           ",\"explored\":" + jsonNumberArray(cityMap.getLastVisitOrder()) + "}";
}

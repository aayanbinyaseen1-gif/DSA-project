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

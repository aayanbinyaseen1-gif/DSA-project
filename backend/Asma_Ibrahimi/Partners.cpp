// =============================================================
//  Donors and Organisations (Hash Table)
//  Explained by: Asma Ibrahimi
//  FoodRescueSystem methods that use the Hash Table.
// =============================================================

#include "../common/FoodRescueSystem.h"
#include "../common/Json.h"

using std::string;
using std::vector;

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

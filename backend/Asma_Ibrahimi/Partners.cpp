// =============================================================
//  Donors and Organisations (Hash Table)
//  Explained by: Asma Ibrahimi
//  FoodRescueSystem methods that use the Hash Table.
// =============================================================

#include "../common/FoodRescueSystem.h"
#include "../common/Json.h"
#include "../common/Validation.h"

using std::string;
using std::vector;

// =============================================================
//  Register donors and organisations  (Hash Table insert)
// =============================================================

// The same name in the same sector is the same partner. IDs are the hash
// key, not names, so this has to look through every record: O(n).
template <typename T>
static bool alreadyListed(const vector<T>& partners, const string& name, int location) {
    for (size_t i = 0; i < partners.size(); i++) {
        if (partners[i].location == location && lowercase(partners[i].name) == lowercase(name)) return true;
    }
    return false;
}

Result FoodRescueSystem::addDonor(const string& typedName, const string& type, int location) {
    string name = cleanText(typedName);
    string problem = checkName(name, "the donor's name");
    if (!problem.empty()) return Result(false, problem, "name");
    if (!isDonorType(type)) return Result(false, "Please pick a type from the list.", "type");
    if (!cityMap.isValid(location)) return Result(false, "Please pick where the donor is located.", "location");
    if (alreadyListed(donors.getAll(), name, location)) {
        return Result(false, name + " in " + cityMap.getName(location) + " is already registered.", "name");
    }

    Donor d;
    d.id = nextDonorId++;
    d.name = name;
    d.type = type;
    d.location = location;
    d.unitsDonated = 0;
    donors.insert(d.id, d);

    addToLog("partner", d.name + " joined as a donor in " + cityMap.getName(location) + ".");
    return Result(true, d.name + " registered as donor D-" + num(d.id) + ".");
}

Result FoodRescueSystem::addOrganization(const string& typedName, const string& type, int location, int peopleServed) {
    string name = cleanText(typedName);
    string problem = checkName(name, "the organisation's name");
    if (!problem.empty()) return Result(false, problem, "name");
    if (!isOrganizationType(type)) return Result(false, "Please pick a type from the list.", "type");
    if (!cityMap.isValid(location)) return Result(false, "Please pick where the organisation is located.", "location");
    if (peopleServed < 1 || peopleServed > MAX_PEOPLE_SERVED) {
        return Result(false, "People served must be a whole number from 1 to " + num(MAX_PEOPLE_SERVED) + ".", "people");
    }
    if (alreadyListed(organizations.getAll(), name, location)) {
        return Result(false, name + " in " + cityMap.getName(location) + " is already registered.", "name");
    }

    Organization o;
    o.id = nextOrgId++;
    o.name = name;
    o.type = type;
    o.location = location;
    o.peopleServed = peopleServed;
    o.unitsReceived = 0;
    organizations.insert(o.id, o);

    addToLog("partner", o.name + " joined, serving " + num(peopleServed) + " people in " + cityMap.getName(location) + ".");
    return Result(true, o.name + " registered as organisation O-" + num(o.id) + ".");
}

// Shows how a hash lookup works: which bucket, how many comparisons
string FoodRescueSystem::lookupJson(const string& table, int id) {
    if (id < 1) return "{\"ok\":false,\"message\":\"An ID is a whole number, such as 108.\"}";

    if (table != "donors" && table != "organizations") {
        return "{\"ok\":false,\"message\":\"Pick the donors or the organisations table.\"}";
    }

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

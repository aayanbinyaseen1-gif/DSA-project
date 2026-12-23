// =============================================================
//  Pantry (Min-Heap) and sorting (Merge Sort)
//  Explained by: Ahmed Tariq
//  FoodRescueSystem methods that use the Min-Heap and Merge Sort.
// =============================================================

#include "../common/FoodRescueSystem.h"
#include "../common/Json.h"
#include "../common/Validation.h"
#include "Sorting.h"

using std::string;
using std::vector;

// =============================================================
//  Comparators for merge sort
//  Each returns true when `a` should come before `b`.
// =============================================================

static bool expiresSooner(const FoodItem& a, const FoodItem& b) { return a.expiryDay < b.expiryDay; }
static bool hasMoreServings(const FoodItem& a, const FoodItem& b) { return a.quantity > b.quantity; }
static bool nameComesFirst(const FoodItem& a, const FoodItem& b) { return lowercase(a.name) < lowercase(b.name); }
static bool categoryComesFirst(const FoodItem& a, const FoodItem& b) {
    if (a.category != b.category) return a.category < b.category;
    return a.expiryDay < b.expiryDay;
}

// =============================================================
//  Donations  (Min-Heap insert)
// =============================================================

Result FoodRescueSystem::addDonation(int donorId, const string& typedName, const string& category,
                                     int quantity, int expiresInDays) {
    Donor* donor = donors.find(donorId);       // O(1) hash lookup
    if (donor == nullptr) return Result(false, "That donor does not exist.", "donorId");

    // Check everything before the heap is touched (rules are in Validation.cpp)
    string name = cleanText(typedName);
    string problem = checkName(name, "the food's name");
    if (!problem.empty()) return Result(false, problem, "name");
    problem = checkSafeToEat(name);                                       // no "rotten apples"
    if (!problem.empty()) return Result(false, problem, "name");
    if (!isCategory(category)) return Result(false, "Please choose a category.", "category");
    problem = checkFoodCategory(name, category, donor->type);             // pulao is a cooked meal
    if (!problem.empty()) return Result(false, problem, "category");
    problem = checkDonorFood(donor->name, donor->type, category);         // a mart has no kitchen
    if (!problem.empty()) return Result(false, problem, "category");
    problem = checkServings(quantity);
    if (!problem.empty()) return Result(false, problem, "quantity");
    if (expiresInDays < 0 || expiresInDays > maxShelfLife(category)) {
        return Result(false, category + " can be kept from 0 to " + num(maxShelfLife(category)) + " days.", "expiresIn");
    }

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

// =============================================================
//  Edge case tests.  Run with:  make test
//  Each check() is one "what if...?" question about the program.
// =============================================================

#include <iostream>
#include <stdexcept>
#include "../backend/common/FoodRescueSystem.h"
#include "../backend/Ahmed_Tariq/Sorting.h"

using std::string;
using std::vector;

static int passed = 0, failed = 0;

static void check(const string& what, bool ok) {
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << "\n";
    if (ok) passed++; else failed++;
}

// Runs one line of code and tells us whether it threw an exception
#define THROWS(code) ([&]() { try { code; } catch (const std::exception&) { return true; } return false; }())

static bool smaller(const int& a, const int& b) { return a < b; }

struct Pair { int key; char tag; };
static bool smallerKey(const Pair& a, const Pair& b) { return a.key < b.key; }

static FoodItem food(int id, int expiryDay) {
    FoodItem item;
    item.id = id; item.donorId = 101; item.quantity = 1; item.expiryDay = expiryDay; item.addedDay = 1;
    return item;
}

static void testHeap() {
    std::cout << "\nMin-heap\n";
    MinHeap<int> h;
    check("extractMin on an empty heap is refused", THROWS(h.extractMin()));
    check("peek on an empty heap is refused", THROWS(h.peek()));
    h.insert(5);
    check("one element comes back and leaves the heap empty", h.extractMin() == 5 && h.isEmpty());

    int values[] = {7, 3, 3, 9, 1, 1, 8, 3};
    for (int i = 0; i < 8; i++) h.insert(values[i]);
    bool ordered = true;
    int last = h.extractMin();
    while (!h.isEmpty()) { int next = h.extractMin(); if (next < last) ordered = false; last = next; }
    check("duplicates come out in order", ordered && last == 9);

    MinHeap<FoodItem> pantry;
    pantry.insert(food(9, 2)); pantry.insert(food(4, 2)); pantry.insert(food(6, 1));
    check("soonest expiry is first", pantry.extractMin().id == 6);
    check("same expiry day: the older donation is first", pantry.extractMin().id == 4);
}

static void testSorting() {
    std::cout << "\nMerge sort\n";
    vector<int> v;
    sortItems(v, smaller);
    check("empty list", v.empty());
    v.push_back(4);
    sortItems(v, smaller);
    check("one element", v.size() == 1 && v[0] == 4);
    int values[] = {5, 4, 3, 3, 1};
    v.assign(values, values + 5);
    sortItems(v, smaller);
    check("reversed list with duplicates, odd length", v[0] == 1 && v[1] == 3 && v[2] == 3 && v[4] == 5);

    Pair pairs[] = {{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}};
    vector<Pair> p(pairs, pairs + 4);
    sortItems(p, smallerKey);
    check("stable: equal items keep their order", p[0].tag == 'b' && p[1].tag == 'd' && p[2].tag == 'a' && p[3].tag == 'c');
}

static void testListAndQueue() {
    std::cout << "\nLinked list and queue\n";
    LinkedList<int> a;
    check("popFront on an empty list is refused", THROWS(a.popFront()));
    a.pushBack(1);
    a.popFront();
    a.pushBack(2);   // only works if tail was reset
    check("a list can be emptied and used again", a.size() == 1 && a.getHead()->data == 2);
    LinkedList<int> b = a;
    b.pushBack(3);
    check("changing a copy leaves the original alone", a.size() == 1 && b.size() == 2);
    LinkedList<int>& same = a;
    a = same;
    check("assigning a list to itself keeps its data", a.size() == 1 && a.getHead()->data == 2);

    Queue<int> q;
    check("dequeue on an empty queue is refused", THROWS(q.dequeue()));
    check("front of an empty queue is refused", THROWS(q.front()));
    q.enqueue(1);
    q.dequeue();
    q.enqueue(2); q.enqueue(3);
    check("a queue can be emptied and used again, first in first out", q.dequeue() == 2 && q.dequeue() == 3 && q.isEmpty());
}

static void testHashTable() {
    std::cout << "\nHash table\n";
    HashTable<int> t;
    int steps = 0;
    check("looking in an empty table finds nothing", t.find(101) == nullptr && !t.lookup(101, steps) && steps == 0);
    t.insert(101, 1); t.insert(108, 2); t.insert(115, 3);
    check("three keys in one bucket are all found", *t.find(101) == 1 && *t.find(108) == 2 && *t.find(115) == 3);
    check("the third key in a chain takes 3 comparisons", t.lookup(115, steps) && steps == 3);
    check("a missing key in a full bucket is not found", t.find(122) == nullptr);
    t.insert(108, 9);
    check("inserting the same key updates it, no duplicate", *t.find(108) == 9 && t.size() == 3);
    check("a negative key still gets a valid bucket", t.hash(-1) == 6);
}

static void testGraph() {
    std::cout << "\nGraph and Dijkstra\n";
    Graph g;
    vector<int> path;
    int a = g.addLocation("A", 0, 0), b = g.addLocation("B", 0, 0), c = g.addLocation("C", 0, 0), d = g.addLocation("D", 0, 0);
    g.addRoad(a, b, 10); g.addRoad(b, c, 10); g.addRoad(a, c, 50);
    check("two short roads beat one long road", g.shortestPath(a, c, path) == 20 && path.size() == 3);
    check("start and destination the same: distance 0", g.shortestPath(a, a, path) == 0 && path.size() == 1);
    check("no road to a place: -1 and an empty path", g.shortestPath(a, d, path) == -1 && path.empty());
    check("a place that doesn't exist: -1", g.shortestPath(a, 99, path) == -1 && g.shortestPath(-1, a, path) == -1);
    g.addRoad(a, c, 5);
    check("two roads between the same places: the shorter is used", g.shortestPath(a, c, path) == 5);
    check("negative and zero weights are refused", THROWS(g.addRoad(a, b, -5)) && THROWS(g.addRoad(a, b, 0)));
    check("a road to nowhere, or to itself, is refused", THROWS(g.addRoad(a, 99, 5)) && THROWS(g.addRoad(a, a, 5)));
}

static void testDonations() {
    std::cout << "\nDonations\n";
    FoodRescueSystem s;
    check("a donor that doesn't exist", !s.addDonation(999, "Biryani", "Cooked Meals", 5, 1).ok);
    check("0, negative and 5001 servings", !s.addDonation(101, "Biryani", "Cooked Meals", 0, 1).ok &&
          !s.addDonation(101, "Biryani", "Cooked Meals", -5, 1).ok && !s.addDonation(101, "Biryani", "Cooked Meals", 5001, 1).ok);
    check("1 and 5000 servings are allowed", s.addDonation(101, "Biryani", "Cooked Meals", 1, 1).ok &&
          s.addDonation(101, "Biryani", "Cooked Meals", 5000, 1).ok);
    check("already expired, or kept too long", !s.addDonation(101, "Biryani", "Cooked Meals", 5, -1).ok &&
          !s.addDonation(101, "Biryani", "Cooked Meals", 5, 4).ok);
    check("expiring today and the longest shelf life are allowed", s.addDonation(101, "Biryani", "Cooked Meals", 5, 0).ok &&
          s.addDonation(101, "Biryani", "Cooked Meals", 5, 3).ok);
    check("empty, spaces only, and digits only names", !s.addDonation(101, "", "Cooked Meals", 5, 1).ok &&
          !s.addDonation(101, "   ", "Cooked Meals", 5, 1).ok && !s.addDonation(101, "12345", "Cooked Meals", 5, 1).ok);
    check("chicken pulao from a mart, under either category", !s.addDonation(105, "Chicken pulao", "Cooked Meals", 5, 1).ok &&
          !s.addDonation(105, "Chicken pulao", "Packaged", 5, 1).ok);
    check("rotten or expired food", !s.addDonation(103, "Rotten apples", "Produce", 5, 1).ok &&
          !s.addDonation(105, "EXPIRED milk", "Dairy", 5, 1).ok);
}

static void testRequests() {
    std::cout << "\nRequests and matching\n";
    FoodRescueSystem s;
    check("an organisation that doesn't exist", !s.addRequest(999, "Dairy", 5).ok);
    check("one request over the limit (30 people, 91 servings)", !s.addRequest(204, "Dairy", 91).ok);
    check("several requests that add up to the limit", s.addRequest(204, "Dairy", 75).ok);   // 15 already waiting
    check("one more serving after that is refused", !s.addRequest(204, "Dairy", 1).ok);
    check("no delivery before a ticket is given", !s.processNextRequest().ok && !s.processAllRequests().ok);
    check("giving one ticket allows exactly one delivery", s.issueTicket().ok && s.processNextRequest().ok && !s.processNextRequest().ok);
    check("giving everyone a ticket", s.issueAllTickets().ok);
    check("no requests left: no ticket to give", !s.issueTicket().ok && !s.issueAllTickets().ok);
    check("requests with a ticket still count towards the limit", !s.addRequest(204, "Dairy", 1).ok);
    check("serving everyone when food runs out does not loop forever", s.processAllRequests().ok);
    check("no matching food: the request keeps its ticket and waits", !s.processNextRequest().ok);

    FoodRescueSystem t;
    t.issueAllTickets();
    t.processAllRequests();
    check("serving an empty queue", !t.processNextRequest().ok && !t.processAllRequests().ok);
    for (int day = 0; day < 60; day++) t.advanceDay();
    check("closing the day with an empty pantry", t.advanceDay().ok);
    check("a request when the pantry is empty just waits", t.addRequest(201, "Dairy", 5).ok && t.issueTicket().ok && !t.processNextRequest().ok);
}

static void testPartners() {
    std::cout << "\nPartners\n";
    FoodRescueSystem s;
    check("same name in the same sector, any capitals or spaces", !s.addDonor("  tandoor   HOUSE ", "Restaurant", F7).ok);
    check("same name in another sector is allowed", s.addDonor("Tandoor House", "Restaurant", F8).ok);
    check("a type or sector that isn't on the list", !s.addDonor("New Place", "Spaceship", F7).ok && !s.addDonor("New Place", "Hotel", 14).ok);
    check("0 people served", !s.addOrganization("New Shelter", "Shelter", F7, 0).ok);
}

int main() {
    testHeap();
    testSorting();
    testListAndQueue();
    testHashTable();
    testGraph();
    testDonations();
    testRequests();
    testPartners();
    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}

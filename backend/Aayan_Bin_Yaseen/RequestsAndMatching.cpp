// =============================================================
//  Requests (Queue) and Matching
//  Explained by: Aayan Bin Yaseen
//  FoodRescueSystem methods that use the Queue and Linked List.
// =============================================================

#include "../common/FoodRescueSystem.h"
#include "../common/Json.h"
#include "../common/Validation.h"
#include "../Ahmed_Tariq/Sorting.h"

using std::string;
using std::vector;

// A batch of food that could be used for a request
struct Candidate {
    FoodItem item;
    int distance;    // metres from its donor to the organisation
};
static Result noTicketsYet() {
    return Result(false, "No tickets are ready. Give a request a ticket on the Requests page first.");
}

static bool closerDonor(const Candidate& a, const Candidate& b) { return a.distance < b.distance; }

void FoodRescueSystem::addToLog(const string& kind, const string& text) {
    LogEntry entry;
    entry.day = today;
    entry.kind = kind;
    entry.text = text;
    activityLog.pushFront(entry);   // newest first
}

// =============================================================
//  Requests  (Queue)
// =============================================================

// Servings an organisation is still waiting for, with or without a ticket: O(n)
int FoodRescueSystem::servingsWaiting(int orgId) {
    int total = 0;
    vector<Request> noTicket = requestQueue.toVector();
    vector<Request> withTicket = ticketQueue.toVector();
    for (size_t i = 0; i < noTicket.size(); i++) {
        if (noTicket[i].orgId == orgId) total += noTicket[i].quantity - noTicket[i].fulfilled;
    }
    for (size_t i = 0; i < withTicket.size(); i++) {
        if (withTicket[i].orgId == orgId) total += withTicket[i].quantity - withTicket[i].fulfilled;
    }
    return total;
}

Result FoodRescueSystem::addRequest(int orgId, const string& category, int quantity) {
    Organization* org = organizations.find(orgId);
    if (org == nullptr) return Result(false, "That organisation does not exist.", "orgId");
    if (!isCategory(category)) return Result(false, "Please choose what kind of food is needed.", "category");
    string problem = checkServings(quantity);
    if (!problem.empty()) return Result(false, problem, "quantity");
    int most = org->peopleServed * MEALS_PER_PERSON;     // don't let one request empty the pantry
    if (quantity > most) {
        return Result(false, org->name + " feeds " + num(org->peopleServed) + " people, so it can ask for up to " +
                      num(most) + " servings at a time.", "quantity");
    }

    // Several small requests must not get around that limit, so count what is already waiting
    int waiting = servingsWaiting(orgId);
    if (waiting + quantity > most) {
        string room = (waiting >= most) ? "it can't ask for more until some are delivered."
                                        : "it can ask for up to " + num(most - waiting) + " more.";
        return Result(false, org->name + " is already waiting for " + num(waiting) + " servings, so " + room, "quantity");
    }

    Request r;
    r.id = nextRequestId++;
    r.orgId = orgId;
    r.category = category;
    r.quantity = quantity;
    r.fulfilled = 0;
    r.status = "Waiting";
    r.dayMade = today;
    r.ticket = 0;                              // gets one from issueTicket()
    requestQueue.enqueue(r);                   // joins at the rear

    addToLog("request", org->name + " asked for " + num(quantity) + " servings of " + category + ".");
    return Result(true, "Request R-" + num(r.id) + " joined the queue at position " + num(requestQueue.size()) + ".");
}

// Step 1 of 2 (Requests page): the front request gets a ticket and moves
// from the request queue to the ticket queue. O(1)
Result FoodRescueSystem::issueTicket() {
    if (requestQueue.isEmpty()) return Result(false, "No requests are waiting for a ticket.");

    Request request = requestQueue.dequeue();
    request.ticket = nextTicketId++;
    ticketQueue.enqueue(request);

    Organization* org = organizations.find(request.orgId);
    string name = (org != nullptr) ? org->name : "Request R-" + num(request.id);
    addToLog("request", name + " got ticket T-" + num(request.ticket) + ".");
    return Result(true, name + " got ticket T-" + num(request.ticket) + " and is ready for delivery.");
}

Result FoodRescueSystem::issueAllTickets() {
    if (requestQueue.isEmpty()) return Result(false, "No requests are waiting for a ticket.");
    int given = 0;
    while (!requestQueue.isEmpty()) {
        issueTicket();
        given++;
    }
    return Result(true, num(given) + " ticket(s) given out. They are ready for delivery.");
}

// Step 2 of 2 (Routes page): only requests with a ticket can be delivered.
// Matching: take the request at the FRONT of the ticket queue and give it
// the food that is closest to expiring (the top of the min-heap).
// If several batches expire on the same day, the closest donor goes first.
Result FoodRescueSystem::processNextRequest() {
    if (ticketQueue.isEmpty()) return noTicketsYet();

    Request request = ticketQueue.dequeue();
    Organization* org = organizations.find(request.orgId);
    if (org == nullptr) return Result(false, "Request R-" + num(request.id) + " was dropped: organisation not found.");

    int stillNeeded = request.quantity - request.fulfilled;
    int givenNow = 0;
    int batchesUsed = 0;
    bool noRoad = false;            // found the right food, but it can't be driven there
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
            if (c.distance < 0) {                    // unreachable: -1 must not count as "closest"
                noRoad = true;
                putBack.pushBack(item);
                continue;
            }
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

    // Not enough food: the request keeps its ticket and goes to the back of the line.
    request.status = (request.fulfilled > 0) ? "Partial" : "Waiting";
    ticketQueue.enqueue(request);

    if (givenNow > 0) {
        return Result(true, org->name + " got " + num(givenNow) + " servings; still needs " +
                      num(request.quantity - request.fulfilled) + ". Moved to the back of the queue.");
    }
    if (noRoad) {
        return Result(false, "There is " + request.category + " in the pantry, but no road to " + org->name +
                      ". Request moved to the back of the queue.");
    }
    return Result(false, "No " + request.category + " in the pantry for " + org->name +
                  ". Request moved to the back of the queue.");
}

Result FoodRescueSystem::processAllRequests() {
    int rounds = ticketQueue.size();   // look at each ticket once
    if (rounds == 0) return noTicketsYet();

    int before = finishedRequests.size();
    int deliveredBefore = unitsDelivered;
    for (int i = 0; i < rounds; i++) {
        processNextRequest();
    }
    int completed = finishedRequests.size() - before;
    int servings = unitsDelivered - deliveredBefore;

    return Result(true, "Tickets served: " + num(completed) + " request(s) completed, " +
                  num(servings) + " servings sent out, " + num(ticketQueue.size()) + " still waiting.");
}

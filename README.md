# Smart Food Rescue & Donation Distribution System

The app is called **Second Serving**. It connects restaurants, bakeries and grocery stores that have extra food with shelters, orphanages and food banks that need it. It keeps track of donations and expiry dates, matches requests with food, and plans delivery routes across Islamabad.

The backend is plain C++11 and every data structure is written by hand. The front end is a web page (HTML, CSS and JavaScript) that gets all its data from the C++ server.

---

## How to run

### macOS / Linux

```bash
make
./foodrescue
```

Then open **http://localhost:8080** in your browser. Press `Ctrl + C` in the terminal to stop the server.

If you don't have `make`:

```bash
g++ -std=c++11 -O2 backend/*/*.cpp -o foodrescue
```

### Windows (MinGW g++)

```bash
g++ -std=c++11 -O2 backend/common/main.cpp backend/common/FoodRescueSystem.cpp backend/common/HttpServer.cpp backend/common/Validation.cpp backend/Aayan_Bin_Yaseen/RequestsAndMatching.cpp backend/Asma_Ibrahimi/Partners.cpp backend/Ahmed_Tariq/Pantry.cpp backend/Muhammad_Daniyal/Routes.cpp -o foodrescue.exe -lws2_32
foodrescue.exe
```

To use a different port, pass it as an argument: `./foodrescue 9000`.

Run the program from the project folder so it can find the `frontend/` folder.

---

## Folder layout

The C++ backend is split into one folder per team member. Each folder holds the data structures that member explains and the `FoodRescueSystem` methods that use them. `common/` holds the shared parts that nobody needs to present.

```
project/
├── backend/
│   ├── Aayan_Bin_Yaseen/        Member 1: Linked List, Queue, matching
│   │   ├── LinkedList.h            singly linked list (template)
│   │   ├── Queue.h                 FIFO queue (template)
│   │   └── RequestsAndMatching.cpp addToLog, addRequest, processNextRequest, processAllRequests
│   ├── Asma_Ibrahimi/           Member 2: Hash Table, data models
│   │   ├── HashTable.h             hash table with separate chaining (template)
│   │   ├── Models.h                structs: Donor, Organization, FoodItem, Request, Delivery
│   │   └── Partners.cpp            addDonor, addOrganization, lookupJson
│   ├── Ahmed_Tariq/             Member 3: Min-Heap, Merge Sort
│   │   ├── MinHeap.h               array-based min-heap (template)
│   │   ├── Sorting.h               merge sort with a comparator
│   │   └── Pantry.cpp              sort comparators, addDonation, advanceDay, sortedInventoryJson
│   ├── Muhammad_Daniyal/        Member 4: Graph, Dijkstra
│   │   ├── Graph.h                 weighted graph + Dijkstra's algorithm
│   │   └── Routes.cpp              buildCityMap, recordDelivery, distanceToOrg, routeJson
│   └── common/                  shared, not part of the DSA presentations
│       ├── FoodRescueSystem.h      the main class (holds one of each data structure)
│       ├── FoodRescueSystem.cpp    constructor, sample data, JSON output (stateJson)
│       ├── Validation.h/.cpp      input checks and food rules used by every form
│       ├── Json.h                  helpers to write JSON text
│       ├── HttpServer.h/.cpp       tiny web server (sockets)
│       └── main.cpp                connects web addresses to FoodRescueSystem functions
├── frontend/
│   ├── index.html
│   ├── style.css
│   ├── app.js
│   └── map-data.js              real map of Islamabad (generated from OpenStreetMap)
├── Makefile
└── README.md
```

`FoodRescueSystem` is still one class. C++ lets a class's methods be defined in several `.cpp` files, so each member's file holds only their own methods.

---

## Where each data structure is used

| Data structure / algorithm | File | Used for | Complexity |
|---|---|---|---|
| **Min-Heap** | `MinHeap.h` | The pantry. Food that expires soonest is always at the root, so it is handed out first. Closing a day pops expired food off the top. | insert / extractMin O(log n), peek O(1) |
| **Hash Table** | `HashTable.h` | Donors and organisations, keyed by ID. `h(id) = id mod 7`, with collisions chained in linked lists. | O(1) average lookup |
| **Queue** | `Queue.h` | Two queues, both first come, first served: requests waiting for a ticket, and tickets waiting for delivery. | enqueue / dequeue O(1) |
| **Linked List** | `LinkedList.h` | Hash table buckets, graph adjacency lists, delivery history, closed requests, spoiled food, activity log. | pushFront / pushBack O(1) |
| **Graph** | `Graph.h` | City map: 14 sectors (nodes) and 23 roads (edges, weight = real driving distance in metres), stored as an adjacency list. | O(V + E) space |
| **Dijkstra's Algorithm** | `Graph.h` → `shortestPath()` | Shortest delivery route from a donor to an organisation, and choosing the closest donor when food expires on the same day. It uses our own MinHeap as the priority queue. | O((V + E) log V) |
| **Sorting (Merge Sort)** | `Sorting.h` | Sorting the pantry by expiry, servings, name or category, ranking donors by how much they gave, and putting the closest donor first during matching. | O(n log n), stable |

---

## How matching works (`processNextRequest`)

A request first gets a **ticket** on the Requests page (`issueTicket`), which moves it from the request queue to the ticket queue. Only requests with a ticket can be delivered from the Routes page.

1. Take the request at the **front of the ticket queue**.
2. Use `extractMin()` to take every batch with the **soonest expiry day** off the **heap**.
   - If a batch's category doesn't match, keep it aside in a linked list.
   - For the ones that match, find the distance from each donor to the organisation with **Dijkstra**, then **merge sort** them so the closest donor goes first.
   - Give out as much as needed in that order. Each handover becomes a **delivery**.
   - If more food is still needed, repeat with the next expiry day. Leftovers go back into the heap.
3. Put all skipped items back into the heap.
4. If the request is fully served it goes to the *closed requests* list. If not, it keeps its ticket and goes to the **back of the ticket queue** to wait for more food.

The **Routes** page lists these deliveries and draws the selected one on the city map. It can also deliver the next ticket, or check the shortest route between any two sectors.

## Input checks and food rules (`Validation.cpp`)

The server checks every form before anything reaches a data structure, and names the field that is wrong so the page can show the message under it.

| Input | Rule |
|---|---|
| Names | 3 or more letters, up to 40 characters, no symbols such as `<`. The same donor or organisation can't be registered twice in one sector. |
| Servings | Whole number from 1 to 5000. An organisation can wait for at most 3 servings per person it feeds, counting all its waiting requests. |
| People served | Whole number from 1 to 10000 |
| Type, category, sector | Must be one of the listed choices |

| Donor type | Can donate |
|---|---|
| Restaurant, Caterer | Cooked Meals, Bakery, Dairy |
| Hotel | Cooked Meals, Bakery, Produce, Dairy |
| Bakery | Bakery, Packaged |
| Grocery Store | Bakery, Produce, Dairy, Packaged |

- **Longest shelf life:** Cooked Meals 3 days, Bakery 7, Produce and Dairy 14, Packaged 60.
- **The name must fit the category.** The last food word it knows decides: "chicken pulao" is a pulao, so it is a cooked meal and a grocery store can't donate it. Foods that are not in the word list are accepted as typed.
- **Unsafe food:** names with words such as "rotten", "expired" or "stale" are refused.

## Edge cases

`make test` runs `tests/EdgeCases.cpp`, which checks the unusual situations: empty structures, ties, collisions, places with no road, food running out and wrong input.

- Taking from an empty heap, list or queue throws an exception instead of reading memory that isn't there.
- Roads with a zero or negative distance are refused, because Dijkstra needs positive weights.
- A donor with no road to the organisation is skipped, and its food stays in the pantry.

## The map

The Routes page draws the graph on a real map of Islamabad. Sector positions, main roads, parks, Rawal Lake and the Margalla Hills come from OpenStreetMap. Each edge's weight is the real driving distance between the two sector centres, rounded to 100 m, and routes follow the actual streets. The data is saved in the project, so no internet is needed.

Map data © OpenStreetMap contributors, available under the [Open Database License](https://www.openstreetmap.org/copyright). Distances were calculated with OSRM.

## Simulated days

The **Close the day** button moves the clock forward one day. Any food whose expiry day has passed is at the top of the min-heap, so it is popped off and recorded as spoiled. Try closing a day without serving the queue to watch food go to waste.

---

## API (what the web page calls)

| Method | Address | Does |
|---|---|---|
| GET | `/api/state` | everything the page needs, as JSON |
| GET | `/api/inventory?sort=expiry\|quantity\|name\|category` | the pantry, merge sorted |
| GET | `/api/route?from=2&to=11` | Dijkstra: distance, path, order nodes were settled |
| GET | `/api/lookup?table=donors&id=108` | hash lookup: bucket and number of comparisons |
| POST | `/api/donors` | `name, type, location` |
| POST | `/api/organizations` | `name, type, location, people` |
| POST | `/api/donations` | `donorId, name, category, quantity, expiresIn` |
| POST | `/api/requests` | `orgId, category, quantity` |
| POST | `/api/ticket` | give the front request a ticket |
| POST | `/api/ticket-all` | give every waiting request a ticket |
| POST | `/api/process` | deliver the front ticket |
| POST | `/api/process-all` | deliver every ticket once |
| POST | `/api/next-day` | advance one day, remove expired food |
| POST | `/api/reset` | go back to the sample data |

Data lives in memory, so restarting the server brings back the sample data.

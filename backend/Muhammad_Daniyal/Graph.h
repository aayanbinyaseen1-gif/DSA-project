#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>
#include <climits>
#include <stdexcept>
#include "../Aayan_Bin_Yaseen/LinkedList.h"
#include "../Ahmed_Tariq/MinHeap.h"

// =============================================================
//  Weighted, undirected Graph using an Adjacency List
//  Nodes  = places in the city (sectors)
//  Edges  = roads, weight = distance in metres
//
//  shortestPath() runs Dijkstra's algorithm with our MinHeap.
//  Time: O((V + E) log V)
// =============================================================

struct Edge {
    int to;
    int weight;
};

struct Location {
    std::string name;
    int x, y;   // position on the map drawing (used by the UI only)
};

// What we keep inside the Dijkstra heap: "node, reached at distance dist"
struct DistNode {
    int dist;
    int node;
    bool operator<(const DistNode& other) const { return dist < other.dist; }
};

class Graph {
private:
    std::vector<Location> places;
    std::vector<LinkedList<Edge> > adjacency;   // adjacency[i] = roads leaving place i
    std::vector<int> lastVisitOrder;           // order Dijkstra settled the nodes

public:
    int addLocation(const std::string& name, int x, int y) {
        Location loc;
        loc.name = name;
        loc.x = x;
        loc.y = y;
        places.push_back(loc);
        adjacency.push_back(LinkedList<Edge>());
        return (int)places.size() - 1;
    }

    // Roads go both ways, so we add the edge twice.
    // Dijkstra gives wrong answers with negative weights, so they are refused.
    void addRoad(int a, int b, int metres) {
        if (!isValid(a) || !isValid(b) || a == b) throw std::invalid_argument("a road needs two different places");
        if (metres <= 0) throw std::invalid_argument("a road's distance must be more than 0");
        Edge ab; ab.to = b; ab.weight = metres;
        Edge ba; ba.to = a; ba.weight = metres;
        adjacency[a].pushBack(ab);
        adjacency[b].pushBack(ba);
    }

    int size() const { return (int)places.size(); }
    bool isValid(int id) const { return id >= 0 && id < size(); }
    std::string getName(int id) const { return isValid(id) ? places[id].name : "Unknown"; }
    int getX(int id) const { return places[id].x; }
    int getY(int id) const { return places[id].y; }
    ListNode<Edge>* getRoads(int id) const { return adjacency[id].getHead(); }
    const std::vector<int>& getLastVisitOrder() const { return lastVisitOrder; }

    // Dijkstra's algorithm.
    // Returns the shortest distance from source to target (or -1 if
    // unreachable) and fills `path` with the places along the way.
    int shortestPath(int source, int target, std::vector<int>& path) {
        path.clear();
        lastVisitOrder.clear();
        if (!isValid(source) || !isValid(target)) return -1;

        int n = size();
        const int INF = INT_MAX;

        std::vector<int> dist(n, INF);      // best distance found so far
        std::vector<int> previous(n, -1);   // to rebuild the path at the end
        std::vector<bool> visited(n, false);

        MinHeap<DistNode> pq;
        dist[source] = 0;
        DistNode start; start.dist = 0; start.node = source;
        pq.insert(start);

        while (!pq.isEmpty()) {
            DistNode current = pq.extractMin();
            int u = current.node;

            if (visited[u]) continue;        // an old, longer entry: skip it
            visited[u] = true;
            lastVisitOrder.push_back(u);
            if (u == target) break;          // we can stop early

            // "Relax" every road leaving u
            for (ListNode<Edge>* road = adjacency[u].getHead(); road != nullptr; road = road->next) {
                int v = road->data.to;
                int newDist = dist[u] + road->data.weight;
                if (!visited[v] && newDist < dist[v]) {
                    dist[v] = newDist;
                    previous[v] = u;
                    DistNode next; next.dist = newDist; next.node = v;
                    pq.insert(next);
                }
            }
        }

        if (dist[target] == INF) return -1;

        // Walk backwards from target to source, then reverse.
        for (int at = target; at != -1; at = previous[at]) {
            path.push_back(at);
        }
        for (int i = 0, j = (int)path.size() - 1; i < j; i++, j--) {
            int temp = path[i];
            path[i] = path[j];
            path[j] = temp;
        }
        return dist[target];
    }
};

#endif

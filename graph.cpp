// COSC 303 - Hotel graph, closure, and BFS function implementations.
#include "graph.h"
#include <iostream>
#include <queue>
#include <algorithm>

using namespace std;

// Put endpoint names in alphabetical order so both directions share one closure marker.
pair<string, string> HotelGraph::connectionKey(string first, string second) const {
    if (second < first) swap(first, second);
    return make_pair(first, second);
}

// Check whether this vertex exists without changing the graph.
bool HotelGraph::hasLocation(const string &name) const {
    return locations.count(name) > 0;
}

// Return a read-only reference so the window can draw the graph without copying it.
const map<string, vector<string>> &HotelGraph::getLocations() const {
    return locations;
}

// Add a vertex with no neighbors. Ignore empty names and duplicates.
void HotelGraph::addLocation(string name) {
    if (name.empty() || hasLocation(name)) return;
    locations[name] = vector<string>();
}

// Search one location's neighbor list for the other location.
bool HotelGraph::hasConnection(const string &first, const string &second) const {
    if (!hasLocation(first) || !hasLocation(second)) return false;
    const vector<string> &neighbors = locations.at(first);
    // find() returns end() when the second name is not in this vector.
    return find(neighbors.begin(), neighbors.end(), second) != neighbors.end();
}

// Add an undirected edge by storing each endpoint in the other's neighbor list.
void HotelGraph::addConnection(string first, string second) {
    if (!hasLocation(first) || !hasLocation(second) || first == second ||
        hasConnection(first, second)) return;
    // Add both directions because an employee can travel either way.
    locations[first].push_back(second);
    locations[second].push_back(first);
}

// An edge must exist and have no closure marker before a worker can enter it.
bool HotelGraph::isConnectionOpen(const string &first, const string &second) const {
    return hasConnection(first, second) &&
           closedConnections.count(connectionKey(first, second)) == 0;
}

// Reopening removes the closure marker; closing inserts it. The graph edges stay stored.
bool HotelGraph::setConnectionOpen(string first, string second, bool open) {
    if (!hasConnection(first, second)) return false;
    pair<string, string> key = connectionKey(first, second);
    if (open) closedConnections.erase(key);
    else closedConnections.insert(key);
    return true;
}

// BFS checks locations one connection away, then two away, and so on.
// With equal-cost connections, the first discovery gives a shortest route by edge count.
// Return location names in travel order, or an empty vector if no route exists.
// A start equal to the destination gives one location and zero edges.
// Our string maps and sets add lookup costs; see README.md for the full bound.
vector<string> HotelGraph::shortestPath(string start, string destination) const {
    vector<string> path;
    if (!hasLocation(start) || !hasLocation(destination)) return path;

    // The regular FIFO queue makes BFS visit earlier discoveries first.
    queue<string> pending;
    // Remember discoveries so cycles do not send us around the hotel forever.
    set<string> visited;
    // parent[room] records where we came from when we first found that room.
    // These links let us rebuild the route after the search finishes.
    map<string, string> parent;
    pending.push(start);
    visited.insert(start);

    while (!pending.empty()) {
        string current = pending.front();
        pending.pop();
        // The destination has been reached using a shortest number of edges.
        if (current == destination) break;

        for (const string &neighbor : locations.at(current)) {
            // A neighbor is already a real edge, so only check its closure marker.
            // Skip closed edges and locations that were already discovered.
            if (closedConnections.count(connectionKey(current, neighbor)) == 0 &&
                visited.count(neighbor) == 0) {
                // Mark it now, before enqueueing, so two paths cannot queue it twice.
                visited.insert(neighbor);
                parent[neighbor] = current;
                pending.push(neighbor);
            }
        }
    }

    // No discovery means the destination is disconnected from this start.
    if (visited.count(destination) == 0) return path;
    // Walk backward from the destination through its parent links.
    string current = destination;
    while (current != start) {
        path.push_back(current);
        current = parent.at(current);
    }
    path.push_back(start);
    // The backward walk built destination-to-start; reverse it for display.
    reverse(path.begin(), path.end());
    return path;
}

// Optional terminal view for inspecting the adjacency list and current closures.
void HotelGraph::showLocations() const {
    for (const auto &location : locations) {
        cout << location.first << ":";
        for (const string &neighbor : location.second) {
            cout << " [" << neighbor;
            if (!isConnectionOpen(location.first, neighbor)) cout << " (closed)";
            cout << "]";
        }
        if (location.second.empty()) cout << " No connections";
        cout << endl;
    }
}

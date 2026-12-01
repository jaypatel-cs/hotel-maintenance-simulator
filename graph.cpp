// Manage the hotel layout, closures, and BFS routes.
#include "graph.h"
#include <iostream>
#include <queue>
#include <algorithm>

using namespace std;

// Sort the two names so either direction uses the same connection key.
pair<string, string> HotelGraph::connectionKey(string first, string second) const {
    if (second < first) swap(first, second);
    return make_pair(first, second);
}

// Check whether the location exists.
bool HotelGraph::hasLocation(const string &name) const {
    return locations.count(name) > 0;
}

// Let the window read the graph without copying or changing it.
const map<string, vector<string>> &HotelGraph::getLocations() const {
    return locations;
}

// Add a location with no connections; skip empty or duplicate names.
void HotelGraph::addLocation(string name) {
    if (name.empty() || hasLocation(name)) return;
    locations[name] = vector<string>();
}

// Check whether the second location is in the first location's neighbor list.
bool HotelGraph::hasConnection(const string &first, const string &second) const {
    if (!hasLocation(first) || !hasLocation(second)) return false;
    const vector<string> &neighbors = locations.at(first);
    // If find reaches end(), that neighbor was not found.
    return find(neighbors.begin(), neighbors.end(), second) != neighbors.end();
}

// Connect two valid locations, unless already connected.
void HotelGraph::addConnection(string first, string second) {
    if (!hasLocation(first) || !hasLocation(second) || first == second ||
        hasConnection(first, second)) return;
    // Store both directions so workers can travel either way.
    locations[first].push_back(second);
    locations[second].push_back(first);
}

// A connection is open only if it exists and is not marked closed.
bool HotelGraph::isConnectionOpen(const string &first, const string &second) const {
    return hasConnection(first, second) &&
           closedConnections.count(connectionKey(first, second)) == 0;
}

// Add or remove the closure marker without deleting the connection.
bool HotelGraph::setConnectionOpen(string first, string second, bool open) {
    if (!hasConnection(first, second)) return false;
    pair<string, string> key = connectionKey(first, second);
    if (open) closedConnections.erase(key);
    else closedConnections.insert(key);
    return true;
}

// Use BFS to find the fewest connections. Return an empty list if unreachable.
// Map and set lookups add costs beyond the basic BFS steps; see README.md.
vector<string> HotelGraph::shortestPath(string start, string destination) const {
    vector<string> path;
    if (!hasLocation(start) || !hasLocation(destination)) return path;

    // Visit locations in the order they are discovered.
    queue<string> pending;
    // Remember visited locations so we do not search them twice.
    set<string> visited;
    // Remember where each location was reached from to rebuild the route.
    map<string, string> parent;
    pending.push(start);
    visited.insert(start);

    while (!pending.empty()) {
        string current = pending.front();
        pending.pop();
        // Stop once BFS reaches the destination.
        if (current == destination) break;

        for (const string &neighbor : locations.at(current)) {
            // Skip closed connections and locations already found.
            if (closedConnections.count(connectionKey(current, neighbor)) == 0 &&
                visited.count(neighbor) == 0) {
                // Mark the neighbor before adding it so it cannot be queued twice.
                visited.insert(neighbor);
                parent[neighbor] = current;
                pending.push(neighbor);
            }
        }
    }

    // Return an empty route if the destination was never reached.
    if (visited.count(destination) == 0) return path;
    // Follow parent links backward from the destination to the start.
    string current = destination;
    while (current != start) {
        path.push_back(current);
        current = parent.at(current);
    }
    path.push_back(start);
    // Reverse the list so it runs from start to destination.
    reverse(path.begin(), path.end());
    return path;
}

// Print the hotel connections and mark closed ones (terminal version).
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

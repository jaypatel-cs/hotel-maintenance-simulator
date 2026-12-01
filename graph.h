// Declare hotel locations, connections, and routing functions.
#ifndef GRAPH_H
#define GRAPH_H

#include <map>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include <algorithm>

using namespace std;

// Declare graph functions; their code is in graph.cpp.
class HotelGraph {
private:
    // Store each location and its directly connected neighbors.
    map<string, vector<string>> locations;

    // Remember closed connections so BFS can skip them.
    set<pair<string, string>> closedConnections;

    // Use one key for both directions of a connection.
    pair<string, string> connectionKey(string first, string second) const;

public:
    // Let other classes read locations without changing or copying the graph.
    bool hasLocation(const string &name) const;
    const map<string, vector<string>> &getLocations() const;
    bool hasConnection(const string &first, const string &second) const;

    // Add locations and two-way connections.
    void addLocation(string name);
    void addConnection(string first, string second);

    // Check whether a connection exists, is open, or should be opened or closed.
    bool isConnectionOpen(const string &first, const string &second) const;
    bool setConnectionOpen(string first, string second, bool open);

    // Return the BFS route with the fewest connections, or an empty list if blocked.
    vector<string> shortestPath(string start, string destination) const;

    // Print locations and connections for the terminal version.
    void showLocations() const;
};

#endif

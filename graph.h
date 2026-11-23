// COSC 303 - Hotel graph data and function declarations.
#ifndef GRAPH_H
#define GRAPH_H

#include <map>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include <algorithm>

using namespace std;

// This header describes the class. Function implementations are in graph.cpp.
class HotelGraph {
private:
    // Adjacency list: each location name maps to its direct neighbors.
    map<string, vector<string>> locations;

    // Closed edges remain in the graph. This set records which ones BFS should skip.
    set<pair<string, string>> closedConnections;

    // Treat A-to-B and B-to-A as the same undirected edge.
    pair<string, string> connectionKey(string first, string second) const;

public:
    // Read the graph without changing it. const references avoid unnecessary copies.
    bool hasLocation(const string &name) const;
    const map<string, vector<string>> &getLocations() const;
    bool hasConnection(const string &first, const string &second) const;

    // Create vertices and undirected connections between existing vertices.
    void addLocation(string name);
    void addConnection(string first, string second);

    // Check, close, or reopen a connection in both directions.
    bool isConnectionOpen(const string &first, const string &second) const;
    bool setConnectionOpen(string first, string second, bool open);

    // Find the fewest-edge route using BFS. An empty result means no route exists.
    vector<string> shortestPath(string start, string destination) const;

    // Original terminal helper for inspecting locations and their connections.
    void showLocations() const;
};

#endif

// COSC 303 - Maintenance request data and class declarations.
#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include <queue>
#include <string>
#include <vector>

using namespace std;

// One repair request. The ID also records submission order.
class Request {
public:
    int id;
    string location;
    string problem;
    int urgency;                   // 1 = high, 2 = medium, 3 = low.
    double remainingRepair = 8.0;   // Preserved if a worker is interrupted.
};

// Tell priority_queue which request should come after another request.
class CompareRequests {
public:
    bool operator()(const Request &a, const Request &b) const;
};

// This header declares the class. The function bodies are in maintenance.cpp.
class Maintenance {
private:
    // The vector stores the heap; CompareRequests supplies our ordering rule.
    priority_queue<Request, vector<Request>, CompareRequests> requests;
    int nextId;

public:
    Maintenance();

    // Return whether a new request was accepted.
    bool addRequest(string location, string problem, int urgency);

    // Read requests without changing the real queue.
    bool getNextRequest(Request &request) const;
    vector<Request> getPendingRequests() const;

    // Transfer requests between the waiting queue and workers.
    bool takeRequest(int id, Request &result);
    void returnRequest(const Request &request);

    // Clear everything for a new session.
    void clear();

    // Original terminal helpers, kept separate from the graphical interface.
    void showNext() const;
    void completeNext();
};

#endif

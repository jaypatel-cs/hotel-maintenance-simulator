// Manage waiting maintenance requests.
#include "maintenance.h"
#include <iostream>

using namespace std;

// Put smaller urgency numbers first; use earlier IDs to break ties.
bool CompareRequests::operator()(const Request &a, const Request &b) const {
    // True means a should come after b.
    if (a.urgency == b.urgency) {
        return a.id > b.id;
    }

    // Smaller urgency numbers have higher priority.
    return a.urgency > b.urgency;
}

// Start request IDs at 1.
Maintenance::Maintenance() {
    nextId = 1;
}

// Check the input, assign an ID, and add the request to the queue.
bool Maintenance::addRequest(string location, string problem, int urgency) {
    // Reject blank fields and urgency outside 1-3. The window checks location names.
    if (location.find_first_not_of(" \t\r\n") == string::npos ||
        problem.find_first_not_of(" \t\r\n") == string::npos || urgency < 1 || urgency > 3) {
        return false;
    }

    Request request;
    request.id = nextId;
    request.location = location;
    request.problem = problem;
    request.urgency = urgency;

    // Add the request using our priority rule.
    requests.push(request);
    nextId++;

    return true;
}

// Copy the next request into request; return false if the queue is empty.
bool Maintenance::getNextRequest(Request &request) const {
    if (requests.empty()) {
        return false;
    }

    // Read the top request without removing it.
    request = requests.top();
    return true;
}

// Return requests in priority order by emptying a copy of the queue.
vector<Request> Maintenance::getPendingRequests() const {
    priority_queue<Request, vector<Request>, CompareRequests> copy = requests;
    vector<Request> pending;

    while (!copy.empty()) {
        pending.push_back(copy.top());
        copy.pop();
    }

    return pending;
}

// Remove the requested ID, save it in result, and put the other requests back.
bool Maintenance::takeRequest(int id, Request &result) {
    vector<Request> keep;
    bool found = false;
    while (!requests.empty()) {
        Request current = requests.top();
        requests.pop();
        if (current.id == id) {
            result = current;
            found = true;
        } else {
            keep.push_back(current);
        }
    }
    for (const Request &request : keep) requests.push(request);
    return found;
}

// Put interrupted work back without changing its ID or repair progress.
void Maintenance::returnRequest(const Request &request) {
    requests.push(request);
}

// Empty the queue and restart IDs at 1.
void Maintenance::clear() {
    while (!requests.empty()) requests.pop();
    nextId = 1;
}

// Print the next request without removing it (terminal version).
void Maintenance::showNext() const {
    if (requests.empty()) {
        cout << "No pending requests." << endl;
        return;
    }

    Request request = requests.top();

    cout << "Request #" << request.id << endl;
    cout << "Location: " << request.location << endl;
    cout << "Problem: " << request.problem << endl;
    cout << "Urgency: " << request.urgency << endl;
}

// Remove the top request (terminal version). The simulation completes worker jobs separately.
void Maintenance::completeNext() {
    if (requests.empty()) {
        cout << "No pending requests." << endl;
        return;
    }

    // Remove the top request and restore the queue order.
    requests.pop();
}

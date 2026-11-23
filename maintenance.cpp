// COSC 303 - Maintenance queue function implementations.
// Include the header so these definitions match the declarations used by other files.
#include "maintenance.h"
#include <iostream>

using namespace std;

// Lower urgency numbers come first. Earlier IDs break ties.
bool CompareRequests::operator()(const Request &a, const Request &b) const {
    // If urgency ties, the smaller ID belongs to the earlier submission.
    if (a.urgency == b.urgency) {
        return a.id > b.id;
    }

    // A smaller urgency number represents a more urgent problem.
    return a.urgency > b.urgency;
}

// IDs begin at 1 and increase only when a new request is accepted.
Maintenance::Maintenance() {
    nextId = 1;
}

// Validate the fields, create a request, and let the heap place it in priority order.
bool Maintenance::addRequest(string location, string problem, int urgency) {
    // find_first_not_of looks for a character that is not whitespace.
    // npos means none was found, so the field is blank even if it contains spaces.
    // The window separately checks whether this location exists in the hotel graph.
    if (location.find_first_not_of(" \t\r\n") == string::npos ||
        problem.find_first_not_of(" \t\r\n") == string::npos || urgency < 1 || urgency > 3) {
        return false;
    }

    Request request;
    request.id = nextId;
    request.location = location;
    request.problem = problem;
    request.urgency = urgency;

    // The heap puts this request in the right place using CompareRequests.
    requests.push(request);
    nextId++;

    return true;
}

// Read the next request without removing it. Return false if the queue is empty.
bool Maintenance::getNextRequest(Request &request) const {
    if (requests.empty()) {
        return false;
    }

    // top() reads the highest-priority item; it does not remove it.
    request = requests.top();
    return true;
}

// Pop a copy to get display order while keeping all real requests in the queue.
vector<Request> Maintenance::getPendingRequests() const {
    priority_queue<Request, vector<Request>, CompareRequests> copy = requests;
    vector<Request> pending;

    while (!copy.empty()) {
        pending.push_back(copy.top());
        copy.pop();
    }

    return pending;
}

// Remove a particular ID. Keep all other requests and rebuild their heap.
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

// Resume paused work with its original ID and remaining repair time.
void Maintenance::returnRequest(const Request &request) {
    requests.push(request);
}

// Reset the queue and ID counter when the user starts a new simulation session.
void Maintenance::clear() {
    while (!requests.empty()) requests.pop();
    nextId = 1;
}

// Original terminal helper for printing a request without changing the queue.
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

// Original queue helper. The worker simulation tracks its own assigned-job completions.
void Maintenance::completeNext() {
    if (requests.empty()) {
        cout << "No pending requests." << endl;
        return;
    }

    // pop() removes the current top and restores the heap ordering.
    requests.pop();
}

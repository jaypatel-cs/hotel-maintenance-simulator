// Assign requests and update workers as simulated time passes.
#include "simulation.h"
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace std;

// Add a message with its time; keep the latest 100 messages.
void Simulation::log(const string &text) {
    ostringstream line;
    line << "[" << static_cast<int>(elapsed) << "s] " << text;
    events.push_back(line.str());
    // Remove the oldest message if the log is full.
    if (events.size() > 100) events.erase(events.begin());
}

// Convert worker index 0 or 1 into the label Worker 1 or Worker 2.
string Simulation::workerName(int index) const {
    return "Worker " + to_string(index + 1);
}

// Plan from the next location if the worker is already crossing a connection.
string Simulation::routingStart(const Worker &worker) const {
    return worker.nextLocation.empty() ? worker.location : worker.nextLocation;
}

// Use BFS to check whether this worker can reach the request.
bool Simulation::canReach(const Worker &worker, const Request &request) const {
    return !hotel.shortestPath(routingStart(worker), request.location).empty();
}

// Give a request to a worker and record the assignment.
void Simulation::assign(int index, const Request &request) {
    Worker &worker = workers[index];
    worker.busy = true;
    worker.request = request;
    log(workerName(index) + " assigned request #" + to_string(request.id) +
        " at " + request.location + ".");
}

// Move one worker, repair its job, or send it back to the office.
void Simulation::stepWorker(int index, double seconds) {
    Worker &worker = workers[index];
    if (!worker.nextLocation.empty()) {
        worker.travelProgress += seconds / travelSeconds;
        if (worker.travelProgress >= 1.0 - 0.000001) {
            worker.location = worker.nextLocation;
            worker.nextLocation.clear();
            worker.travelProgress = 0.0;
        }
        return;
    }
    if (!worker.busy) {
        // Return to the office when no job is assigned. New work can interrupt the trip.
        if (worker.location == "Maintenance Office") return;
        vector<string> path = hotel.shortestPath(worker.location, "Maintenance Office");
        if (path.size() >= 2) {
            worker.nextLocation = path[1];
            worker.travelProgress = min(1.0, seconds / travelSeconds);
        }
        // Wait if the office is unreachable; try again on the next update.
        return;
    }

    if (worker.location == worker.request.location) {
        // Reduce repair time. Interrupted jobs keep their remaining repair time.
        worker.request.remainingRepair = max(0.0, worker.request.remainingRepair - seconds);
        if (worker.request.remainingRepair <= 0.000001) {
            log(workerName(index) + " completed request #" + to_string(worker.request.id) + ".");
            completed++;
            worker.busy = false;
        }
        return;
    }

    // Find the next step again so workers respond to closures.
    vector<string> path = hotel.shortestPath(worker.location, worker.request.location);
    if (path.size() >= 2) {
        worker.nextLocation = path[1];
        worker.travelProgress = min(1.0, seconds / travelSeconds);
    }
}

// Share the window's graph and queue and create two workers.
Simulation::Simulation(HotelGraph &graph, Maintenance &queue) : hotel(graph), maintenance(queue) {
    workers.resize(2);
}

// Return worker data without copying or changing it.
const vector<Worker> &Simulation::getWorkers() const { return workers; }

// Return the activity log without copying or changing it.
const vector<string> &Simulation::getEvents() const { return events; }

// Return the number of finished repairs; canceled jobs do not count.
int Simulation::getCompleted() const { return completed; }

// Return the number of interruptions for more urgent work.
int Simulation::getInterruptions() const { return interruptions; }

// Return how much simulated time has passed.
double Simulation::getElapsed() const { return elapsed; }

// Assign waiting requests in priority order; use free workers before interrupting jobs.
void Simulation::schedule() {
    // Put blocked jobs back in the queue so another worker may handle them.
    for (int i = 0; i < static_cast<int>(workers.size()); i++) {
        Worker &worker = workers[i];
        if (worker.busy && worker.nextLocation.empty() && !canReach(worker, worker.request)) {
            maintenance.returnRequest(worker.request);
            worker.busy = false;
            log(workerName(i) + " returned unreachable request #" +
                to_string(worker.request.id) + " to the queue.");
        }
    }

    vector<Request> pending = maintenance.getPendingRequests();
    for (const Request &candidate : pending) {
        int selected = -1;
        // Try a free worker who can reach the request first.
        for (int i = 0; i < static_cast<int>(workers.size()); i++) {
            if (!workers[i].busy && canReach(workers[i], candidate)) {
                selected = i;
                break;
            }
        }
        if (selected == -1) {
            for (int i = 0; i < static_cast<int>(workers.size()); i++) {
                const Worker &worker = workers[i];
                // Interrupt only for a strictly more urgent request.
                if (!worker.busy || candidate.urgency >= worker.request.urgency ||
                    !canReach(worker, candidate)) continue;
                // Choose the least urgent active job; break ties using the later ID.
                if (selected == -1 || worker.request.urgency > workers[selected].request.urgency ||
                    (worker.request.urgency == workers[selected].request.urgency &&
                     worker.request.id > workers[selected].request.id)) {
                    selected = i;
                }
            }
        }
        if (selected == -1) continue; // Keep waiting if no worker can take it.
        Request assigned;
        if (!maintenance.takeRequest(candidate.id, assigned)) continue;
        Worker &worker = workers[selected];
        if (worker.busy) {
            maintenance.returnRequest(worker.request);
            log(workerName(selected) + " paused request #" + to_string(worker.request.id) +
                " for more urgent request #" + to_string(candidate.id) + ".");
            interruptions++;
        }
        assign(selected, assigned);
    }
}

// Advance in small steps so all speed settings use the same movement rules.
// One timer updates both workers; they do not run on separate threads.
void Simulation::advance(double seconds) {
    if (seconds <= 0 || !isfinite(seconds)) return;
    while (seconds > 0.000001) {
        double step = min(seconds, 0.05);
        schedule();
        elapsed += step;
        for (int i = 0; i < static_cast<int>(workers.size()); i++) stepWorker(i, step);
        schedule();
        seconds -= step;
    }
}

// Return the worker status shown in the interface.
string Simulation::status(int index) const {
    const Worker &worker = workers.at(index);
    if (!worker.busy) {
        if (!worker.nextLocation.empty()) return "Returning to office";
        if (worker.location == "Maintenance Office") return "Available";
        if (hotel.shortestPath(worker.location, "Maintenance Office").empty()) {
            return "Return route blocked";
        }
        return "Returning to office";
    }
    if (!worker.nextLocation.empty()) return "Traveling";
    return worker.location == worker.request.location ? "Repairing" : "Traveling";
}

// Return the worker's job or office route, including any crossing already started.
vector<string> Simulation::displayRoute(int index) const {
    const Worker &worker = workers.at(index);
    vector<string> path;
    if (!worker.busy && worker.nextLocation.empty() &&
        worker.location == "Maintenance Office") return path;

    string destination = worker.busy ? worker.request.location : "Maintenance Office";
    if (!worker.nextLocation.empty()) path.push_back(worker.location);
    vector<string> rest = hotel.shortestPath(routingStart(worker), destination);
    if (rest.empty() && !worker.nextLocation.empty()) rest.push_back(worker.nextLocation);
    path.insert(path.end(), rest.begin(), rest.end());
    return path;
}

// Cancel a waiting or active request without counting it as completed.
bool Simulation::cancelRequest(int id) {
    for (int i = 0; i < static_cast<int>(workers.size()); i++) {
        Worker &worker = workers[i];
        if (worker.busy && worker.request.id == id) {
            worker.busy = false;
            // Finish any crossing already started; new work can be assigned from its far end.
            log(workerName(i) + " canceled request #" + to_string(id) + ".");
            schedule();
            return true;
        }
    }

    Request removed;
    if (maintenance.takeRequest(id, removed)) {
        log("Canceled waiting request #" + to_string(id) + ".");
        schedule();
        return true;
    }
    return false; // No waiting or active request has this ID.
}

// Clear requests, counts, and history; put both workers back at the office.
void Simulation::reset() {
    maintenance.clear();
    workers.assign(2, Worker());
    events.clear();
    completed = 0;
    interruptions = 0;
    elapsed = 0;
    log("Simulation reset. Both workers are available.");
}

// COSC 303 - Worker simulation function implementations.
#include "simulation.h"
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace std;

// Add a timestamped message and keep only the latest 100 events.
void Simulation::log(const string &text) {
    ostringstream line;
    line << "[" << static_cast<int>(elapsed) << "s] " << text;
    events.push_back(line.str());
    // Keep the activity log from growing forever during long sessions.
    if (events.size() > 100) events.erase(events.begin());
}

// Array indices start at zero, but worker names shown to the user start at one.
string Simulation::workerName(int index) const {
    return "Worker " + to_string(index + 1);
}

// A worker already crossing an edge must finish it before choosing a new route.
string Simulation::routingStart(const Worker &worker) const {
    return worker.nextLocation.empty() ? worker.location : worker.nextLocation;
}

// An empty BFS result means this worker cannot currently reach the request.
bool Simulation::canReach(const Worker &worker, const Request &request) const {
    return !hotel.shortestPath(routingStart(worker), request.location).empty();
}

// Give an already-removed waiting request to its worker and record the assignment.
void Simulation::assign(int index, const Request &request) {
    Worker &worker = workers[index];
    worker.busy = true;
    worker.request = request;
    log(workerName(index) + " assigned request #" + to_string(request.id) +
        " at " + request.location + ".");
}

// Advance one worker: finish a crossing, return to the office, repair, or start traveling.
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
        // With no assigned job, head back to the office using the open connections.
        // The scheduler can still assign new work before the next movement step.
        if (worker.location == "Maintenance Office") return;
        vector<string> path = hotel.shortestPath(worker.location, "Maintenance Office");
        if (path.size() >= 2) {
            worker.nextLocation = path[1];
            worker.travelProgress = min(1.0, seconds / travelSeconds);
        }
        // If closures block the office, wait here and try again on the next tick.
        return;
    }

    if (worker.location == worker.request.location) {
        // Only repair time is saved. Traveling to resumed work still takes time.
        worker.request.remainingRepair = max(0.0, worker.request.remainingRepair - seconds);
        if (worker.request.remainingRepair <= 0.000001) {
            log(workerName(index) + " completed request #" + to_string(worker.request.id) + ".");
            completed++;
            worker.busy = false;
        }
        return;
    }

    // Recompute at each location so later closures affect the next edge taken.
    vector<string> path = hotel.shortestPath(worker.location, worker.request.location);
    if (path.size() >= 2) {
        worker.nextLocation = path[1];
        worker.travelProgress = min(1.0, seconds / travelSeconds);
    }
}

// Keep references to the same graph and waiting queue that the window uses.
Simulation::Simulation(HotelGraph &graph, Maintenance &queue) : hotel(graph), maintenance(queue) {
    workers.resize(2);
}

// Let the window read worker positions without copying or changing them.
const vector<Worker> &Simulation::getWorkers() const { return workers; }

// Give the window a read-only view of the activity log.
const vector<string> &Simulation::getEvents() const { return events; }

// Count only completed repairs, not canceled requests or trips to the office.
int Simulation::getCompleted() const { return completed; }

// Report how many assignments were paused for more urgent work.
int Simulation::getInterruptions() const { return interruptions; }

// Return simulated time rather than the computer's wall-clock time.
double Simulation::getElapsed() const { return elapsed; }

// Consider waiting requests by urgency and ID, using available workers before interruptions.
void Simulation::schedule() {
    // If closures strand assigned work at a vertex, return it to the waiting queue.
    // A worker on the other side of the closure may still be able to handle it.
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
        // Always try an available, reachable worker BEFORE interrupting anybody.
        for (int i = 0; i < static_cast<int>(workers.size()); i++) {
            if (!workers[i].busy && canReach(workers[i], candidate)) {
                selected = i;
                break;
            }
        }
        if (selected == -1) {
            for (int i = 0; i < static_cast<int>(workers.size()); i++) {
                const Worker &worker = workers[i];
                // Equal-priority work never interrupts an existing assignment.
                if (!worker.busy || candidate.urgency >= worker.request.urgency ||
                    !canReach(worker, candidate)) continue;
                // Larger urgency is less important. Among ties, interrupt the later ID.
                if (selected == -1 || worker.request.urgency > workers[selected].request.urgency ||
                    (worker.request.urgency == workers[selected].request.urgency &&
                     worker.request.id > workers[selected].request.id)) {
                    selected = i;
                }
            }
        }
        if (selected == -1) continue; // Leave an unassignable request pending.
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

// Break time into small steps so movement and repairs behave consistently at each speed.
// The window calls this from its timer; workers do not use separate threads.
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

// Choose a readable status for the worker panel, including blocked return trips.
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

// Show the job route or return route, including any connection already being crossed.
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

// Remove waiting or assigned work without counting it as a completed repair.
bool Simulation::cancelRequest(int id) {
    for (int i = 0; i < static_cast<int>(workers.size()); i++) {
        Worker &worker = workers[i];
        if (worker.busy && worker.request.id == id) {
            worker.busy = false;
            // Keep an edge already entered, so the worker does not teleport.
            // schedule() can give this worker another job from that edge's far end.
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
    return false; // The ID is invalid, already canceled, or already completed.
}

// Discard session data and put both workers back at Maintenance Office.
void Simulation::reset() {
    maintenance.clear();
    workers.assign(2, Worker());
    events.clear();
    completed = 0;
    interruptions = 0;
    elapsed = 0;
    log("Simulation reset. Both workers are available.");
}

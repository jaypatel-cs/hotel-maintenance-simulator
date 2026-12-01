// Declare workers and simulation functions.
#ifndef SIMULATION_H
#define SIMULATION_H

#include "graph.h"
#include "maintenance.h"
#include <string>
#include <vector>

using namespace std;

// Store each worker's location, job, and travel progress.
class Worker {
public:
    string location = "Maintenance Office"; // Last location reached.
    bool busy = false;                      // True when assigned a job.
    Request request;
    string nextLocation;                    // Destination of the current crossing.
    double travelProgress = 0.0;            // 0 = start, 1 = arrived.
};

// Declare simulation functions; their code is in simulation.cpp.
class Simulation {
private:
    // Use the same graph and queue as the window.
    HotelGraph &hotel;
    Maintenance &maintenance;
    vector<Worker> workers;
    vector<string> events;
    int completed = 0;
    int interruptions = 0;
    double elapsed = 0.0;
    const double travelSeconds = 1.8;

    // Internal helpers for routing, assigning, moving, and logging.
    void log(const string &text);
    string workerName(int index) const;
    string routingStart(const Worker &worker) const;
    bool canReach(const Worker &worker, const Request &request) const;
    void assign(int index, const Request &request);
    void stepWorker(int index, double seconds);

public:
    Simulation(HotelGraph &graph, Maintenance &queue);

    // Let the window read the simulation state.
    const vector<Worker> &getWorkers() const;
    const vector<string> &getEvents() const;
    int getCompleted() const;
    int getInterruptions() const;
    double getElapsed() const;
    string status(int index) const;
    vector<string> displayRoute(int index) const;

    // Assign jobs, move time forward, cancel work, and reset.
    void schedule();
    void advance(double seconds);
    bool cancelRequest(int id);
    void reset();
};

#endif

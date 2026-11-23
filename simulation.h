// COSC 303 - Worker data and simulation function declarations.
#ifndef SIMULATION_H
#define SIMULATION_H

#include "graph.h"
#include "maintenance.h"
#include <string>
#include <vector>

using namespace std;

// Worker only stores data, so it does not need a separate implementation file.
class Worker {
public:
    string location = "Maintenance Office"; // Last location actually reached.
    bool busy = false;                      // Whether a repair request is assigned.
    Request request;
    string nextLocation;                    // Nonempty while crossing a connection.
    double travelProgress = 0.0;            // Fraction of the current crossing completed.
};

// This header declares the simulation. Function bodies are in simulation.cpp.
class Simulation {
private:
    // References share the graph and queue with the window instead of copying them.
    HotelGraph &hotel;
    Maintenance &maintenance;
    vector<Worker> workers;
    vector<string> events;
    int completed = 0;
    int interruptions = 0;
    double elapsed = 0.0;
    const double travelSeconds = 1.8;

    // Helpers used by the simulation, not called directly by interface controls.
    void log(const string &text);
    string workerName(int index) const;
    string routingStart(const Worker &worker) const;
    bool canReach(const Worker &worker, const Request &request) const;
    void assign(int index, const Request &request);
    void stepWorker(int index, double seconds);

public:
    Simulation(HotelGraph &graph, Maintenance &queue);

    // Read-only information used to update the window.
    const vector<Worker> &getWorkers() const;
    const vector<string> &getEvents() const;
    int getCompleted() const;
    int getInterruptions() const;
    double getElapsed() const;
    string status(int index) const;
    vector<string> displayRoute(int index) const;

    // Assign work, advance time, remove a request, or start a new session.
    void schedule();
    void advance(double seconds);
    bool cancelRequest(int id);
    void reset();
};

#endif

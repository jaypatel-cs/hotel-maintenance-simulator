Hotel Management Simulator
Jay Patel and Ohm Patel
COSC 303/308

Our project simulates two maintenance workers handling requests around a hotel.
Workers travel to each request, complete the repair, and return to Maintenance
Office when no reachable work is waiting. Worker 1 is red and Worker 2 is blue.
Their paths are shown in the same colors.

Files
Keep these files in the same folder:
- main.cpp: starts the app.
- mainwindow.h and mainwindow.cpp: the window, buttons, map, and animation.
- maintenance.h and maintenance.cpp: requests and the priority queue.
- graph.h and graph.cpp: hotel connections, BFS, and closing or reopening connections.
- simulation.h and simulation.cpp: worker assignments, travel, repairs, and interruptions.
- CMakeLists.txt: instructions for compiling the app with Qt.
- README.md: instructions for running and using the program.

How to run
The app needs a C++17 compiler, CMake, and Qt Widgets. Qt provides the graphical
interface. No database or special equipment is needed.

On a Mac with Homebrew installed, open a terminal in the project folder and run:

brew install qt cmake

cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)" -DCMAKE_BUILD_TYPE=Release

cmake --build build

open build/HotelSimulator.app

If the app does not open, run this to see any error messages:
./build/HotelSimulator.app/Contents/MacOS/HotelSimulator

On a Linux computer with Qt development packages and CMake installed:

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

cmake --build build

./build/HotelSimulator

The app needs a desktop display. A terminal-only SSH connection will not show
the window. After changing the code, close the app and run the build command again.
How to use it
1. Choose a location from the dropdown or click it on the map.
2. Enter the problem and select urgency: 1 is high, 2 is medium, and 3 is low.
3. Click Add request. Each request gets an ID. Workers receive jobs automatically.
4. Add two random requests chooses from all hotel locations. Problems match
   the location, and urgency depends on the problem. Locations and problems can repeat.
5. The crew panels show assigned jobs, routes, and repair time left. The table
   shows requests still waiting. The activity log shows assignments and completions.
6. To remove a request, enter its ID under Remove request ID and click
   Remove request. This works for waiting and assigned jobs. Removed requests
   do not count as completed, and their IDs are not reused during that session.
7. Use Pause/Resume and the speed dropdown to control the simulation.
   Step 0.5s moves it forward half a simulated second while paused. Adding
   requests while paused can change assignments, but workers do not move or repair.
8. To block a route, select a connection and click Close connection.
   It becomes a dashed gray line. Use Reopen connection to restore it.
9. Reset simulation clears requests, counts, repair progress, and closures.
   Both workers return to the office and the simulation resumes.

At 1x speed, travel takes about 1.8 seconds per connection and each new repair
starts with 8 seconds of work. A worker already crossing a connection finishes
that crossing before changing direction, even if it closes or the job is removed.
A blocked route back to the office makes the worker wait until a route opens
or another reachable job is assigned. Returning workers can take new jobs.
How requests are assigned
Requests are considered by urgency first, then earlier ID. An available worker
who can reach the request gets it before any busy worker is interrupted.

If everyone who can reach it is busy, a more urgent request can interrupt a
less urgent job. The worker doing the least urgent job switches. If those jobs
tie in urgency, the one with the later request ID is interrupted. Equal-urgency
requests do not interrupt each other.

The paused job goes back into the queue with its original ID and repair time
left. If a job becomes unreachable, it stays waiting until a worker can reach
it. Other reachable jobs can still be handled. Since two workers run at once,
jobs may finish in a different order from when they were assigned.
Algorithms and data structures
Priority queue
We use a priority queue to organize waiting requests. The comparison function
puts smaller urgency numbers first and breaks ties using the earlier ID.

An unsorted vector was another option. Adding to it is simple, but finding the
most important request would require checking every request each time.

For n requests, heap insertion takes O(log n) amortized, reading the top takes
O(1), and removing the top takes O(log n). An unsorted vector has O(1)
amortized insertion but needs O(n) to find the next request. Both use O(n)
space. These bounds treat the text fields as having limited length and account
for occasional resizing of the underlying vector.

The full scheduling process does more than a single queue operation. We copy
and read the queue in order to display waiting jobs and check which jobs are
reachable. That takes O(n log n) time and O(n) extra space. Removing a specific
ID also takes O(n log n) because the queue is rebuilt without that request.
This is a simple approach for a small hotel, but large queues could slow it down.
Hotel graph and BFS
The hotel has 14 locations. Each location stores a list of its direct neighbors
in a map<string, vector<string>>. Connections are stored both ways because
workers can travel in either direction.

We chose an adjacency list because each location only connects to a few others.
It uses O(V + E) space. An adjacency matrix would use O(V²) space, including
entries for locations that do not connect. V is the number of locations and
E is the number of connections.

BFS finds a route with the fewest connections. It checks nearby locations first,
records visited locations to avoid repeats, and saves the previous location
so it can rebuild the route. DFS can find a route but does not guarantee the
first route it finds is shortest. Every connection has the same travel time,
so weighted routing such as Dijkstra's algorithm is not needed here.

BFS normally takes O(V + E) with constant-time indexing. Our version uses string
maps and sets, which add lookup costs. A conservative time bound for this code
is O((V + E) log(V + E)), with O(V) extra search space, assuming limited name
lengths. Closed connections are skipped during the search.
Interrupting jobs
Another option was to always let workers finish before taking a new request.
That would avoid switching jobs, but urgent problems could wait behind minor
repairs. Our approach responds sooner to urgent work and saves unfinished
repair progress. The tradeoff is extra travel and longer waits for low-priority
jobs if urgent requests keep arriving.
Testing and known limits
Development checks covered priority order, equal-urgency requests, blank input,
interruptions, saved repair progress, movement, closures, reopening connections,
removing requests, returning to the office, and resetting. The app was also
built and checked on Linux.
- Requests and progress are not saved after the app closes.
- The hotel layout is fixed in the code.
- Problem descriptions are limited to 200 characters.
- Travel and repair times are simplified. The map is not drawn to scale.
- The activity log keeps the latest 100 events.
- Low-priority work can wait a long time if urgent jobs keep arriving.
To check interruptions, add two Low requests and then a High request while both
workers are busy. The later Low request should return to the waiting queue.
To check closures, close both the stairs and elevator connections between
floors, then reopen one and watch routing resume.
AI use
ChatGPT provided brainstorming, explanations, code examples, and debugging help
for the Qt interface and simulator. Qt documentation was also used as a reference.
References
- https://doc.qt.io/qt-6/widgets-getting-started.html
- https://doc.qt.io/qt-6/signalsandslots.html
- https://doc.qt.io/qt-6/qtimer.html
- https://doc.qt.io/qt-6/cmake-get-started.html

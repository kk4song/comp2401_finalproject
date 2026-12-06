# Final Project: Simulating the Hunt

Kelly Song 101369816

(No partner)

This project implements a ghost-hunting simulation in C, where a ghost and a team of hunters explore a building, collect evidence, and attempt to identify the ghost. The program supports both sequential and multithreaded simulations.

## Building and Running

To build the program:
make

To run the simulation
./hunt data/tanglewood.bldg data/society.crew --seed 1

^The program loads the building and crew files, initializes the ghost and hunters, and runs the simulation. At the end, it displays the simulation results


To run the threaded simulation
./hunt data/tanglewood.bldg data/society.crew --seed 1 --threaded

^With --threaded, the ghost and each hunter run on separate threads, allowing their turns to overlap

Other command-line options:
--seed N: Sets the random seed so that a simulation can be repeated
--fear N: Sets the fear threshold at which hunters leave the building
--tick N: Sets the duration of each turn in microseconds
--watch: Displays events as they are recorded
--threaded: Enables multithreaded execution

Run the tests:
make test-bldg

Tests the building-loading functionality against the expected outputs
./tester data/tanglewood.bldg data/society.crew --seed 1

Runs the tester against a sequential simulation
./tester data/tanglewood.bldg data/society.crew --seed 1 --threaded

Clean files:
make clean


## Design

The program is divided into several source files, each responsible for a different part of the simulation:
- main.c: Handles command-line execution, initializes the building, ghost, and hunters, and controls the overall simulation. It supports both sequential and threaded execution. In threaded mode, it creates one thread for the ghost and one for each hunter, then waits for all threads to finish
- building.c: Handles loading building info from binary building files
- room.c: Contains the room operations used by the ghost and hunters, including entering, leaving, and exiting rooms
- ghost.c: Implements ghost placement, movement, haunting, and turn behaviour
- hunter.c: Implements hunter placement, movement, searching, evidence collection, reporting, device management, and turn behaviour
- defs.h: Contains the maind ata structures used by the simulation, including Building, Room, Ghost, and Hunter
- tools.c and tools.h: Provided project files containing utility functions, evidence and ghost definitions, random-number generation, arg parsing, and event recording
- common.h: Provides status codes

## Questions

1. About how long did the project take you (in hours)?
   I would say around 25 - 30 hours. There were a few sections that took my a lot longer than I anticipated, and I was having some trouble with the testers for a a while.
2. What did you find most difficult, frustrating, or confusing?
   For me, the most difficult part was implementing multithreading while ensuring that shared data remained synchronized. It was pretty challenging to determine which data needed proection and where mutexed and semaphores should be used without introducing race conditions or deadlocks. Debugging concurrency issues were also difficult because the order in which threads execute can change between runs
3. What did you find most interesting?
   Even though the multithreading was challenging, it was also interesting since it allowed the ghost and hunters to act independently rather than taking turns in a fixed order.

## Design Questions

Pick at least three of the open questions from the specification, or of your own. For each one, copy the
question, then answer it in a few sentences: what you chose, and why.

1. Are the rooms a fixed array of 32, or allocated to the room count? How does each room store its connections?
   I chose to allocate the room array dynamically based on the room count read from the building file. Each room stores its connections as pointers to other rooms, allowing the program to navigate directly between connected rooms without repeatedly searching by index
2. Is the entry kept as an index or as a pointer to its room?
   I chose to store the entry room as a pointer (entry_room) in the Building struct. This makes it convenient to access the entry room directly when placing hunters and managing their movements
3. How big does the hunter array start, and how much does it grow?
   I allocate the hunters array using calloc() based on the total number of hunters calculated from the crew file size. This means the array is allocated with enough space for all hunters initially and does not need to grow during the simulation. I chose this approach because the total number of hunters is known before they are placed

## Bonus Tasks

Documentation (2 points)

## Credits

The provided starter files, including tools.c, tools.h, common.h, tester.c, and test_bldg.c were part of the COMP2401 final project

I used w3schools for help when confused about various levels of syntax (from for loops if I forgot something to threading)

I searched up command lines to create testers, run the program, run the testers, connect to the server if I forgot, gref to debug, etc
If there was a bug, I searched up the bug and clicked on a variety of websites to try and see what was wrong, such as GeeksforGeeks and w3schools
I would search up commands on Google, and would use Gemini's suggested command a good amount of time.

## Certification

I/we did not use AI to generate any of the code for this project, and did not give any part of the
specification or provided code to an AI system or post it online (yes/no): yes

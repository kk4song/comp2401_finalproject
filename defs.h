#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"
#include <stdint.h> // including explicitly**
#include <pthread.h>
#include <semaphore.h>

/*
    Your definitions, structures and function declarations go in this file.

    test_bldg.c needs struct Building and the three declarations below, so keep
    them, with these names and parameters. Everything else is yours to design.
*/

// represents the 16 byte header in a .bldg file
struct BuildingHeader {
    char magic[4]; // "BLDG"
    uint8_t version; // file format version
    uint8_t entry_room; // index of the entrance room
    uint16_t room_count; // num of rooms
    uint8_t devices[5]; // EMF, radio, temperature, fingerprints, writing
    uint8_t reserved[3];
};

// represents one 28-byte room record in a .bldg file
struct RoomRecord {
    char name[24]; // room name (null padded)
    uint32_t connections; // bitmask of connected rooms
};

// represent a room in our building
struct Room {
    char name[25]; // room name (24 characters + null terminator)

    // rooms connected to this room
    struct Room* connections[BLDG_MAX_ROOMS];
    int connection_count;

    // simulation info
    bool has_ghost;
    int hunter_count;
    EvidenceByte evidence;

    // protects this room's shared simulation data
    pthread_mutex_t lock;
};

// forward declaration
struct Building;

// adding struct ghost
struct Ghost {
    struct Building* building;

    enum GhostType type;
    struct Room* current_room;
    int turns_remaining;
    struct Recorder rec;
};

// one node in a hunter's trail stack
struct TrailNode {
    struct Room* room;
    struct TrailNode* next;
};

struct Hunter {
    struct Building* building;
    struct Ghost* ghost;

    struct Room* current_room;
    int turns_remaining;
    struct Recorder rec;

    // current fear and max fear before leaving
    int fear;
    int fear_limit;

    // linked-list stack of rooms visited
    struct TrailNode* trail;

    // device currently held; EV_NONE means no device
    enum EvidenceType held_device;

    // evidence this hunter has discovered but not yet reported
    EvidenceByte found_evidence;
};

// represent the entire building
struct Building {
    struct Room* rooms;
    int room_count;
    struct Room* entry_room;

    uint8_t devices[5]; // available devices in the building

    // evidence reported by hunters to the case board
    EvidenceByte case_board;

    // protects shared case-board evidence and evidence inventory
    pthread_mutex_t board_lock;

    sem_t device_sems[EVIDENCE_TYPE_COUNT]; // semaphores for each device type
};

/* Loads building data from a binary .bldg file. */
int  building_load(struct Building* building, const char* path);

/* Prints the building's rooms and their connections. */
void building_print(const struct Building* building);

/* Releases the building's allocated memory and synchronization resources. */
void building_cleanup(struct Building* building);

/* Places the ghost in its initial room. */
int ghost_place(struct Building* building, struct Ghost* ghost);

/* Makes the ghost leave evidence in its current room. */
int ghost_haunt(struct Building* building, struct Ghost* ghost);

/* Moves the ghost to a connected room. */
int ghost_move(struct Building*, struct Ghost*);

/* Performs one turn of ghost behaviour. */
int ghost_turn(struct Building* building, struct Ghost* ghost);

/* Initializes a hunter and places them in the building's entry room. */
int hunter_place(struct Building* building, struct Hunter* hunter, int hunter_id);

/* Performs one turn of hunter behaviour. */
int hunter_turn(struct Building* building, struct Hunter* hunter,
                struct Ghost* ghost);

/* Removes a hunter from a room and records the departure. */
int room_hunter_leave(struct Room* room, struct Recorder* rec, int room_index);

/* Adds a hunter to a room and records the arrival. */
int room_hunter_enter(struct Room* room, struct Recorder* rec, int room_index, int followed_trail);

/* Removes the ghost from a room and records the departure. */
int room_ghost_leave(struct Room* room, struct Recorder* rec, int room_index);

/* Adds the ghost to a room and records the arrival. */
int room_ghost_enter(struct Room* room, struct Recorder* rec, int room_index);

/* Removes the ghost from the simulation and records its exit. */
int room_ghost_exit(struct Room* room, struct Recorder* rec, int room_index);

#endif

#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"
#include <stdint.h> // including explicitly**
#include <pthread.h>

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

    // protects this room's shared sinulation data
    pthread_mutex_t lock;
};

// adding struct ghost
struct Ghost {
    enum GhostType type;
    struct Room* current_room;
    int turns_remaining;
    struct Recorder rec;
};

struct Hunter {
    struct Room* current_room;
    int turns_remaining;
    struct Recorder rec;
};

// represent the entire building
struct Building {
    struct Room* rooms;
    int room_count;
    struct Room* entry_room;

    uint8_t devices[5]; // available devices in the building
};

int  building_load(struct Building* building, const char* path);
void building_print(const struct Building* building);
void building_cleanup(struct Building* building);
int ghost_place(struct Building* building, struct Ghost* ghost);
int ghost_haunt(struct Building* building, struct Ghost* ghost);
int ghost_move(struct Building*, struct Ghost*);
int ghost_turn(struct Building* building, struct Ghost* ghost);
int hunter_place(struct Building* building, struct Hunter* hunter, int hunter_id);
int hunter_turn(struct Building* building, struct Hunter* hunter);
int room_ghost_leave(struct Room* room, struct Recorder* rec, int room_index);
int room_ghost_enter(struct Room* room, struct Recorder* rec, int room_index);
int room_ghost_exit(struct Room* room, struct Recorder* rec, int room_index);

#endif

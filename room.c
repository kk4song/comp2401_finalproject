/* room.c: Implements room entry, exit, and occupancy operations for ghosts and hunters. */

#include "defs.h"

/*
 * Remove the ghost from a room.
 * The room lock ensures checking for hunters and removing
 * the ghost happen together, preventing a race condition.
 */
/**
 * Removes the ghost from a room if no hunters are present.
 * @param room Room the ghost is leaving.
 * @param rec Ghost's event recorder.
 * @param room_index Index of the room in the building.
 * @return C_OK on success, or an error code if the operation fails.
 */
int room_ghost_leave(struct Room* room, struct Recorder* rec, int room_index)
{
    if (room == NULL || rec == NULL)
        return C_ERR_BAD_ARG;

    pthread_mutex_lock(&room->lock);

    /* G4: the ghost cannot leave if hunters are in this room. */
    if (!room -> has_ghost) {
        pthread_mutex_unlock(&room->lock);
        return C_ERR_NOT_FOUND;
    }

    /* G4: the ghost cannot leave if hunters are in this room. */
    if (room -> hunter_count > 0) {
        pthread_mutex_unlock(&room->lock);
        return C_ERR_CONFLICT;
    }

    room->has_ghost = false;

    /* record the departure while the room is still locked. */
    record_event(rec, REC_LEAVE, room_index, 0);

    pthread_mutex_unlock(&room->lock);

    return C_OK;
}

/*
 * place the ghost in a room and record its arrival.
 */
/**
 * Places the ghost in a room and records its arrival.
 * @param room Room the ghost is entering.
 * @param rec Ghost's event recorder.
 * @param room_index Index of the room in the building.
 * @return C_OK on success, or an error code if the operation fails.
 */
int room_ghost_enter(struct Room* room, struct Recorder* rec, int room_index)
{
    if (room == NULL || rec == NULL)
        return C_ERR_BAD_ARG;

    pthread_mutex_lock(&room->lock);

    if (room -> has_ghost) {
        pthread_mutex_unlock(&room->lock);
        return C_ERR_CONFLICT;  
    }

    room -> has_ghost = true;

    /* record the arrival while the room is still locked. */
    record_event(rec, REC_ENTER, room_index, 0);

    pthread_mutex_unlock(&room->lock);

    return C_OK;
}

/*
 * Permanently remove the ghost from its final room.
 */
/**
 * Permanently removes the ghost from its final room and records its exit.
 * @param room Room the ghost is exiting.
 * @param rec Ghost's event recorder.
 * @param room_index Index of the room in the building.
 * @return C_OK on success, or an error code if the operation fails.
 */
int room_ghost_exit(struct Room* room, struct Recorder* rec, int room_index)
{
    if (room == NULL || rec == NULL)
        return C_ERR_BAD_ARG;

    pthread_mutex_lock(&room->lock);

    if (!room->has_ghost) {
        pthread_mutex_unlock(&room->lock);
        return C_ERR_NOT_FOUND;
    }

    room->has_ghost = false;

    /* record the final exit while the room is still locked. */
    record_event(rec, REC_EXIT, room_index, 0);

    pthread_mutex_unlock(&room->lock);

    return C_OK;
}

/*
 * Remove a hunter from its current room.
 */
/**
 * Removes a hunter from a room and records the departure.
 * @param room Room the hunter is leaving.
 * @param rec Hunter's event recorder.
 * @param room_index Index of the room in the building.
 * @return C_OK on success, or an error code if the operation fails.
 */
int room_hunter_leave(struct Room* room, struct Recorder* rec, int room_index)
{
    if (room == NULL || rec == NULL) {
        return C_ERR_BAD_ARG;
    }

    pthread_mutex_lock(&room->lock);

    if (room->hunter_count <= 0) {
        pthread_mutex_unlock(&room->lock);
        return C_ERR_NOT_FOUND;
    }

    room->hunter_count--;

    record_event(rec, REC_LEAVE, room_index, 0);

    pthread_mutex_unlock(&room->lock);

    return C_OK;
}

/*
 * Place a hunter in a new room.
 */
/**
 * Places a hunter in a room and records the arrival.
 * @param room Room the hunter is entering.
 * @param rec Hunter's event recorder.
 * @param room_index Index of the room in the building.
 * @param followed_trail Indicates whether the hunter followed a ghost trail.
 * @return C_OK on success, or an error code if the operation fails.
 */
int room_hunter_enter(struct Room* room, struct Recorder* rec,
                      int room_index, int followed_trail)
{
    if (room == NULL || rec == NULL) {
        return C_ERR_BAD_ARG;
    }

    pthread_mutex_lock(&room->lock);

    room->hunter_count++;

    record_event(rec, REC_ENTER, room_index, followed_trail);

    pthread_mutex_unlock(&room->lock);

    return C_OK;
}
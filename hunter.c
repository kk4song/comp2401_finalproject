#include "defs.h"

int hunter_place(struct Building* building, struct Hunter* hunter, int hunter_id)
{
    if (building == NULL || hunter == NULL ||
        building->entry_room == NULL) {
        return C_ERR_BAD_ARG;
    }

    // start the hunter at the entry room.
    hunter->current_room = building->entry_room;

    // give the hunter 200 turns.
    hunter->turns_remaining = 200;

    // open this hunter's individual recording file.
    int result = recorder_open(&hunter->rec, ENTITY_HUNTER, hunter_id);

    if (result != C_OK) {
        return result;
    }

    // update the entry room's hunter count.
    pthread_mutex_lock(&building->entry_room->lock);

    building->entry_room->hunter_count++;

    // record that this hunter started in the entry room.
    int room_index = building->entry_room - building->rooms;

    record_event(&hunter->rec, REC_INIT, room_index, 0);

    pthread_mutex_unlock(&building->entry_room->lock);

    return C_OK;
}

int hunter_turn(struct Building* building, struct Hunter* hunter)
{
    if (building == NULL || hunter == NULL ||
        hunter->current_room == NULL) {
        return C_ERR_BAD_ARG;
    }

    // check whether the hunter has run out of turns.
    if (hunter->turns_remaining <= 0) {

        int room_index = hunter->current_room - building->rooms;

        // remove the hunter from the room.
        pthread_mutex_lock(&hunter->current_room->lock);

        hunter->current_room->hunter_count--;

        // record the hunter's exit at dawn.
        record_event(&hunter->rec, REC_EXIT, room_index, EXIT_DAWN);

        pthread_mutex_unlock(&hunter->current_room->lock);

        // mark the hunter as having left.
        hunter->current_room = NULL;

        return C_OK;
    }

    // use one turn.
    hunter->turns_remaining--;

    // record the end of this turn.
    record_end_turn(&hunter->rec);

    return C_OK;
}
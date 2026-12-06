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

    // record the end of this hunter's turn.
    record_end_turn(&hunter->rec);

    return C_OK;
}
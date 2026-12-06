#include "defs.h"
#include <stdio.h>
#include <stdlib.h>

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

    // start with an empty trail
    hunter -> trail = NULL;

    // start without a device or discovered evidence
    hunter -> held_device = EV_NONE;
    hunter -> found_evidence = EV_NONE;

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

        // free any remaining trail nodes.
        while (hunter->trail != NULL) {
            struct TrailNode* old_node = hunter->trail;
            hunter->trail = old_node->next;
            free(old_node);
        }

        // mark the hunter as having left.
        hunter->current_room = NULL;

        return C_OK;
    }

    // use one turn.
    hunter->turns_remaining--;

    // only move if the current room has connected rooms.
    if (hunter->current_room->connection_count > 0) {

        // choose a random connected room.
        int next_index = tools_rand_int(
            0, hunter->current_room->connection_count);

        struct Room* next_room =
            hunter->current_room->connections[next_index];

        // remember the room we are leaving.
        struct TrailNode* node = malloc(sizeof(struct TrailNode));

        if (node == NULL) {
            return C_ERR_ALLOC;
        }

        node->room = hunter->current_room;
        node->next = hunter->trail;
        hunter->trail = node;

        // record leaving the current room.
        int old_index = hunter->current_room - building->rooms;

        int result = room_hunter_leave(
            hunter->current_room, &hunter->rec, old_index);

        if (result != C_OK) {
            hunter->trail = node->next;
            free(node);
            return result;
        }

        // record entering the new room.
        int new_index = next_room - building->rooms;

        result = room_hunter_enter(
            next_room, &hunter->rec, new_index, 0);

        if (result != C_OK) {
            return result;
        }

        hunter->current_room = next_room;

        // H4: reaching the entry clears the trail.
        if (hunter->current_room == building->entry_room) {
            while (hunter->trail != NULL) {
                struct TrailNode* old_node = hunter->trail;
                hunter->trail = old_node->next;
                free(old_node);
            }
        }
    }
    // record the end of this turn.
    record_end_turn(&hunter->rec);

    return C_OK;
}
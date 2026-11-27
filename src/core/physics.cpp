#include "physics.h"
#include "switches.h"
#include "util.h"

bool is_directly_connected(int from_f, int from_r, int to_f, int to_r,
                         const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& out_conn_type) {
    out_conn_type = CONN_NONE;

    if (from_f < 1 || from_f > NUM_FLOORS || to_f < 1 || to_f > NUM_FLOORS ||
        from_r < 1 || from_r > ROOMS_PER_FLOOR || to_r < 1 || to_r > ROOMS_PER_FLOOR)
        return false;

    if (from_f == to_f && from_r == to_r)
        return false;

    // Rooms next to each other on the same floor
    if (from_f == to_f && (to_r == from_r + 1 || from_r == to_r + 1)) {
        int left_room = (from_r < to_r) ? from_r : to_r;
        out_conn_type = horizontal_conn[from_f - 1][left_room - 1];
        return out_conn_type != CONN_SOLID_WALL && out_conn_type != CONN_NONE;
    }

    // Stairs connect Room 1 on floors 1-2, 2-3 and 4-5
    if (from_r == 1 && to_r == 1) {
        int low_floor = (from_f < to_f) ? from_f : to_f;
        int high_floor = (from_f > to_f) ? from_f : to_f;

        if ((low_floor == 1 && high_floor == 2) ||
            (low_floor == 2 && high_floor == 3) ||
            (low_floor == 4 && high_floor == 5)) {
            out_conn_type = CONN_STAIRS;
            return true;
        }
    }

    // Lift 1 connects Rooms 2 and 3 on its available floors
    if (from_f != to_f && (from_r == 2 || from_r == 3) &&
        (to_r == 2 || to_r == 3) && can_use_lift1(from_f, to_f) &&
        horizontal_conn[from_f - 1][1] == CONN_LIFT1 &&
        horizontal_conn[to_f - 1][1] == CONN_LIFT1) {
        out_conn_type = CONN_LIFT1;
        return true;
    }

    // Lift 2 connects Room 4 on floors 2, 4 and 5
    if (from_f != to_f && from_r == 4 && to_r == 4) {
        bool from_ok = (from_f == 2 || from_f == 4 || from_f == 5);
        bool to_ok = (to_f == 2 || to_f == 4 || to_f == 5);

        if (from_ok && to_ok) {
            out_conn_type = CONN_LIFT2;
            return true;
        }
    }

    return false;
}

bool can_traverse(int target_floor, int target_room, char conn_type,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                 int emergency_trips_left, bool lift2_operational) {
    if (target_floor < 1 || target_floor > NUM_FLOORS ||
        target_room < 1 || target_room > ROOMS_PER_FLOOR)
        return false;

    switch (conn_type) {
        case CONN_DOOR:
        case CONN_WINDOW:
        case CONN_STAIRS:
        case CONN_LIFT1:
            return true;
        case CONN_LOCKED_DOOR:
            return unlock_floor3_door(inventory, inventory_count);
        case CONN_LIFT2:
            return lift2_operational || emergency_trips_left > 0;
        default:
            return false;
    }
}

void apply_resource_delta(int& energy, int& time, int delta_energy, int delta_time) {
    energy = clamp_int(energy + delta_energy, 0, MAX_ENERGY);
    time = clamp_int(time + delta_time, 0, MAX_TIME);
}

void apply_score_delta(int& score, int delta_score) {
    score = clamp_int(score + delta_score, 0, MAX_SCORE);
}

bool has_item(const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count, char item_symbol) {
    for (int i = 0; i < inventory_count; i++) {
        if (inventory[i] == item_symbol)
            return true;
    }
    return false;
}

bool add_item(char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count, char item_symbol) {
    if (inventory_count >= MAX_INVENTORY_CAPACITY)
        return false;

    inventory[inventory_count] = item_symbol;
    inventory_count++;
    return true;
}

bool remove_item(char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count, char item_symbol) {
    for (int i = 0; i < inventory_count; i++) {
        if (inventory[i] == item_symbol) {
            for (int j = i; j < inventory_count - 1; j++)
                inventory[j] = inventory[j + 1];

            inventory_count--;
            inventory[inventory_count] = ENT_NONE;
            return true;
        }
    }

    return false;
}

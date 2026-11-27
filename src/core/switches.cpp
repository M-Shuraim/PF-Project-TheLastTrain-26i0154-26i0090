#include "switches.h"
#include "physics.h"
#include "util.h"

bool can_use_lift1(int from_floor, int to_floor) {
    return (from_floor == 1 || from_floor == 2) &&
           (to_floor == 1 || to_floor == 2);
}

bool can_use_lift2(int from_floor, int to_floor, bool lift2_operational, int emergency_trips_left) {
    bool valid_from = from_floor == 2 || from_floor == 4 || from_floor == 5;
    bool valid_to = to_floor == 2 || to_floor == 4 || to_floor == 5;

    if (!valid_from || !valid_to || from_floor == to_floor) {
        return false;
    }

    return lift2_operational || emergency_trips_left > 0;
}

bool unlock_floor3_door(const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count) {
    return has_item(inventory, inventory_count, ENT_MASTER_KEY);
}

bool install_fuse_control_panel(char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                             bool objectives[NUM_OBJECTIVES], int& score) {
    if (objectives[OBJ_FUSE_INSTALLED]) {
        return false;
    }

    if (!remove_item(inventory, inventory_count, ENT_FUSE)) {
        return false;
    }

    objectives[OBJ_FUSE_INSTALLED] = true;
    apply_score_delta(score, SCORE_INSTALL_FUSE);

    if (objectives[OBJ_LIFT_PASS]) {
        objectives[OBJ_LIFT2_ACTIVE] = true;
    }

    return true;
}

bool verify_cabinet_code(const char* entered_code, const bool objectives[NUM_OBJECTIVES]) {
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        return false;
    }

    return entered_code[0] == ENT_CLUE_4 &&
           entered_code[1] == ENT_CLUE_2 &&
           entered_code[2] == ENT_CLUE_7 &&
           entered_code[3] == '\0';
}

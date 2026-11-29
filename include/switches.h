#ifndef SWITCHES_H
#define SWITCHES_H

#include "state.h"

// Access control & puzzle validation without structs
bool can_use_lift1(int from_floor, int to_floor);
bool can_use_lift2(int from_floor, int to_floor, bool lift2_operational, int emergency_trips_left);

bool unlock_floor3_door(const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count);
bool install_fuse_control_panel(char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                             bool objectives[NUM_OBJECTIVES], int& score);
bool verify_cabinet_code(const char* entered_code, const bool objectives[NUM_OBJECTIVES]);

#endif // SWITCHES_H

#ifndef PHYSICS_H
#define PHYSICS_H

#include "state.h"

// Movement validation, connectivity & resource adjustments
bool is_directly_connected(int from_f, int from_r, int to_f, int to_r,
                         const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& out_conn_type);

bool can_traverse(int target_floor, int target_room, char conn_type,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                 int emergency_trips_left, bool lift2_operational);

void apply_resource_delta(int& energy, int& time, int delta_energy, int delta_time);
void apply_score_delta(int& score, int delta_score);

bool has_item(const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count, char item_symbol);
bool add_item(char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count, char item_symbol);
bool remove_item(char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count, char item_symbol);

#endif // PHYSICS_H

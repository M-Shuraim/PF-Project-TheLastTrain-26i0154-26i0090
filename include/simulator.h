#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "state.h"

// Lifecycle controllers using primitive variables
void run_simulation(int& player_floor, int& player_room,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                   bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                   char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool handle_move_command(int target_floor, int target_room,
                       int& current_floor, int& current_room,
                       int& energy, int& time,
                       const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                       int& emergency_trips_left, bool lift2_operational);

bool handle_inspect_command(int current_floor, int current_room,
                          int& energy, int& time,
                          const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entity_count,
                          bool objectives[NUM_OBJECTIVES], int& score);

bool handle_collect_command(char item_symbol, int current_floor, int current_room,
                          int& energy, int& time, int& score,
                          char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entity_count,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                          bool objectives[NUM_OBJECTIVES]);

bool handle_use_command(char item_symbol, int current_floor, int current_room,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                      bool objectives[NUM_OBJECTIVES]);

bool handle_unlock_cabinet_command(const char* code, int current_floor, int current_room,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entity_count);

bool check_end_conditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]);

#endif // SIMULATOR_H

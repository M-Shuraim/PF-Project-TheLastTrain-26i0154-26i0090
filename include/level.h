#ifndef LEVEL_H
#define LEVEL_H

#include "state.h"

bool load_building_map(const char* filename,
                     char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool load_initial_state(const char* filename,
                      int& player_floor, int& player_room,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                      bool objectives[NUM_OBJECTIVES], int& emergency_trips_left);

bool validate_starting_room(int start_floor, int start_room,
                          const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]);

const char* get_entity_name(char entity_symbol);
const char* get_connection_name(char conn_type);
const char* get_objective_name(int objective_index);

#endif
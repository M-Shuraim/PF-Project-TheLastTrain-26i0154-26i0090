#ifndef LOGGER_H
#define LOGGER_H

#include "state.h"

// State Persistence using primitive variables
bool save_game_state_to_file(const char* filename,
                         int player_floor, int player_room,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                         const bool objectives[NUM_OBJECTIVES], int emergency_trips_left,
                         const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool load_game_state_from_file(const char* filename,
                           int& player_floor, int& player_room,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                           bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                           char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]);

void write_game_summary_report(const char* filename,
                            int score, int remaining_energy, int remaining_time,
                            const bool objectives[NUM_OBJECTIVES], bool victory);

// Adds the turn-by-turn audit table to the end of the summary file
void write_session_audit(const char* filename,
                       const char* audit_action, const int* audit_energy,
                       const int* audit_time, const int* audit_score, int audit_count);

#endif // LOGGER_H

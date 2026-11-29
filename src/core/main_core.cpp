#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>

using namespace std;

int main() {
    int player_floor = 0;
    int player_room = 0;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;

    char inventory[MAX_INVENTORY_CAPACITY];
    int inventory_count = 0;
    int emergency_trips_left = 0;

    bool objectives[NUM_OBJECTIVES] = {false};

    char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR] = {0};

    const char* map_file = "data/building.txt";
    const char* init_state_file = "data/initial-state.txt";

    if (!load_building_map(map_file, horizontal_conn, room_entities, entity_counts)) {
        cout << "Error loading building map.";
        return 1;
    }

    if (!load_initial_state(init_state_file, player_floor, player_room, energy, time,
                          score, inventory, inventory_count, objectives,
                          emergency_trips_left)) {
        cout << "Error loading initial state.";
        return 1;
    }

    cout << "THE LAST TRAIN - SIMULATION INITIALIZED\n";

    run_simulation(player_floor, player_room, energy, time, score,
                  inventory, inventory_count, objectives, emergency_trips_left,
                  horizontal_conn, room_entities, entity_counts);

    return 0;
}
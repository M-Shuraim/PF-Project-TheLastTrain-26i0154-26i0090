#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
using namespace std;

const char* ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR] = {
    {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
    {"Lounge", "Archive", "Lab", "Meeting Room"},
    {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
    {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
    {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
};

void print_bar(int value, int maximum) {
    cout << "[";
    for (int i = 0; i < maximum / 5; i++) {
        if (i < value / 5) cout << "#";
        else cout << ".";
    }
    cout << "] " << value << "/" << maximum << "\n";
}

void render_dashboard(int player_floor, int player_room, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                     int emergency_trips_left) {
    cout << "\n-------------------------------------------\n";
    cout << " Location : F" << player_floor << "-R" << player_room << "\n";
    cout << " Energy   : ";
    print_bar(energy, MAX_ENERGY);
    cout << " Time     : ";
    print_bar(time, MAX_TIME);
    cout << " Score    : " << score << "/" << MAX_SCORE << "\n";

    cout << " Inventory: ";
    if (inventory_count == 0) cout << "(empty)";
    for (int i = 0; i < inventory_count; i++) {
        if (i > 0) cout << ", ";
        cout << get_entity_name(inventory[i]) << " [" << inventory[i] << "]";
    }
    cout << "\n";

    if (emergency_trips_left > 0)
        cout << " Emergency Lift 2 trips left: " << emergency_trips_left << "\n";
    cout << "-------------------------------------------\n";
}

void render_room_details(int floor, int room,
                       const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entity_count) {
    cout << " You are in F" << floor << "-R" << room
         << " (" << ROOM_NAMES[floor - 1][room - 1] << ")\n";
    cout << " In this room: ";

    int shown = 0;
    for (int i = 0; i < entity_count; i++) {
        char symbol = room_entities[floor - 1][room - 1][i];
        if (symbol == ENT_CLUE_4 || symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7)
            continue;
        if (shown > 0) cout << ", ";
        cout << get_entity_name(symbol) << " [" << symbol << "]";
        shown++;
    }
    if (shown == 0) cout << "nothing visible";
    cout << "\n";
}

void render_ascii_building(int player_floor, int player_room) {
    print_header("BUILDING MAP");
    for (int f = NUM_FLOORS; f >= 1; f--) {
        cout << "    +---------+---------+---------+---------+\n";
        cout << " F" << f << " |";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            if (f == player_floor && r == player_room) cout << " * YOU * |";
            else cout << "  F" << f << "-R" << r << "  |";
        }
        cout << "\n";
    }
    cout << "    +---------+---------+---------+---------+\n";
    cout << " Stairs : F1-R1<->F2-R1, F2-R1<->F3-R1, F4-R1<->F5-R1\n";
    cout << " Lift 1 : F1-R2, F1-R3, F2-R2, F2-R3\n";
    cout << " Lift 2 : F2-R4, F4-R4, F5-R4 (skips Floor 3)\n";
    cout << " The \"Exits\" line on every turn shows where you can go next.\n";
}

void render_objectives_checklist(const bool objectives[NUM_OBJECTIVES]) {
    print_header("OBJECTIVES");
    for (int i = 0; i < OBJ_MISSION_WON; i++) {
        if (objectives[i]) cout << " [X] ";
        else cout << " [ ] ";
        cout << get_objective_name(i) << "\n";
    }
}

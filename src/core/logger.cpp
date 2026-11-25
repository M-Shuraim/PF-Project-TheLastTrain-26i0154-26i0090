#include "logger.h"
#include "level.h"
#include "util.h"
#include <fstream>
using namespace std;

bool save_game_state_to_file(const char* filename,
                         int player_floor, int player_room,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                         const bool objectives[NUM_OBJECTIVES], int emergency_trips_left,
                         const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    file << "PLAYER_FLOOR: " << player_floor << "\n";
    file << "PLAYER_ROOM: " << player_room << "\n";
    file << "ENERGY: " << energy << "\n";
    file << "TIME: " << time << "\n";
    file << "SCORE: " << score << "\n";
    file << "EMERGENCY_TRIPS: " << emergency_trips_left << "\n";

    file << "INVENTORY: " << inventory_count;
    for (int i = 0; i < inventory_count; i++) {
        file << " " << inventory[i];
    }
    file << "\n";

    file << "OBJECTIVES:";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        file << " " << (objectives[i] ? 1 : 0);
    }
    file << "\n";

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file << "ROOM: " << (f + 1) << " " << (r + 1) << " " << entity_counts[f][r];
            for (int e = 0; e < entity_counts[f][r]; e++) {
                file << " " << room_entities[f][r][e];
            }
            file << "\n";
        }
    }

    return true;
}

// Reads the "INVENTORY: <count> <symbols...>" values. Returns false if they are bad.
bool read_inventory(ifstream& file, char t_inventory[MAX_INVENTORY_CAPACITY], int& t_inventory_count) {
    file >> t_inventory_count;
    if (file.fail() || t_inventory_count < 0 || t_inventory_count > MAX_INVENTORY_CAPACITY) {
        return false;
    }
    for (int i = 0; i < t_inventory_count; i++) {
        file >> t_inventory[i];
    }
    return true;
}

// Reads the values of one "ROOM: <floor> <room> <count> <symbols...>" line.
// A room that is written twice (count already set) is also a bad file.
bool read_room(ifstream& file, char t_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
               int t_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    int f = 0, r = 0, count = 0;
    file >> f >> r >> count;
    if (file.fail() || f < 1 || f > NUM_FLOORS || r < 1 || r > ROOMS_PER_FLOOR ||
        count < 0 || count > MAX_ENTITIES_PER_ROOM) {
        return false;
    }
    if (t_counts[f - 1][r - 1] != -1) {
        return false;
    }
    t_counts[f - 1][r - 1] = count;
    for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
        t_entities[f - 1][r - 1][e] = ENT_NONE;
    }
    for (int e = 0; e < count; e++) {
        file >> t_entities[f - 1][r - 1][e];
    }
    return true;
}

bool load_game_state_from_file(const char* filename,
                               int& player_floor, int& player_room,
                               int& energy, int& time, int& score,
                               char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                               bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                               char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                               int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    // Everything is read into t_ (temporary) variables first.
    // The real game is only changed if the whole file is good.
    int t_floor = 0, t_room = 0, t_energy = 0, t_time = 0, t_score = 0, t_trips = 0;
    char t_inventory[MAX_INVENTORY_CAPACITY];
    int t_inventory_count = 0;
    bool t_objectives[NUM_OBJECTIVES];
    char t_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int t_counts[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            t_counts[f][r] = -1;                    // -1 means "this room was not read yet"
        }
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        t_objectives[i] = false;
    }

    char key[MAX_LINE_LEN];
    int simple_fields = 0;      // counts the 8 single lines
    int room_lines = 0;         // counts the ROOM lines (must be 20)
    bool file_ok = true;

    while (file_ok && file.getline(key, MAX_LINE_LEN, ':')) {
        trim_whitespace(key);
        if (key[0] == '\0') {
            continue;
        }

        if (string_equals(key, "PLAYER_FLOOR")) {
            file >> t_floor;
            simple_fields++;
        } else if (string_equals(key, "PLAYER_ROOM")) {
            file >> t_room;
            simple_fields++;
        } else if (string_equals(key, "ENERGY")) {
            file >> t_energy;
            simple_fields++;
        } else if (string_equals(key, "TIME")) {
            file >> t_time;
            simple_fields++;
        } else if (string_equals(key, "SCORE")) {
            file >> t_score;
            simple_fields++;
        } else if (string_equals(key, "EMERGENCY_TRIPS")) {
            file >> t_trips;
            simple_fields++;
        } else if (string_equals(key, "INVENTORY")) {
            file_ok = read_inventory(file, t_inventory, t_inventory_count);
            simple_fields++;
        } else if (string_equals(key, "OBJECTIVES")) {
            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                int flag = 0;
                file >> flag;
                t_objectives[i] = (flag == 1);
            }
            simple_fields++;
        } else if (string_equals(key, "ROOM")) {
            file_ok = read_room(file, t_entities, t_counts);
            room_lines++;
        } else {
            file_ok = false;                        // a key we do not know
        }

        if (file.fail()) {
            file_ok = false;                        // a value was missing or not a number
        }
    }

    if (!file_ok || simple_fields != 8 || room_lines != TOTAL_ROOMS) {
        return false;
    }
    if (t_floor < 1 || t_floor > NUM_FLOORS || t_room < 1 || t_room > ROOMS_PER_FLOOR ||
        t_energy < 1 || t_energy > MAX_ENERGY || t_time < 1 || t_time > MAX_TIME ||
        t_score < 0 || t_score > MAX_SCORE || t_trips < 0 || t_trips > EMERGENCY_TRIPS) {
        return false;
    }

    // The file is good, so copy everything into the real game
    player_floor = t_floor;
    player_room = t_room;
    energy = t_energy;
    time = t_time;
    score = t_score;
    emergency_trips_left = t_trips;
    inventory_count = t_inventory_count;
    for (int i = 0; i < t_inventory_count; i++) {
        inventory[i] = t_inventory[i];
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = t_objectives[i];
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entity_counts[f][r] = t_counts[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                room_entities[f][r][e] = t_entities[f][r][e];
            }
        }
    }
    return true;
}

void write_game_summary_report(const char* filename,
                            int score, int remaining_energy, int remaining_time,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream file(filename);
    if (!file.is_open()) {
        return;
    }

    file << "===========================================\n";
    file << " THE LAST TRAIN - FINAL SESSION REPORT\n";
    file << "===========================================\n";
    if (victory) {
        file << "RESULT: VICTORY\n";
    } else {
        file << "RESULT: DEFEAT\n";
        if (remaining_energy <= 0) {
            file << "REASON: Energy reached 0\n";
        }
        if (remaining_time <= 0) {
            file << "REASON: Time reached 0\n";
        }
    }
    file << "FINAL_SCORE: " << score << " / " << MAX_SCORE << "\n";
    file << "REMAINING_ENERGY: " << remaining_energy << "\n";
    file << "REMAINING_TIME: " << remaining_time << "\n";

    file << "\nOBJECTIVE CHECKLIST\n";
    int done = 0;
    for (int i = 0; i < OBJ_MISSION_WON; i++) {
        if (objectives[i]) {
            file << "[X] " << get_objective_name(i) << "\n";
            done++;
        } else {
            file << "[ ] " << get_objective_name(i) << "\n";
        }
    }
    file << "OBJECTIVES_COMPLETED: " << done << " / " << OBJ_MISSION_WON << "\n";

}

void write_session_audit(const char* filename,
                       const char* audit_action, const int* audit_energy,
                       const int* audit_time, const int* audit_score, int audit_count) {
    ofstream file(filename, ios::app);
    if (!file.is_open()) {
        return;
    }

    file << "\nSESSION AUDIT (state after every successful action)\n";
    file << "Actions: M=Move I=Inspect C=Collect U=Use K=Cabinet code\n";
    file << "TURN\tACTION\tENERGY\tTIME\tSCORE\n";
    for (int i = 0; i < audit_count; i++) {
        file << (i + 1) << "\t" << audit_action[i] << "\t" << audit_energy[i] << "\t"
             << audit_time[i] << "\t" << audit_score[i] << "\n";
    }
    file << "TOTAL_ACTIONS: " << audit_count << "\n";

}

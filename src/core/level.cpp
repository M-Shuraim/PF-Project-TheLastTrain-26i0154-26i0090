#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
using namespace std;

bool load_building_map(const char* filename,
                     char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    bool floor_seen[NUM_FLOORS] = {false};

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entity_counts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                room_entities[f][r][e] = ENT_NONE;
        }
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++)
            horizontal_conn[f][c] = CONN_NONE;
    }

    char line[MAX_LINE_LEN];
    int left_col = 0, cell_width = 0, stage = 0, floor = 0;
    bool map_ok = true;

    while (map_ok && file.getline(line, MAX_LINE_LEN)) {
        int len = 0;
        while (line[len] != '\0') len++;

        int first_plus = -1, second_plus = -1;
        for (int i = 0; i < len; i++) {
            if (line[i] == '+') {
                if (first_plus == -1) first_plus = i;
                else if (second_plus == -1) second_plus = i;
            }
        }

        if (first_plus != -1 && second_plus != -1) {
            left_col = first_plus;
            cell_width = second_plus - first_plus;
            stage = 1;
        } else if (stage == 1) {
            stage = 0;
            int last_col = left_col + (ROOMS_PER_FLOOR - 1) * cell_width;

            if (len > last_col && line[left_col + 2] == 'F' &&
                line[left_col + 3] >= '1' && line[left_col + 3] <= '0' + NUM_FLOORS) {
                floor = line[left_col + 3] - '0';

                if (floor_seen[floor - 1]) {
                    map_ok = false;
                } else {
                    floor_seen[floor - 1] = true;
                    for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) {
                        char symbol = line[left_col + (c + 1) * cell_width];
                        if (symbol == CONN_DOOR || symbol == CONN_WINDOW ||
                            symbol == CONN_LOCKED_DOOR || symbol == CONN_SOLID_WALL ||
                            symbol == CONN_LIFT1)
                            horizontal_conn[floor - 1][c] = symbol;
                        else
                            map_ok = false;
                    }
                    stage = 2;
                }
            }
        } else if (stage == 2) {
            stage = 0;
            int end_col = left_col + ROOMS_PER_FLOOR * cell_width;

            for (int col = left_col + 1; col < end_col && col < len; col++) {
                char symbol = line[col];
                if (symbol == ' ' || symbol == '|' || symbol == '\r') continue;

                if (string_equals(get_entity_name(symbol), "Unknown")) {
                    map_ok = false;
                    continue;
                }

                int room = (col - left_col) / cell_width;
                int copies = (symbol == ENT_ENERGY_PACK) ? 2 : 1;

                for (int n = 0; n < copies; n++) {
                    int count = entity_counts[floor - 1][room];
                    if (count < MAX_ENTITIES_PER_ROOM) {
                        room_entities[floor - 1][room][count] = symbol;
                        entity_counts[floor - 1][room]++;
                    } else {
                        map_ok = false;
                    }
                }
            }
        }
    }

    file.close();
    for (int f = 0; f < NUM_FLOORS; f++)
        if (!floor_seen[f]) map_ok = false;

    return map_ok;
}

bool load_initial_state(const char* filename,
                      int& player_floor, int& player_room,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                      bool objectives[NUM_OBJECTIVES], int& emergency_trips_left) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    player_floor = 0;
    player_room = 0;
    inventory_count = 0;
    emergency_trips_left = 0;

    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = false;

    char key[MAX_LINE_LEN], value[MAX_LINE_LEN];
    int numbers_read = 0;
    bool file_ok = true;

    while (file_ok && file.getline(key, MAX_LINE_LEN, ':')) {
        trim_whitespace(key);
        if (key[0] == '\0') continue;

        if (string_equals(key, "INITIAL_ENERGY")) {
            if (file >> energy) numbers_read++;
            else file_ok = false;
        } else if (string_equals(key, "INITIAL_TIME")) {
            if (file >> time) numbers_read++;
            else file_ok = false;
        } else if (string_equals(key, "INITIAL_SCORE")) {
            if (file >> score) numbers_read++;
            else file_ok = false;
        } else {
            file.getline(value, MAX_LINE_LEN);
            trim_whitespace(value);
            bool yes = string_equals(value, "YES");

            if (string_equals(key, "START_ROOM")) {
                int f = 0, r = 0;
                if (find_two_digits(value, f, r)) {
                    player_floor = f;
                    player_room = r;
                }
            } else if (string_equals(key, "INITIAL_INVENTORY")) {
                if (!string_equals(value, "NONE")) {
                    for (int i = 0; value[i] != '\0'; i++)
                        if (!is_blank_char(value[i]))
                            add_item(inventory, inventory_count, value[i]);
                }
            } else if (string_equals(key, "CLUES_COLLECTED")) {
                for (int i = 0; value[i] != '\0'; i++) {
                    if (value[i] == ENT_CLUE_4) objectives[OBJ_CLUE_4] = true;
                    if (value[i] == ENT_CLUE_2) objectives[OBJ_CLUE_2] = true;
                    if (value[i] == ENT_CLUE_7) objectives[OBJ_CLUE_7] = true;
                }
            } else if (string_equals(key, "PASSENGER_RESCUED")) {
                objectives[OBJ_PASSENGER_RESCUED] = yes;
            } else if (string_equals(key, "CAT_RESCUED")) {
                objectives[OBJ_CAT_SECURED] = yes;
            } else if (string_equals(key, "CABINET_UNLOCKED")) {
                objectives[OBJ_CABINET_UNLOCKED] = yes;
            } else if (string_equals(key, "TRAIN_KEY_COLLECTED")) {
                objectives[OBJ_TRAIN_KEY] = yes;
            } else if (string_equals(key, "FUSE_INSTALLED")) {
                objectives[OBJ_FUSE_INSTALLED] = yes;
            } else if (string_equals(key, "LIFT_PASS_COLLECTED")) {
                objectives[OBJ_LIFT_PASS] = yes;
            } else if (string_equals(key, "TRAIN_PREPARED")) {
                objectives[OBJ_TRAIN_PREPARED] = yes;
            }
        }
    }

    file.close();
    if (!file_ok || numbers_read != 3) return false;

    energy = clamp_int(energy, 1, MAX_ENERGY);
    time = clamp_int(time, 1, MAX_TIME);
    score = clamp_int(score, 0, MAX_SCORE);

    if (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS])
        objectives[OBJ_LIFT2_ACTIVE] = true;

    return true;
}

bool validate_starting_room(int start_floor, int start_room,
                          const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (start_floor < 1 || start_floor > NUM_FLOORS ||
        start_room < 1 || start_room > ROOMS_PER_FLOOR)
        return false;

    bool reachable[NUM_FLOORS][ROOMS_PER_FLOOR] = {false};
    reachable[start_floor - 1][start_room - 1] = true;

    bool changed = true;
    while (changed) {
        changed = false;
        bool key_found = reachable[KEY_FLOOR - 1][KEY_ROOM - 1];
        bool card_found = reachable[CARD_FLOOR - 1][CARD_ROOM - 1];
        bool can_repair = reachable[FUSE_FLOOR - 1][FUSE_ROOM - 1] &&
                         reachable[PANEL_FLOOR - 1][PANEL_ROOM - 1];

        for (int f1 = 1; f1 <= NUM_FLOORS; f1++) {
            for (int r1 = 1; r1 <= ROOMS_PER_FLOOR; r1++) {
                if (!reachable[f1 - 1][r1 - 1]) continue;

                for (int f2 = 1; f2 <= NUM_FLOORS; f2++) {
                    for (int r2 = 1; r2 <= ROOMS_PER_FLOOR; r2++) {
                        if (reachable[f2 - 1][r2 - 1]) continue;

                        char connection = CONN_NONE;
                        if (!is_directly_connected(f1, r1, f2, r2,
                                                 horizontal_conn, connection))
                            continue;
                        if (connection == CONN_LOCKED_DOOR && !key_found) continue;
                        if (connection == CONN_LIFT2 && !card_found && !can_repair) continue;

                        reachable[f2 - 1][r2 - 1] = true;
                        changed = true;
                    }
                }
            }
        }
    }

    int count = 0;
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            if (reachable[f][r]) count++;

    return count == TOTAL_ROOMS;
}

const char* get_entity_name(char symbol) {
    switch (symbol) {
        case ENT_MASTER_KEY: return "Master Key";
        case ENT_ENERGY_PACK: return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit";
        case ENT_CLUE_4: return "Clue Digit 4";
        case ENT_FUSE: return "Fuse";
        case ENT_CAT: return "Cat";
        case ENT_CONTROL_PANEL: return "Control Panel";
        case ENT_LIFT_PASS: return "Lift Pass";
        case ENT_PASSENGER: return "Injured Passenger";
        case ENT_MEDICAL_KIT: return "Medical Kit";
        case ENT_EMERGENCY_CARD: return "Emergency Access Card";
        case ENT_CLUE_2: return "Clue Digit 2";
        case ENT_CLUE_7: return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: return "Cabinet / Train Key";
        case ENT_CAT_CARRIER: return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token";
        default: return "Unknown";
    }
}

const char* get_connection_name(char type) {
    switch (type) {
        case CONN_DOOR: return "Door";
        case CONN_WINDOW: return "Window";
        case CONN_LOCKED_DOOR: return "Locked Door";
        case CONN_SOLID_WALL: return "Solid Wall";
        case CONN_STAIRS: return "Stairs";
        case CONN_LIFT1: return "Lift 1";
        case CONN_LIFT2: return "Lift 2";
        default: return "No Connection";
    }
}

const char* get_objective_name(int objective) {
    switch (objective) {
        case OBJ_MASTER_KEY: return "Master Key Collected";
        case OBJ_CLUE_4: return "Clue Digit 4 Found";
        case OBJ_CLUE_2: return "Clue Digit 2 Found";
        case OBJ_CLUE_7: return "Clue Digit 7 Found";
        case OBJ_CABINET_UNLOCKED: return "Cabinet Unlocked";
        case OBJ_TRAIN_KEY: return "Train Key Acquired";
        case OBJ_FUSE_COLLECTED: return "Fuse Collected";
        case OBJ_FUSE_INSTALLED: return "Fuse Installed at Panel";
        case OBJ_LIFT_PASS: return "Lift Pass Collected";
        case OBJ_LIFT2_ACTIVE: return "Lift 2 Fully Active";
        case OBJ_PASSENGER_RESCUED: return "Passenger Rescued";
        case OBJ_CAT_CARRIER: return "Cat Carrier Collected";
        case OBJ_CAT_SECURED: return "Cat Secured";
        case OBJ_TRAIN_PREPARED: return "Train Prepared & Boarded";
        case OBJ_MISSION_WON: return "Mission Won";
        case OBJ_MISSION_FAILED: return "Mission Failed";
        default: return "Unknown";
    }
}

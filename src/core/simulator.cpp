#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "level.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

bool handle_move_command(int target_floor, int target_room,
                       int& current_floor, int& current_room,
                       int& energy, int& time,
                       const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                       int& emergency_trips_left, bool lift2_operational) {
    if (target_floor < 1 || target_floor > NUM_FLOORS ||
        target_room < 1 || target_room > ROOMS_PER_FLOOR) {
        cout << " Invalid: that room does not exist (floors 1-5, rooms 1-4).\n";
        return false;
    }
    if (target_floor == current_floor && target_room == current_room) {
        cout << " Invalid: you are already in that room.\n";
        return false;
    }

    char conn_type = CONN_NONE;
    if (!is_directly_connected(current_floor, current_room, target_floor, target_room,
                             horizontal_conn, conn_type)) {
        if (conn_type == CONN_SOLID_WALL) {
            cout << " Invalid: a solid wall blocks the way.\n";
        } else {
            cout << " Invalid: F" << target_floor << "-R" << target_room
                 << " cannot be reached directly from here. Check the Exits list.\n";
        }
        return false;
    }

    bool allowed = false;
    if (conn_type == CONN_LIFT2) {
        allowed = can_use_lift2(current_floor, target_floor, lift2_operational, emergency_trips_left);
    } else {
        allowed = can_traverse(target_floor, target_room, conn_type, inventory, inventory_count,
                              emergency_trips_left, lift2_operational);
    }
    if (!allowed) {
        if (conn_type == CONN_LOCKED_DOOR) {
            cout << " Invalid: the door is locked. You need the Master Key.\n";
        } else {
            cout << " Invalid: Lift 2 is not working. Install the Fuse and get the Lift Pass,\n";
            cout << "          or carry the Emergency Access Card (3 emergency trips).\n";
        }
        return false;
    }

    if (conn_type == CONN_WINDOW) {
        apply_resource_delta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
    } else if (conn_type == CONN_LIFT1 || conn_type == CONN_LIFT2) {
        apply_resource_delta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
    } else {
        apply_resource_delta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
    }

    if (conn_type == CONN_LIFT2 && !lift2_operational) {
        emergency_trips_left--;
        cout << " Emergency Access Card used. Emergency trips left: " << emergency_trips_left << "\n";
    }

    current_floor = target_floor;
    current_room = target_room;
    cout << " You moved to F" << current_floor << "-R" << current_room
         << " using: " << get_connection_name(conn_type) << ".\n";
    return true;
}

bool handle_inspect_command(int current_floor, int current_room,
                          int& energy, int& time,
                          const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entity_count,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    apply_resource_delta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << " You search the room carefully...\n";

    for (int i = 0; i < entity_count; i++) {
        char symbol = room_entities[current_floor - 1][current_room - 1][i];

        int clue_index = -1;
        if (symbol == ENT_CLUE_4) {
            clue_index = OBJ_CLUE_4;
        } else if (symbol == ENT_CLUE_2) {
            clue_index = OBJ_CLUE_2;
        } else if (symbol == ENT_CLUE_7) {
            clue_index = OBJ_CLUE_7;
        }

        if (clue_index == -1) {
            cout << "  - " << get_entity_name(symbol) << " [" << symbol << "]\n";
        } else if (!objectives[clue_index]) {
            objectives[clue_index] = true;
            apply_score_delta(score, SCORE_CLUE_FOUND);
            cout << "  - You found a hidden clue: digit " << symbol
                 << "! (+" << SCORE_CLUE_FOUND << " score)\n";
        } else {
            cout << "  - Clue digit " << symbol << " (already noted)\n";
        }
    }

    if (entity_count == 0) {
        cout << "  Nothing of interest here.\n";
    }
    return true;
}

bool handle_collect_command(char item_symbol, int current_floor, int current_room,
                          int& energy, int& time, int& score,
                          char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entity_count,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                          bool objectives[NUM_OBJECTIVES]) {
    int f = current_floor - 1;       // array indexes start from 0
    int r = current_room - 1;

    if (!has_item(room_entities[f][r], entity_count, item_symbol)) {
        cout << " Invalid: there is no [" << item_symbol << "] in this room.\n";
        return false;
    }

    if (item_symbol == ENT_CLUE_4 || item_symbol == ENT_CLUE_2 || item_symbol == ENT_CLUE_7) {
        cout << " Invalid: clues cannot be carried. Use Inspect (I) to read them.\n";
        return false;
    }
    if (item_symbol == ENT_CAT) {
        cout << " Invalid: the cat will not come by hand. Use the Cat Carrier here (U @).\n";
        return false;
    }
    if (item_symbol == ENT_PASSENGER) {
        cout << " Invalid: the passenger is injured. Use the Medical Kit here (U %).\n";
        return false;
    }
    if (item_symbol == ENT_CONTROL_PANEL) {
        cout << " Invalid: the Control Panel is fixed to the wall. Insert the Fuse here (U *).\n";
        return false;
    }
    if (item_symbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << " Invalid: the cabinet is locked. Enter the 3-digit code first (K <code>).\n";
        return false;
    }

    if (item_symbol == ENT_ENERGY_PACK) {
        remove_item(room_entities[f][r], entity_count, item_symbol);
        apply_resource_delta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << " Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy.\n";
        return true;
    }
    if (item_symbol == ENT_EMERGENCY_TOOLKIT) {
        remove_item(room_entities[f][r], entity_count, item_symbol);
        apply_resource_delta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << " Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy.\n";
        return true;
    }
    if (item_symbol == ENT_OBSERVATION_TOKEN) {
        remove_item(room_entities[f][r], entity_count, item_symbol);
        apply_resource_delta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << " Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time.\n";
        return true;
    }

    if (!add_item(inventory, inventory_count, item_symbol)) {
        cout << " Invalid: your inventory is full.\n";
        return false;
    }
    remove_item(room_entities[f][r], entity_count, item_symbol);
    apply_resource_delta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    cout << " Collected: " << get_entity_name(item_symbol) << ".\n";

    if (item_symbol == ENT_MASTER_KEY) {
        objectives[OBJ_MASTER_KEY] = true;
        apply_score_delta(score, SCORE_KEY_COLLECT);
    } else if (item_symbol == ENT_FUSE) {
        objectives[OBJ_FUSE_COLLECTED] = true;
    } else if (item_symbol == ENT_CAT_CARRIER) {
        objectives[OBJ_CAT_CARRIER] = true;
    } else if (item_symbol == ENT_LIFT_PASS) {
        objectives[OBJ_LIFT_PASS] = true;
        apply_score_delta(score, SCORE_LIFT_PASS);
        if (objectives[OBJ_FUSE_INSTALLED]) {
            objectives[OBJ_LIFT2_ACTIVE] = true;
            cout << " Lift 2 is now fully operational!\n";
        }
    } else if (item_symbol == ENT_CABINET_TRAIN_KEY) {
        objectives[OBJ_TRAIN_KEY] = true;
        apply_score_delta(score, SCORE_TRAIN_KEY);
        cout << " You now hold the Train Key.\n";
    }
    return true;
}

bool handle_use_command(char item_symbol, int current_floor, int current_room,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                      bool objectives[NUM_OBJECTIVES]) {
    if (!has_item(inventory, inventory_count, item_symbol)) {
        cout << " Invalid: you are not carrying [" << item_symbol << "].\n";
        return false;
    }

    if (item_symbol == ENT_FUSE) {
        if (current_floor != PANEL_FLOOR || current_room != PANEL_ROOM) {
            cout << " Invalid: the Fuse fits only in the Control Panel (F3-R4).\n";
            return false;
        }
        if (!install_fuse_control_panel(inventory, inventory_count, objectives, score)) {
            cout << " Invalid: the Fuse could not be installed.\n";
            return false;
        }
        cout << " Fuse installed in the Control Panel. (+" << SCORE_INSTALL_FUSE << " score)\n";
        if (objectives[OBJ_LIFT2_ACTIVE]) {
            cout << " Lift 2 is now fully operational!\n";
        } else {
            cout << " Lift 2 has power. You still need the Lift Pass.\n";
        }
    } else if (item_symbol == ENT_MEDICAL_KIT) {
        if (current_floor != PASSENGER_FLOOR || current_room != PASSENGER_ROOM) {
            cout << " Invalid: the injured passenger is not in this room (F4-R1).\n";
            return false;
        }
        if (objectives[OBJ_PASSENGER_RESCUED]) {
            cout << " Invalid: the passenger is already rescued.\n";
            return false;
        }
        remove_item(inventory, inventory_count, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        apply_score_delta(score, SCORE_RESCUE_PASSENGER);
        cout << " You treated the passenger. Passenger rescued! (+"
             << SCORE_RESCUE_PASSENGER << " score)\n";
    } else if (item_symbol == ENT_CAT_CARRIER) {
        if (current_floor != CAT_FLOOR || current_room != CAT_ROOM) {
            cout << " Invalid: the cat is not in this room (F3-R3).\n";
            return false;
        }
        if (objectives[OBJ_CAT_SECURED]) {
            cout << " Invalid: the cat is already secured.\n";
            return false;
        }
        objectives[OBJ_CAT_SECURED] = true;
        apply_score_delta(score, SCORE_SECURE_CAT);
        cout << " The cat is safe inside the carrier. Cat secured! (+"
             << SCORE_SECURE_CAT << " score)\n";
    } else if (item_symbol == ENT_CABINET_TRAIN_KEY) {
        if (current_floor != TRAIN_FLOOR || current_room != TRAIN_ROOM) {
            cout << " Invalid: the train is at the Boarding Platform (F5-R2).\n";
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED] ||
            !objectives[OBJ_LIFT2_ACTIVE]) {
            cout << " Invalid: the train cannot leave yet. Still needed:\n";
            if (!objectives[OBJ_PASSENGER_RESCUED]) { cout << "   - rescue the passenger\n"; }
            if (!objectives[OBJ_CAT_SECURED])       { cout << "   - secure the cat\n"; }
            if (!objectives[OBJ_LIFT2_ACTIVE])      { cout << "   - repair Lift 2 (Fuse + Lift Pass)\n"; }
            return false;
        }
        objectives[OBJ_TRAIN_PREPARED] = true;
        apply_score_delta(score, SCORE_PREPARE_TRAIN);
        objectives[OBJ_MISSION_WON] = true;
        apply_score_delta(score, SCORE_MISSION_VICTORY);
        cout << " The train is prepared and everyone is on board! (+"
             << SCORE_PREPARE_TRAIN << " +" << SCORE_MISSION_VICTORY << " score)\n";
    } else if (item_symbol == ENT_MASTER_KEY) {
        cout << " Invalid: the Master Key works by itself when you walk through the locked door.\n";
        return false;
    } else {
        cout << " Invalid: " << get_entity_name(item_symbol) << " cannot be used like that.\n";
        return false;
    }

    apply_resource_delta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handle_unlock_cabinet_command(const char* code, int current_floor, int current_room,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entity_count) {
    if (!has_item(room_entities[current_floor - 1][current_room - 1], entity_count,
                 ENT_CABINET_TRAIN_KEY)) {
        cout << " Invalid: there is no cabinet in this room.\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << " Invalid: the cabinet is already open. Collect the Train Key (C ^).\n";
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        cout << " Invalid: you have not found all three clue digits yet.\n";
        return false;
    }
    if (!verify_cabinet_code(code, objectives)) {
        cout << " Invalid: wrong code. The cabinet stays locked.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    apply_score_delta(score, SCORE_CABINET_UNLOCK);
    cout << " The cabinet clicks open! (+" << SCORE_CABINET_UNLOCK
         << " score) Collect the Train Key with: C ^\n";
    return true;
}

bool check_end_conditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    return objectives[OBJ_MISSION_WON] || energy <= 0 || time <= 0;
}

void print_help() {
    print_header("COMMANDS");
    cout << " M <floor> <room>  Move      (example: M 2 1  or  M F2-R1)\n";
    cout << " I                 Inspect the room (finds hidden clues)\n";
    cout << " C <symbol>        Collect   (example: C <)\n";
    cout << " U <symbol>        Use item  (example: U *)\n";
    cout << " K <code>          Enter the cabinet code (example: K 123)\n";
    cout << " B  Building map   O  Objectives   H  Help\n";
    cout << " S  Save   L  Load   Q  Save and quit (pause)\n";
}

// Prints every room we can reach directly from the current room
void show_exits(int player_floor, int player_room,
                const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    cout << " Exits: ";
    for (int tf = 1; tf <= NUM_FLOORS; tf++) {
        for (int tr = 1; tr <= ROOMS_PER_FLOOR; tr++) {
            char conn_type = CONN_NONE;
            if (is_directly_connected(player_floor, player_room, tf, tr, horizontal_conn, conn_type)) {
                cout << "F" << tf << "-R" << tr << " (" << get_connection_name(conn_type) << ")  ";
            }
        }
    }
    cout << "\n";
}

// Asks N (new game) or R (resume). Returns false if the input ended.
bool ask_new_or_resume(const char* save_file, int& player_floor, int& player_room,
                       int& energy, int& time, int& score,
                       char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                       bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                       char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char line[MAX_LINE_LEN];
    while (true) {
        cout << "\n Type N for a New game or R to Resume the saved game: ";
        if (!read_input_line(line, MAX_LINE_LEN)) {
            return false;
        }
        trim_whitespace(line);
        cout << line << "\n";

        if (line[0] == 'N' || line[0] == 'n') {
            return true;
        }
        if (line[0] == 'R' || line[0] == 'r') {
            if (load_game_state_from_file(save_file, player_floor, player_room, energy, time, score,
                                          inventory, inventory_count, objectives, emergency_trips_left,
                                          room_entities, entity_counts)) {
                cout << " Saved game loaded from " << save_file << ".\n";
            } else {
                cout << " No valid saved game was found. Starting a new game instead.\n";
            }
            return true;
        }
        cout << " Invalid choice. Please type N or R.\n";
    }
}

// Asks for the starting room until it is valid. Returns false if the input ended.
bool ask_start_room(int& player_floor, int& player_room,
                    const char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    char line[MAX_LINE_LEN];
    while (player_floor == 0) {
        render_ascii_building(0, 0);
        cout << "\n Choose your starting room (example: F1-R1 or 1 1): ";
        if (!read_input_line(line, MAX_LINE_LEN)) {
            return false;
        }
        trim_whitespace(line);
        cout << line << "\n";

        int f = 0;
        int r = 0;
        if (find_two_digits(line, f, r) && validate_starting_room(f, r, horizontal_conn)) {
            player_floor = f;
            player_room = r;
        } else {
            cout << " Invalid room. Use floor 1-5 and room 1-4, and pick a room from which\n";
            cout << " the whole building can be reached (F3-R2..R4 and F4-R3..R4 trap you).\n";
        }
    }
    return true;
}

// Handles the commands that change the game: M, I, C, U and K.
// Returns true only when the action really happened.
bool do_game_action(char command, char symbol, char* line, int arg_pos,
                    int& player_floor, int& player_room,
                    int& energy, int& time, int& score,
                    char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                    bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                    char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                    char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                    int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    int f = player_floor - 1;
    int r = player_room - 1;
    bool action_done = false;

    if (command == 'M') {
        int tf = 0;
        int tr = 0;
        if (!find_two_digits(line, tf, tr)) {
            cout << " Invalid: write the floor and the room, for example: M 2 1\n";
        } else {
            action_done = handle_move_command(tf, tr, player_floor, player_room, energy, time,
                                              horizontal_conn, inventory, inventory_count,
                                              emergency_trips_left, objectives[OBJ_LIFT2_ACTIVE]);
        }
    } else if (command == 'I') {
        action_done = handle_inspect_command(player_floor, player_room, energy, time,
                                             room_entities, entity_counts[f][r],
                                             objectives, score);
    } else if (command == 'C') {
        if (symbol == '\0') {
            cout << " Invalid: write the item symbol, for example: C <\n";
        } else {
            action_done = handle_collect_command(symbol, player_floor, player_room,
                                                 energy, time, score,
                                                 room_entities, entity_counts[f][r],
                                                 inventory, inventory_count, objectives);
            if (action_done && symbol == ENT_EMERGENCY_CARD) {
                emergency_trips_left = EMERGENCY_TRIPS;
                cout << " You can now make " << EMERGENCY_TRIPS
                     << " emergency trips on Lift 2.\n";
            }
        }
    } else if (command == 'U') {
        if (symbol == '\0') {
            cout << " Invalid: write the item symbol, for example: U *\n";
        } else {
            action_done = handle_use_command(symbol, player_floor, player_room,
                                             energy, time, score,
                                             inventory, inventory_count, objectives);
            if (action_done && symbol == ENT_MEDICAL_KIT) {
                remove_item(room_entities[f][r], entity_counts[f][r], ENT_PASSENGER);
            }
            if (action_done && symbol == ENT_CAT_CARRIER) {
                remove_item(room_entities[f][r], entity_counts[f][r], ENT_CAT);
            }
        }
    } else if (command == 'K') {
        action_done = handle_unlock_cabinet_command(&line[arg_pos], player_floor, player_room,
                                                    objectives, score,
                                                    room_entities, entity_counts[f][r]);
        if (action_done) {
            apply_resource_delta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        }
    }
    return action_done;
}

// Prints the final result and writes the report file
void finish_game(const char* summary_file, int energy, int time, int score,
                 bool objectives[NUM_OBJECTIVES],
                 const char* audit_action, const int* audit_energy,
                 const int* audit_time, const int* audit_score, int audit_count) {
    bool victory = objectives[OBJ_MISSION_WON];
    if (victory) {
        print_header("MISSION COMPLETE - THE LAST TRAIN HAS DEPARTED!");
    } else {
        objectives[OBJ_MISSION_FAILED] = true;
        print_header("MISSION FAILED");
        if (energy <= 0) {
            cout << " You ran out of Energy.\n";
        }
        if (time <= 0) {
            cout << " You ran out of Time.\n";
        }
    }
    cout << " Final score: " << score << " / " << MAX_SCORE << "\n";
    cout << " Energy left: " << energy << "   Time left: " << time << "\n";
    render_objectives_checklist(objectives);

    write_game_summary_report(summary_file, score, energy, time, objectives, victory);
    write_session_audit(summary_file, audit_action, audit_energy, audit_time, audit_score, audit_count);
    cout << "\n Report written to " << summary_file << ".\n";
}

void run_simulation(int& player_floor, int& player_room,
                    int& energy, int& time, int& score,
                    char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                    bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                    char horizontal_conn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                    char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                    int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    const char* save_file = "out/savegame.txt";
    const char* summary_file = "out/game_summary.txt";
    char line[MAX_LINE_LEN];            // the text the player types

    // the audit table is stored on the heap and deleted at the end
    char* audit_action = new char[MAX_AUDIT_ENTRIES];
    int* audit_energy = new int[MAX_AUDIT_ENTRIES];
    int* audit_time = new int[MAX_AUDIT_ENTRIES];
    int* audit_score = new int[MAX_AUDIT_ENTRIES];
    int audit_count = 0;

    // Step 1: new game or resume, then the starting room
    bool input_ok = ask_new_or_resume(save_file, player_floor, player_room, energy, time, score,
                                      inventory, inventory_count, objectives, emergency_trips_left,
                                      room_entities, entity_counts);
    if (input_ok) {
        if (player_floor != 0 && !validate_starting_room(player_floor, player_room, horizontal_conn)) {
            player_floor = 0;           // the room in the file was bad, so ask the player
        }
        input_ok = ask_start_room(player_floor, player_room, horizontal_conn);
    }

    if (input_ok) {
        clear_screen();
        print_header("MISSION START");
        cout << " Rescue the passenger and the cat, repair Lift 2, open the cabinet,\n";
        cout << " then use the Train Key at the Boarding Platform (F5-R2).\n";
        cout << " Type H at any time to see the list of commands.\n";
    }

    // Step 2: the game loop
    bool running = input_ok;
    bool game_over = false;
    while (running) {
        int f = player_floor - 1;
        int r = player_room - 1;

        render_dashboard(player_floor, player_room, energy, time, score,
                         inventory, inventory_count, emergency_trips_left);
        render_room_details(player_floor, player_room, room_entities, entity_counts[f][r]);
        show_exits(player_floor, player_room, horizontal_conn);

        cout << " Command (H = help) > ";
        if (!read_input_line(line, MAX_LINE_LEN)) {
            cout << "\n Input ended.\n";
            line[0] = 'Q';              // treat the end of input like "save and quit"
            line[1] = '\0';
        }
        trim_whitespace(line);
        cout << line << "\n";           // echo, so the log is readable when input comes from a file

        char command = line[0];
        if (command >= 'a' && command <= 'z') {
            command = command - 'a' + 'A';
        }

        int arg_pos = 0;
        if (command != '\0') {
            arg_pos = 1;
            while (line[arg_pos] == ' ') {
                arg_pos++;
            }
        }
        char symbol = line[arg_pos];    // used by C and U
        bool action_done = false;       // true only when a real game action succeeded

        if (command == 'M' || command == 'I' || command == 'C' || command == 'U' || command == 'K') {
            action_done = do_game_action(command, symbol, line, arg_pos,
                                         player_floor, player_room, energy, time, score,
                                         inventory, inventory_count, objectives, emergency_trips_left,
                                         horizontal_conn, room_entities, entity_counts);
        } else if (command == 'B') {
            render_ascii_building(player_floor, player_room);
        } else if (command == 'O') {
            render_objectives_checklist(objectives);
        } else if (command == 'H') {
            print_help();
        } else if (command == 'S') {
            if (save_game_state_to_file(save_file, player_floor, player_room, energy, time, score,
                                        inventory, inventory_count, objectives, emergency_trips_left,
                                        room_entities, entity_counts)) {
                cout << " Game saved to " << save_file << ".\n";
            } else {
                cout << " Error: could not write " << save_file << " (does the out folder exist?).\n";
            }
        } else if (command == 'L') {
            if (load_game_state_from_file(save_file, player_floor, player_room, energy, time, score,
                                          inventory, inventory_count, objectives, emergency_trips_left,
                                          room_entities, entity_counts)) {
                cout << " Saved game loaded from " << save_file << ".\n";
            } else {
                cout << " Error: " << save_file << " is missing or damaged. Nothing was changed.\n";
            }
        } else if (command == 'Q') {
            if (save_game_state_to_file(save_file, player_floor, player_room, energy, time, score,
                                        inventory, inventory_count, objectives, emergency_trips_left,
                                        room_entities, entity_counts)) {
                cout << " Game paused and saved to " << save_file
                     << ". Run the program again and type R to resume.\n";
            } else {
                cout << " Error: could not write " << save_file << ".\n";
            }
            running = false;
        } else {
            cout << " Invalid command. Type H to see the list of commands.\n";
        }

        if (action_done) {
            if (audit_count < MAX_AUDIT_ENTRIES) {
                audit_action[audit_count] = command;
                audit_energy[audit_count] = energy;
                audit_time[audit_count] = time;
                audit_score[audit_count] = score;
                audit_count++;
            }
            if (check_end_conditions(energy, time, objectives)) {
                game_over = true;
                running = false;
            }
        }
    }

    // Step 3: the end of the game
    if (game_over) {
        finish_game(summary_file, energy, time, score, objectives,
                    audit_action, audit_energy, audit_time, audit_score, audit_count);
    }

    delete[] audit_action;
    delete[] audit_energy;
    delete[] audit_time;
    delete[] audit_score;
}

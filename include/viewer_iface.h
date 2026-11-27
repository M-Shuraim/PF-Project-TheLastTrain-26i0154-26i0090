#ifndef VIEWER_IFACE_H
#define VIEWER_IFACE_H

#include "state.h"

// Terminal Visualization using primitive variables
void render_dashboard(int player_floor, int player_room, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                     int emergency_trips_left);

void render_room_details(int floor, int room,
                       const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entity_count);

void render_ascii_building(int player_floor, int player_room);
void render_objectives_checklist(const bool objectives[NUM_OBJECTIVES]);

#endif // VIEWER_IFACE_H

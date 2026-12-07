#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"

/*
    Your definitions, structures and function declarations go in this file.

    test_bldg.c needs struct Building and the three declarations below, so keep
    them, with these names and parameters. Everything else is yours to design.
*/

typedef enum {
  EMF,
  RADIO,
  TEMPERATURE,
  FINGERPRINTS,
  WRITING,
} Devices;

typedef struct {
  uint32_t magic;
  uint8_t version;
  uint8_t entry;
  uint16_t room_count;
  uint8_t emf;
  uint8_t radio;
  uint8_t temperature;
  uint8_t fingerprints;
  uint8_t writing;
  uint8_t res[3];
} Header;

typedef struct {
  uint32_t name[6];
  uint32_t connections;
} Room_Record;

typedef struct {
  int devices[5];
  EvidenceByte case_board;
} Van;

typedef struct {
  char name[24];
  int index;
  int connections[32];
  Van* van;
  int has_ghost;
  int hunter_count;
  EvidenceByte evidence;
} Room;

typedef struct {
  char name[24];
  Room* room;
  int turn_count;
  struct Recorder recorder;
  enum EvidenceType device;
  EvidenceByte evidence;
  int fear;
  int fear_limit;
  //Trail* trail;
} Hunter; 

typedef struct {
  enum GhostType type;
  Room* room;
  int turn_count;
  struct Recorder recorder;
} Ghost;

typedef struct Building{
  Room rooms[32];
  int entry;
  int room_count;
  Van van;
  Hunter **hunters;
  int hunter_capacity;
  int hunter_count;
  int active_hunters;
  Ghost ghost;
} Building;

typedef struct Game {
  int ghost_found;
  int active_hunters;
  int ghost_active;
}

//typedef struct{

//} Trail;


int  building_load(struct Building* building, const char* path);
void building_print(const struct Building* building);
void building_cleanup(struct Building* building);
int  hunter_load(struct Building* building, const char* path);
void init_game(struct Building* building);
void init_rooms(struct Building* building);
void init_recorders(struct Building* building);
void place_entities(struct Building* building);
void game_loop(struct Building* building);
// game funcs
void room_enter(struct Building* building, void* entity);
void room_leave(struct Building* building, void* entity);
void room_haunt(struct Building* building, void* entity);
void room_read(struct Building* building, void* entity);
void room_found(struct Building* building, void* entity);
void room_report(struct Building* building, void* entity);
void room_checkout(struct Building* building, void* entity);
void room_return(struct Building* building, void* entity);
void room_exit(struct Building* building, void* entity);
void ghost_turn(struct Building* building);
void hunter_turn(struct Building* building);
void van_actions(struct Building* building);

#endif

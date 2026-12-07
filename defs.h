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

typedef struct Van{
  int devices[5];
  EvidenceByte case_board;
} Van;

typedef struct Room{
  char name[24];
  int index;
  int connections[32];
  Van* van;
  int has_ghost;
  int hunter_count;
  EvidenceByte evidence;
} Room;

typedef struct Hunter{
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

typedef struct Ghost{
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
void room_enter(struct Room* room, void* entity, int type, int on_trail);
void room_leave(struct Room* room, void* entity, int type);
void room_haunt(struct Room* room, struct Ghost* ghost);
void room_read(struct Room* room, struct Hunter* hunter);
void room_found(struct Room* room, struct Hunter* hunter);
void room_report(struct Room* room, struct Hunter* hunter);
void room_checkout(struct Room* room, struct Hunter* hunter);
void room_return(struct Room* room, struct Hunter* hunter);
void room_exit(struct Room* room, void* entity, int type);
void ghost_turn(struct Building* building);
void hunter_turn(struct Building* building, struct Hunter* hunter);
void van_actions(struct Building* building, struct Hunter* hunter);
// helper func
int count_evidence(EvidenceByte evidence);

#endif

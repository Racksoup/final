#include "defs.h"
#include <string.h>
#include <stdlib.h>

/* A starting point: change this file however you like. */
int main(int argc, char* argv[])
{
    struct Config config;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

    // TODO: load the building, then the crew, then place the ghost.
    Building building;
    building_load(&building, config.building);
    hunter_load(&building, config.crew);
    init_game(&building);
    // TODO: run the drill: sequential, or threaded with --threaded.
    game_loop(&building);
    // TODO: print the results.
    building_print(&building);
    // TODO: clean up the building.
    building_cleanup(&building);
    return 0;
}

int building_load(Building* b, const char* path) {
    // -*- Read File -*-
    FILE* fp = fopen(path, "rf");
    if (fp == NULL) {
      perror("fopen");
      return C_ERR_IO;
    }

    // -*- Make Header -*-
    Header header;
    if (fread(&header, sizeof(header), 1, fp) !=1) {
      fprintf(stderr, "Header read failed\n");
      fclose(fp);
      return C_ERR_IO;
    }
    if (memcmp(&header.magic, "BLDG", 4) != 0) {
      return C_ERR_BAD_INPUT;
    }
    if (header.room_count < 1 || header.room_count > BLDG_MAX_ROOMS ||
        header.entry > header.room_count) {
      return C_ERR_BAD_INPUT;
    }
    // -*- Make Building, Van -*-
    b->entry = header.entry;
    b->room_count = header.room_count;
    Van van;
    van.devices[EMF] = header.emf;
    van.devices[RADIO] = header.radio;
    van.devices[TEMPERATURE] = header.temperature;
    van.devices[FINGERPRINTS] = header.fingerprints;
    van.devices[WRITING] = header.writing;
    b->van = van;
    //printf("entry: %u, roomcount: %u, emf: %u, radio: %u, temp: %u, fingerprints: %u, writing: %u\n", b->entry, b->room_count, b->van.devices[0], b->van.devices[1], b->van.devices[2], b->van.devices[3], b->van.devices[4]);
    // -*- Make Rooms -*-
    Room_Record room_records[b->room_count];
    for (int i=0; i<b->room_count; i++) {
      if (fread(&room_records[i], 28, 1, fp) !=1) {
        fprintf(stderr, "Room read failed\n");
        fclose(fp);
        return C_ERR_IO;
      }
    }
    //printf("room: %.24s, connections: %u\n", (char *)room_records[1].name, room_records[1].connections);
    for (int i=0; i<b->room_count; i++) {
      strcpy(b->rooms[i].name, (char *)room_records[i].name);
      for (int j=0; j<BLDG_MAX_ROOMS; j++) {
        int bit = (room_records[i].connections >> j) & 1;
        b->rooms[i].connections[j] = (int)bit;
        //if (i==0) {
          //printf("%d: %d\n", j, (int)bit);
        //}
      }
    }
    fclose(fp);
    return C_OK;
}

int hunter_load(struct Building* b, const char* path) {
    // -*- Read File -*-
    FILE* fp = fopen(path, "rf");
    if (fp == NULL) {
      perror("fopen");
      return C_ERR_IO;
    }

    // -*- Load Hunters -*-
    b->hunter_capacity = 2;
    b->hunter_count = 0;
    b->hunters = malloc(b->hunter_capacity * sizeof(Hunter *));
    if (b->hunters == NULL) {
      return C_ERR_ALLOC;
    }
    uint8_t hunter_record[24];
    while (fread(&hunter_record, sizeof(hunter_record), 1, fp)) {
      b->hunters[b->hunter_count] = malloc(sizeof(Hunter));
      if (b->hunters[b->hunter_count] == NULL) {
        fclose(fp);
        return C_ERR_ALLOC;
      }
      memcpy(b->hunters[b->hunter_count]->name, hunter_record, sizeof(hunter_record));
      printf("%s\n", b->hunters[b->hunter_count]->name);
      b->hunter_count++;
      
      if (b->hunter_count == b->hunter_capacity) {
        int new_capacity = b->hunter_capacity *2;
        Hunter **temp = malloc(new_capacity * sizeof(Hunter *));
        if (temp == NULL) {
          return C_ERR_ALLOC;
        }
        for (int i=0; i < b->hunter_count; i++) {
          temp[i] = b->hunters[i];
        }
        free(b->hunters);
        b->hunters = temp;
        b->hunter_capacity = new_capacity;
      }
    }
    fclose(fp);
    return C_OK;
}

void building_print(const struct Building* b) {
  printf("Building: %d rooms, entry: %s\n", b->room_count, b->rooms[b->entry].name);
  for (int i=0; i<b->room_count; i++) {
    // calculate size of string first
    int size = 1;
    const Room *curr = &b->rooms[i];
    for (int j=0; j<b->room_count; j++) {
      if (curr->connections[j] == 1) {
        size += strlen(b->rooms[j].name) +2; // 2 for the comma and space
      }
    }
    // concatenate string
    char room_names[size];
    room_names[0] = '\0';
    for (int j=0; j<b->room_count; j++) {
      if (curr->connections[j] == 1) {
        strcat(room_names, b->rooms[j].name);
        strcat(room_names, ", ");
      }
    }
    room_names[strlen(room_names) -2] = '\0'; // remove last comma
    printf("[%d] %s -> %s\n", i, b->rooms[i].name, room_names);
  }
}

void building_cleanup(struct Building* b) {
  // clean hunters
  for (int i=0; i < b->hunter_count; i++) {
    free(b->hunters[i]);
  }
  free(b->hunters);
  b->hunters = NULL;
  b->hunter_count = 0;
  b->hunter_capacity = 0;
}

void place_entities(struct Building* b) {
  Room* entry = &b->rooms[b->entry];
  // -*- init hunters -*-
  for (int i=0; i<b->hunter_count; i++) {
    b->hunters[i]->room = &b->rooms[b->entry];
    b->hunters[i]->evidence = EV_NONE;
    b->hunters[i]->fear = 0;
    b->hunters[i]->turn_count = 200;
    b->rooms[b->entry].hunter_count++;
    b->active_hunters++;
    record_event(&b->hunters[i]->recorder, REC_INIT, b->hunters[i]->room->index, 0);
  }
  // -*- init ghost -*-
  b->ghost.type = ghost_random();
  // set ghost room to random room
  b->ghost.room = &b->rooms[tools_rand_int(0, b->room_count)];
  b->ghost.room->has_ghost = 1;
  b->ghost.turn_count = 200;
  record_event(&b->ghost.recorder, REC_INIT, b->ghost.room->index, b->ghost.type);
}

void init_rooms(struct Building* b) {
  for (int i=0; i<b->room_count; i++) {
    b->rooms[i].hunter_count = 0;
    b->rooms[i].has_ghost = 0;
    b->rooms[i].evidence = EV_NONE;
  }
}

void init_recorders(struct Building* b) {
  //hunters
  for (int i=0; i<b->hunter_count; i++) {
    recorder_open(&b->hunters[i]->recorder, ENTITY_HUNTER, i); // index for hunters
  }
  //ghost
  recorder_open(&b->ghost.recorder, ENTITY_GHOST, 0); // 0 for ghosts
}

void init_game(struct Building* b) {
  init_rooms(b);
  init_recorders(b);
  // -*- init van -*-
  b->van.case_board = EV_NONE;
  place_entities(b);
}

void game_loop(struct Building* b) {
  // ghost 
  // then hunters 
  // when hunters return to the van they 
  //    get a new device
  //    leave current evidence
  //    game end check
  // default game end check happens every round if no entities are in the building

  // -- how the game works --
  // every round the all hunters move and the ghost may move or haunt 
  //          ghosts can't move if a hunter is in the room
  // fear -> leave(e) -> check at van, report, solved(e), swap
  // not at van -> holding device, search, move(trail or next)
  // if a hunter isn't holding a device it's at the van waiting for one to be availabe
  // hunters keep their device and evidence if they leave
  // hunter reaching entry clears a trail
  // ghosts do one of idle, haunt, move
  // ghost leaves when turn budget is done (dawn)
  // dawn? haunt? move? hunter here?
  // 
  while(count_evidence(b->van.case_board) <3 || b->active_hunters >0) {
    ghost_turn(b);
    for (int i=0; i<b->hunter_count; i++) {
      hunter_turn(b, b->hunters[i]);
    }
  }
}

int count_evidence(EvidenceByte evidence) {
  int count =0;
  for (int i=0; i<8; i++) {
    if (evidence & (1<<i)) {
      count++;
    }
  }
  return count;
}

void room_enter(struct Room* r, void* entity, int type, int on_trail) {
  if (type == ENTITY_GHOST) {
    Ghost* g = entity;
    g->room = r;
    r->has_ghost =1;
    record_event(&g->recorder, REC_ENTER, r->index, 0);
  }
  if (type == ENTITY_HUNTER) {
    Hunter* h = entity;
    h->room = r;
    r->hunter_count++;
    record_event(&h->recorder, REC_ENTER, r->index, on_trail);
  }
}

void room_leave(struct Room* r, void* entity, int type) {
  if (type == ENTITY_GHOST) {
    Ghost* g = entity;
    r->has_ghost =0;
    record_event(&g->recorder, REC_LEAVE, r->index, 0);
  }
  if (type == ENTITY_HUNTER) {
    Hunter* h = entity;
    r->hunter_count--;
    record_event(&h->recorder, REC_LEAVE, r->index, 0);
  }
}

void room_haunt(struct Ghost* g) {
  // use random 1-5 evidence, only keep it if it is one of 3 ghost evidences
  EvidenceByte rand_ev;
  do {
    rand_ev = 1 << tools_rand_int(0,5);
  } while (!(g->type & rand_ev));
  g->room->evidence |= rand_ev;
  record_event(&g->recorder, REC_HAUNT, g->room->index, rand_ev);
}

void room_read(struct Room* r, struct Hunter* h) {

}

void room_found(struct Room* r, struct Hunter* h) {

}

void room_report(struct Room* r, struct Hunter* h) {

}

void room_checkout(struct Room* j, struct Hunter* h) {

}

void room_return(struct Room* r, struct Hunter* h) {

}

void room_exit(struct Room* r, void* entity, int type) {
  if (type == ENTITY_GHOST) {

  }
  if (type == ENTITY_HUNTER) {

  }
}

void ghost_turn(struct Building* b) {

}

void hunter_turn(struct Building* b, struct Hunter* h) {

}

void van_actions(struct Building* b, struct Hunter* h) {

}

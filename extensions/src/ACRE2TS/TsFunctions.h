#pragma once

#include "teamspeak/public_errors.h"
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_rare_definitions.h"
#include "ts3_functions.h"

#include "TsCallbacks.h"

// TeamSpeak client IDs are scoped to one server connection.
uint64 treServer();
inline bool servesTab(uint64 tab) { return tab != 0 && tab == treServer(); }
// Moves TRE to this server tab, also while the game is connected (the game reconnects by itself). False if the tab is
// not on a server.
bool useTab(uint64 tab);

/* Metadata tags */
#define START_DATA "<ACRE>"
#define END_DATA "</ACRE>"

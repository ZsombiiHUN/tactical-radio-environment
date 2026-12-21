#pragma once

#include "teamspeak/public_errors.h"
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_rare_definitions.h"
#include "ts3_functions.h"

#include "TsCallbacks.h"

// TeamSpeak client IDs are scoped to one server connection.
uint64 treServer();
inline bool servesTab(uint64 tab) { return tab != 0 && tab == treServer(); }

/* Metadata tags */
#define START_DATA "<ACRE>"
#define END_DATA "</ACRE>"

#pragma once

// The game's side is the same for every voice app, so only one can serve it at a time.
// Test builds can set ACRE_PIPE_SUFFIX so they never meet a real game or voice app.
#ifndef ACRE_PIPE_SUFFIX
#define ACRE_PIPE_SUFFIX ""
#endif

#define FROM_PIPENAME   "\\\\.\\pipe\\tre_comm_pipe_fromTS" ACRE_PIPE_SUFFIX
#define TO_PIPENAME     "\\\\.\\pipe\\tre_comm_pipe_toTS" ACRE_PIPE_SUFFIX

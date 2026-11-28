// Test fixtures taken from tools/sample_data.py and signlayout.py, so the
// firmware is checked against what the Python original parses, and against
// how it draws a message. Nothing regenerates this file: edit it by hand.
#pragma once
#include <cstdint>

static const int64_t FIXTURE_NOW = 1795467000LL;
static const char NORTHBOUND_JSON[] = "{\"version\": \"10.2.1.42\", \"stopEvents\": [{\"location\": {\"id\": \"206530\", \"name\": \"Pacific Hwy opp Crows Nest Station, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206530\", \"platform\": \"X1\", \"platformName\": \"Pacific Hwy opp Crows Nest Station\"}}, \"departureTimePlanned\": \"2026-11-23T20:50:00Z\", \"transportation\": {\"number\": \"144\", \"disassembledName\": \"144\", \"destination\": {\"name\": \"Chatswood\"}}, \"isRealtimeControlled\": true, \"departureTimeEstimated\": \"2026-11-23T20:50:20Z\"}, {\"location\": {\"id\": \"206530\", \"name\": \"Pacific Hwy opp Crows Nest Station, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206530\", \"platform\": \"X1\", \"platformName\": \"Pacific Hwy opp Crows Nest Station\"}}, \"departureTimePlanned\": \"2026-11-23T20:53:00Z\", \"transportation\": {\"number\": \"290\", \"disassembledName\": \"290\", \"destination\": {\"name\": \"Epping\"}}, \"isRealtimeControlled\": true, \"departureTimeEstimated\": \"2026-11-23T20:55:20Z\"}, {\"location\": {\"id\": \"206530\", \"name\": \"Pacific Hwy opp Crows Nest Station, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206530\", \"platform\": \"X1\", \"platformName\": \"Pacific Hwy opp Crows Nest Station\"}}, \"departureTimePlanned\": \"2026-11-23T21:01:00Z\", \"transportation\": {\"number\": \"252\", \"disassembledName\": \"252\", \"destination\": {\"name\": \"Gladesville\"}}}, {\"location\": {\"id\": \"206530\", \"name\": \"Pacific Hwy opp Crows Nest Station, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206530\", \"platform\": \"X1\", \"platformName\": \"Pacific Hwy opp Crows Nest Station\"}}, \"departureTimePlanned\": \"2026-11-23T21:08:00Z\", \"transportation\": {\"number\": \"144\", \"disassembledName\": \"144\", \"destination\": {\"name\": \"Chatswood\"}}, \"isRealtimeControlled\": true, \"departureTimeEstimated\": \"2026-11-23T21:08:00Z\"}]}";
static const char SOUTHBOUND_JSON[] = "{\"version\": \"10.2.1.42\", \"stopEvents\": [{\"location\": {\"id\": \"206515\", \"name\": \"Crows Nest Station, Pacific Hwy, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206515\", \"platform\": \"X1\", \"platformName\": \"Crows Nest Station, Pacific Hwy\"}}, \"departureTimePlanned\": \"2026-11-23T20:56:00Z\", \"transportation\": {\"number\": \"290\", \"disassembledName\": \"290\", \"destination\": {\"name\": \"City Sussex St\"}}, \"isRealtimeControlled\": true, \"departureTimeEstimated\": \"2026-11-23T20:55:10Z\"}, {\"location\": {\"id\": \"206515\", \"name\": \"Crows Nest Station, Pacific Hwy, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206515\", \"platform\": \"X1\", \"platformName\": \"Crows Nest Station, Pacific Hwy\"}}, \"departureTimePlanned\": \"2026-11-23T20:59:00Z\", \"transportation\": {\"number\": \"144\", \"disassembledName\": \"144\", \"destination\": {\"name\": \"Manly\"}}, \"isCancelled\": true, \"realtimeStatus\": [\"CANCELLED\"]}, {\"location\": {\"id\": \"206515\", \"name\": \"Crows Nest Station, Pacific Hwy, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206515\", \"platform\": \"X1\", \"platformName\": \"Crows Nest Station, Pacific Hwy\"}}, \"departureTimePlanned\": \"2026-11-23T21:04:00Z\", \"transportation\": {\"number\": \"287\", \"disassembledName\": \"287\", \"destination\": {\"name\": \"Milsons Point\"}}, \"isRealtimeControlled\": true, \"departureTimeEstimated\": \"2026-11-23T21:04:30Z\"}, {\"location\": {\"id\": \"206515\", \"name\": \"Crows Nest Station, Pacific Hwy, Crows Nest\", \"type\": \"platform\", \"properties\": {\"stopId\": \"206515\", \"platform\": \"X1\", \"platformName\": \"Crows Nest Station, Pacific Hwy\"}}, \"departureTimePlanned\": \"2026-11-23T22:05:00Z\", \"transportation\": {\"number\": \"254\", \"disassembledName\": \"254\", \"destination\": {\"name\": \"McMahons Point\"}}}]}";

// One character per LED, as COLOR_CODES in signlayout.h.

static const char *const EXPECTED_MESSAGE[32] = {
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "...............................n...n..nnn........nnnn..n...n..nnnn.......nnnn...nnn..nnnnn..nnn.................................",
    "...............................n...n.n...n.......n...n.n...n.n...........n...n.n...n...n...n...n................................",
    "...............................nn..n.n...n.......n...n.n...n.n...........n...n.n...n...n...n...n................................",
    "...............................n.n.n.n...n.......nnnn..n...n..nnn........n...n.nnnnn...n...nnnnn................................",
    "...............................n..nn.n...n.......n...n.n...n.....n.......n...n.n...n...n...n...n................................",
    "...............................n...n.n...n.......n...n.n...n.....n.......n...n.n...n...n...n...n................................",
    "...............................n...n..nnn........nnnn...nnn..nnnn........nnnn..n...n...n...n...n................................",
    "................................................................................................................................",
    "........................................nnnn..nnnnn.nnnnn.nnnn..n...n..nnn..n...n..nnn..........................................",
    "........................................n...n.n.......n...n...n.n...n...n...n...n.n...n.........................................",
    "........................................n...n.n.......n...n...n..n.n....n...nn..n.n.............................................",
    "........................................nnnn..nnnn....n...nnnn....n.....n...n.n.n.n.nnn.........................................",
    "........................................n.n...n.......n...n.n.....n.....n...n..nn.n...n.........................................",
    "........................................n..n..n.......n...n..n....n.....n...n...n.n...n.........................................",
    "........................................n...n.nnnnn...n...n...n...n....nnn..n...n..nnnn.........................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
    "................................................................................................................................",
};

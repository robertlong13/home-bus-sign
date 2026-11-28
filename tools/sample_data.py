# Sample departure_mon responses for tests and the preview, shaped like the
# real Transport NSW rapidJSON output (field names checked against live data
# for these two stops on 2026-11-23). Times are made up.

import busdata

# 7:50 am Tuesday 24 Nov 2026 in Sydney (AEDT, UTC+11)
NOW = busdata.epoch(2026, 11, 23, 20, 50, 0)


def _iso(t):
    y, m, d = busdata.civil_from_days(t // 86400)
    s = t % 86400
    return "%04d-%02d-%02dT%02d:%02d:%02dZ" % (y, m, d, s // 3600,
                                                s // 60 % 60, s % 60)


def event(stop_name, stop_id, route, dest, planned_min, late_sec=None,
          cancelled=False):
    planned = NOW + planned_min * 60
    e = {
        "location": {
            "id": stop_id, "name": stop_name, "type": "platform",
            "properties": {"stopId": stop_id, "platform": "X1",
                           "platformName": stop_name.split(",")[0]},
        },
        "departureTimePlanned": _iso(planned),
        "transportation": {
            "number": route, "disassembledName": route,
            "destination": {"name": dest},
        },
    }
    if late_sec is not None:
        e["isRealtimeControlled"] = True
        e["departureTimeEstimated"] = _iso(planned + late_sec)
    if cancelled:
        e["isCancelled"] = True
        e["realtimeStatus"] = ["CANCELLED"]
    return e


NORTHBOUND = "Pacific Hwy opp Crows Nest Station, Crows Nest"
SOUTHBOUND = "Crows Nest Station, Pacific Hwy, Crows Nest"


def northbound():
    return {"version": "10.2.1.42", "stopEvents": [
        event(NORTHBOUND, "206530", "144", "Chatswood", 0, late_sec=20),
        event(NORTHBOUND, "206530", "290", "Epping", 3, late_sec=140),
        event(NORTHBOUND, "206530", "252", "Gladesville", 11),
        event(NORTHBOUND, "206530", "144", "Chatswood", 18, late_sec=0),
    ]}


def southbound():
    return {"version": "10.2.1.42", "stopEvents": [
        event(SOUTHBOUND, "206515", "290", "City Sussex St", 6, late_sec=-50),
        event(SOUTHBOUND, "206515", "144", "Manly", 9, cancelled=True),
        event(SOUTHBOUND, "206515", "287", "Milsons Point", 14, late_sec=30),
        event(SOUTHBOUND, "206515", "254", "McMahons Point", 75),
    ]}

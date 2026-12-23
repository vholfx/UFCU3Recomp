#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace ufc3_history {

struct Position {
  int code = -1;
  std::string_view name;
};

// Three-character position family at fighter +22072. Position List IDs are a separate namespace.
inline std::string_view PositionName(int code, std::string_view tag) {
  if (code == 0 || code == 1) return "Standing";
  if (code < 100 || code > 253) return {};
  static constexpr std::pair<std::string_view, std::string_view> names[] = {
      {"B02", "Double Underhook"}, {"B03", "Double Underhook Cage"}, {"B04", "Muay Thai Clinch"},
      {"B05", "Muay Thai Clinch Cage"}, {"B06", "Single Collar Tie"}, {"B07", "Single Collar Tie Cage"},
      {"B10", "Over/Under Hook"}, {"B11", "Over/Under Hook Cage"}, {"B14", "Body Lock"},
      {"B15", "Body Lock Cage"}, {"B16", "Back Clinch"}, {"B17", "Back Clinch Cage"},
      {"B31", "Double Leg Clinch Cage"}, {"B33", "Single Leg Clinch Cage"},
      {"C05", "Open Guard"}, {"C06", "Open Guard Rocked"}, {"C07", "Open Guard Clinch"},
      {"C08", "Open Guard Cage"}, {"D05", "Rubber Guard"}, {"G05", "Half Guard"},
      {"G06", "Half Guard Rocked"}, {"G07", "Half Guard Clinch"}, {"G08", "Half Guard Cage"},
      {"H05", "Butterfly Guard"}, {"I05", "Mount"}, {"I06", "Mount Rocked"}, {"I07", "Mount Clinch"},
      {"J05", "Side Control"}, {"J06", "Side Control Rocked"}, {"J10", "Salaverry"},
      {"K05", "North/South"}, {"L05", "Back Mount"}, {"L06", "Back Mount Rocked"},
      {"L15", "Back Mount Face Up"}, {"L20", "Body Triangle"}, {"M05", "Sprawl"},
      {"M06", "Sprawl Rocked"}, {"M10", "Back Side Control"}, {"M11", "Back Side Control Rocked"},
      {"M15", "Crucifix"}};
  for (auto [key, name] : names)
    if (tag == key) return name;
  return {};
}

struct Fighter {
  int id{};
  Position current, previous;
  std::string_view role;
  std::array<std::string, 5> moves;
  std::string held;

  void Observe(Position next) {
    if (next.code < 0) return;
    if (current.code != next.code) {
      if (current.code >= 100 || next.code >= 100) held.clear();
      previous = current;
    }
    current = next;
  }

  void Push(std::string name) {
    std::move_backward(moves.begin(), moves.end() - 1, moves.end());
    moves.front() = std::move(name);
  }

  void Motion(std::string_view clip, bool primary, unsigned variant) {
    if (clip.size() != 5) return;
    // Variant 10 is the initiator's lead-in. The later paired clip plays on both fighters.
    if (!primary && variant == 10 && current.code >= 100) {
      if (clip == "HR220") Push("Pull guard");
      else if (clip == "HB202") Push("Break head control");
      else if (clip == "HA220" || clip == "HA221") Push("Pull head down");
      else if (clip == "HB224" || clip == "HB225") Push("Feet on hips");
      else Push("Transition " + std::string(clip));
      return;
    }
    // Holds enter on 2, loop on 0 and release on 1. Never count a loop as a second action.
    if (clip == "AK300" || clip == "HB060" || clip == "HA070" || clip == "HB065" ||
        clip == "HA081" || clip == "HA080" || clip == "HA062" || clip == "HA063" ||
        (clip == "HA010" && role == "Top")) {
      if (variant == 1) {
        if (held == clip) held.clear();
        return;
      }
      if (held == clip || (variant != 0 && variant != 2)) return;
      held = clip;
      if (clip == "AK300") Push("Guard");
      else if (clip == "HB060" || clip == "HA070") Push("Guard clinch");
      else if (clip == "HA062" || clip == "HA063") Push("Cover");
      else if (clip == "HA010") Push("Posture up");
      else Push("Close guard");
      return;
    }
    if (variant != 0) return;  // Contact follow-throughs can restart the same strike.
    if (primary && (clip == "HB000" || clip == "HA000")) held.clear();
    if (primary && clip.starts_with("AA10")) Push("Takedown attempt");
    else if (primary && clip == "AA251") Push("Takedown defense");
    else if (clip[0] >= '0' && clip[0] <= '9') {
      // Standing strikes leave secondary copies during blends. Clinch and ground punches use that layer.
      if (!primary && current.code < 100) return;
      if (current.code < 100) held.clear();
      if (clip == "00000") Push("Jab");
      else if (clip == "00100") Push("Straight");
      else if (clip == "00110" || clip == "00147" || clip == "00123") Push("Overhand");
      else if (clip == "00804") Push("Leg kick");
      else if (clip.starts_with("002") || clip == "28001" || clip == "28004" ||
               clip == "28041" || clip == "28044" || clip == "28501" || clip == "28504") Push("Body punch");
      else if (clip.starts_with("000") || clip.starts_with("001")) Push("Punch " + std::string(clip));
      else if (clip == "28000" || clip == "28003" || clip == "28040" || clip == "28043" ||
               clip == "28006" || clip == "28007" || clip == "28051" || clip == "28052" ||
               clip == "28500" || clip == "28503" || clip == "28550" || clip == "28553" ||
               clip == "28100" || clip == "28102" || clip == "28140" || clip == "28142") Push("Guard punch");
      else if (clip == "40000") Push("Diving hammerfist");
      else if (clip == "40109") Push("Stomp");
      else if (clip == "40004" || clip == "40104") Push("Kick");
      else if (clip == "40009" || clip == "40111" || clip == "40010") Push("Punch down");
      else Push("Strike " + std::string(clip));
    }
  }
};

struct Snapshot {
  std::array<Fighter, 2> fighters{};  // Match order, red then blue.
};

struct History : Snapshot {
  uint32_t match{}, round{};
  std::array<uint32_t, 2> players{};
  float tick{};
  bool live{};

  void Update(uint32_t m, uint32_t r, float now, bool paused, std::array<uint32_t, 2> addresses,
              std::array<int, 2> ids, std::array<Position, 2> positions, std::array<int, 2> sides) {
    if (m != match || r != round || addresses != players || tick > now ||
        ids[0] != fighters[0].id || ids[1] != fighters[1].id) fighters = {};
    match = m;
    round = r;
    players = addresses;
    tick = now;
    live = !paused;
    if (paused) return;
    auto ground = [](int code) { return code >= 200 && code <= 253; };
    bool roles = ground(positions[0].code) && ground(positions[1].code) && (sides[0] >= 0) != (sides[1] >= 0);
    for (int i : {0, 1}) {
      fighters[i].id = ids[i];
      fighters[i].Observe(positions[i]);
      fighters[i].role = roles ? (sides[i] >= 0 ? "Bottom" : "Top") : "";
    }
  }
};

Snapshot Read();
}  // namespace ufc3_history

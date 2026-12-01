#include "race/street_line.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <queue>
#include <string_view>

namespace race {
namespace {

constexpr double kMphToMps = 0.44704;
constexpr float kOneWayMultiplier = 999.0f;
constexpr float kTurnDelaySeconds = 20.0f;
// Sharp-turn threshold (~35 degrees): cos(35 deg) ~= 0.819152.
constexpr float kSharpTurnCos = 0.819152f;

float road_speed_mps(std::string_view rt) {
  if (rt == "freeway") return float(75.0 * kMphToMps);
  if (rt == "a") return float(60.0 * kMphToMps);
  if (rt == "b") return float(40.0 * kMphToMps);
  if (rt == "dirt") return float(35.0 * kMphToMps);
  return float(1.0 * kMphToMps);
}

struct Edge {
  uint32_t id = 0;
  uint32_t to = 0;
  float cost = 0.0f;  // travel time in seconds
  float dx = 0.0f;    // unit horizontal direction
  float dz = 1.0f;
};

struct Graph {
  std::vector<std::vector<Edge>> out;
  std::vector<uint32_t> edge_to;
  std::vector<float> edge_dx, edge_dz;
  std::vector<uint8_t> on_way;
  std::vector<uint8_t> ignore_turn;
  std::vector<float> node_hw;
  std::vector<float> node_grip;
};

float road_half_width_m(std::string_view rt, float fallback) {
  if (rt == "freeway") return 6.5f;
  if (rt == "a") return 4.5f;
  if (rt == "b") return 3.5f;
  if (rt == "dirt") return 3.0f;
  return fallback;
}

float road_surface_grip(std::string_view rt) { return (rt == "dirt") ? 0.68f : 1.0f; }

Graph build_graph(const traffic::NavMap& nav, float default_hw) {
  Graph g;
  g.out.resize(nav.nodes.size());
  g.on_way.assign(nav.nodes.size(), 0);
  g.ignore_turn.assign(nav.nodes.size(), 0);
  g.node_hw.assign(nav.nodes.size(), default_hw);
  g.node_grip.assign(nav.nodes.size(), 1.0f);
  for (uint32_t i = 0; i < nav.nodes.size(); ++i) {
    if (nav.node_tag(i, "ignore_turn_flags") == "true") g.ignore_turn[i] = 1;
  }
  auto add_edge = [&](uint32_t u, uint32_t v, float cost, float dx, float dz) {
    const uint32_t eid = uint32_t(g.edge_to.size());
    g.edge_to.push_back(v);
    g.edge_dx.push_back(dx);
    g.edge_dz.push_back(dz);
    g.out[u].push_back({eid, v, cost, dx, dz});
  };
  for (uint32_t w = 0; w < nav.ways.size(); ++w) {
    // Skip non-road ways (map outlines / untagged splines with empty or "none" road_type).
    const std::string_view rt = nav.way_tag(w, "road_type");
    if (rt.empty() || rt == "none") continue;
    const bool oneway = nav.way_tag(w, "oneway") == "true";
    const float speed = road_speed_mps(rt);
    const float hw = road_half_width_m(rt, default_hw);
    const float grip = road_surface_grip(rt);
    const uint32_t n = nav.ways[w].node_count;
    for (uint32_t k = 0; k + 1 < n; ++k) {
      const uint32_t a = nav.way_node(w, k), b = nav.way_node(w, k + 1);
      if (a >= nav.nodes.size() || b >= nav.nodes.size() || a == b) continue;
      const auto& p = nav.nodes[a];
      const auto& q = nav.nodes[b];
      const float vx = q.x - p.x, vz = q.z - p.z;
      const float len = std::hypot(vx, vz);
      const float ux = len > 1e-4f ? (vx / len) : 0.0f;
      const float uz = len > 1e-4f ? (vz / len) : 1.0f;
      const float time_s = std::max(1e-4f, len / speed);
      add_edge(a, b, time_s, ux, uz);
      add_edge(b, a, oneway ? (time_s * kOneWayMultiplier) : time_s, -ux, -uz);
      if (!g.on_way[a] || hw < g.node_hw[a]) g.node_hw[a] = hw;
      if (!g.on_way[b] || hw < g.node_hw[b]) g.node_hw[b] = hw;
      if (!g.on_way[a] || grip < g.node_grip[a]) g.node_grip[a] = grip;
      if (!g.on_way[b] || grip < g.node_grip[b]) g.node_grip[b] = grip;
      g.on_way[a] = g.on_way[b] = 1;
    }
  }
  return g;
}

uint32_t nearest_node(const traffic::NavMap& nav, const Graph& g, double x, double z, double& dist) {
  uint32_t best = std::numeric_limits<uint32_t>::max();
  double bd = 1e30;
  for (uint32_t i = 0; i < nav.nodes.size(); ++i) {
    if (!g.on_way[i]) continue;
    const double d = std::hypot(nav.nodes[i].x - x, nav.nodes[i].z - z);
    if (d < bd) bd = d, best = i;
  }
  dist = bd;
  return best;
}

// Edge-state Dijkstra from a to b with TurnDelaySeconds=20.0 on sharp turns (> ~35 deg)
// and OneWayMultiplier=999.0 on one-way edges.
// When b is out of reach, `reached` (if given) holds every node's best cost
// from a (infinite when unreachable): the whole component was searched.
std::vector<uint32_t> shortest(const Graph& g, uint32_t a, uint32_t b, std::vector<float>* reached = nullptr) {
  if (a == b) return {a};
  const uint32_t n_edges = uint32_t(g.edge_to.size());
  const uint32_t kStartState = n_edges;
  const size_t n_states = size_t(n_edges) + 1;
  const float kInf = std::numeric_limits<float>::infinity();
  std::vector<float> dist(n_states, kInf);
  std::vector<uint32_t> prev(n_states, std::numeric_limits<uint32_t>::max());
  std::vector<float> node_dist;
  if (reached) node_dist.assign(g.out.size(), kInf);
  using Q = std::pair<float, uint32_t>;
  std::priority_queue<Q, std::vector<Q>, std::greater<Q>> q;
  dist[kStartState] = 0.0f;
  if (reached) node_dist[a] = 0.0f;
  q.push({0.0f, kStartState});
  uint32_t best_goal_state = std::numeric_limits<uint32_t>::max();
  while (!q.empty()) {
    const auto [d, st] = q.top();
    q.pop();
    if (d > dist[st]) continue;
    const uint32_t u = (st == kStartState) ? a : g.edge_to[st];
    if (u == b) {
      best_goal_state = st;
      break;
    }
    const bool has_in = (st != kStartState);
    const float in_dx = has_in ? g.edge_dx[st] : 0.0f;
    const float in_dz = has_in ? g.edge_dz[st] : 0.0f;
    const bool ign = u < g.ignore_turn.size() && g.ignore_turn[u] != 0;
    for (const Edge& e : g.out[u]) {
      float tp = 0.0f;
      if (has_in && !ign) {
        const float dot = in_dx * e.dx + in_dz * e.dz;
        if (dot < kSharpTurnCos) tp = kTurnDelaySeconds;
      }
      const float nd = d + e.cost + tp;
      if (nd < dist[e.id]) {
        dist[e.id] = nd;
        prev[e.id] = st;
        if (reached && nd < node_dist[e.to]) node_dist[e.to] = nd;
        q.push({nd, e.id});
      }
    }
  }
  if (best_goal_state == std::numeric_limits<uint32_t>::max()) {
    if (reached) *reached = std::move(node_dist);
    return {};
  }
  std::vector<uint32_t> path;
  for (uint32_t st = best_goal_state; st != std::numeric_limits<uint32_t>::max(); st = prev[st]) {
    path.push_back(st == kStartState ? a : g.edge_to[st]);
    if (st == kStartState) break;
  }
  std::reverse(path.begin(), path.end());
  return path;
}

struct P {
  double x, y, z;
  double hw = 4.5;
  double grip = 1.0;
};

}  // namespace

std::vector<const RouteTransform*> checkpoints(const Route& route) {
  std::vector<const RouteTransform*> out;
  for (int k = 0; k < 100; ++k) {
    char n[40];
    std::snprintf(n, sizeof n, "route_checkpoint_%02d", k);
    const RouteTransform* t = route.find(n);
    if (!t) break;
    out.push_back(t);
  }
  return out;
}

std::optional<Gate> checkpoint_gate(const Route& route, size_t k) {
  const auto cps = checkpoints(route);
  const auto slots = route.slots();
  if (k >= cps.size()) return std::nullopt;
  const RouteTransform* from = k > 0 ? cps[k - 1] : (slots.empty() ? nullptr : slots[0]);
  const RouteTransform& c = *cps[k];
  double nx = c.fx, nz = c.fz;
  if (std::hypot(nx, nz) < 1e-6 && from) nx = c.x - from->x, nz = c.z - from->z;
  const double l = std::hypot(nx, nz);
  if (l < 1e-6) return std::nullopt;
  Gate g;
  g.x = c.x, g.z = c.z, g.nx = nx / l, g.nz = nz / l;
  g.reach = c.width ? 0.5 * *c.width : 25.0;
  g.both_ways = true;
  return g;
}

bool build_street_line(const traffic::NavMap& nav, const Route& route, AiLineFile& out, std::string* error,
                       const StreetLineOptions& o) {
  const auto slots = route.slots();
  const auto cps = checkpoints(route);
  if (slots.empty() || cps.empty()) {
    if (error) *error = "route " + std::to_string(route.id) + ": no slots or checkpoints";
    return false;
  }
  const Graph g = build_graph(nav, float(o.half_width));
  std::vector<const RouteTransform*> stops{slots[0]};
  stops.insert(stops.end(), cps.begin(), cps.end());
  std::vector<uint32_t> nodes;
  for (const auto* t : stops) {
    double d = 0;
    const uint32_t n = nearest_node(nav, g, t->x, t->z, d);
    if (n == std::numeric_limits<uint32_t>::max() || d > 80) {
      if (error) *error = "route " + std::to_string(route.id) + ": no road within 80 m of " + t->name;
      return false;
    }
    nodes.push_back(n);
  }
  std::vector<P> pts;
  pts.push_back({slots[0]->x, slots[0]->y, slots[0]->z, g.node_hw[nodes[0]], g.node_grip[nodes[0]]});
  for (size_t k = 0; k + 1 < nodes.size(); ++k) {
    std::vector<float> reached;
    auto path = shortest(g, nodes[k], nodes[k + 1], &reached);
    if (path.empty() && !reached.empty()) {
      // The nearest road is not joined to the last one (a separate piece
      // of the road map): the nearest node within 80 m that is.
      const RouteTransform* t = stops[k + 1];
      uint32_t best = std::numeric_limits<uint32_t>::max();
      double bd = 80;
      for (uint32_t i = 0; i < nav.nodes.size(); ++i) {
        if (!std::isfinite(reached[i])) continue;
        const double d = std::hypot(nav.nodes[i].x - t->x, nav.nodes[i].z - t->z);
        if (d < bd) bd = d, best = i;
      }
      if (best != std::numeric_limits<uint32_t>::max()) {
        nodes[k + 1] = best;
        path = shortest(g, nodes[k], best);
      }
    }
    if (path.empty()) {
      if (error) *error = "route " + std::to_string(route.id) + ": no road path to " + stops[k + 1]->name;
      return false;
    }
    for (uint32_t v : path) {
      const auto& n = nav.nodes[v];
      if (!pts.empty() && std::hypot(pts.back().x - n.x, pts.back().z - n.z) < 0.5) continue;
      pts.push_back({n.x, n.y, n.z, g.node_hw[v], g.node_grip[v]});
    }
  }
  // Past the last checkpoint and behind slot 00: straight on, so the field
  // finishes on line and the grid stands on it.
  auto extend = [&](const P& a, const P& b, double len) {
    const double dx = b.x - a.x, dz = b.z - a.z, l = std::max(1e-6, std::hypot(dx, dz));
    return P{b.x + dx / l * len, b.y, b.z + dz / l * len, b.hw, b.grip};
  };
  if (pts.size() < 2) {
    if (error) *error = "route " + std::to_string(route.id) + ": a street line of one point";
    return false;
  }
  pts.push_back(extend(pts[pts.size() - 2], pts.back(), 200));
  pts.insert(pts.begin(), extend(pts[1], pts[0], 80));
  // Resampled at `spacing`.
  std::vector<P> even;
  even.push_back(pts[0]);
  double carry = 0;
  for (size_t i = 1; i < pts.size(); ++i) {
    const P a = pts[i - 1], b = pts[i];
    const double l = std::hypot(b.x - a.x, b.z - a.z);
    double s = o.spacing - carry;
    while (s <= l) {
      const double u = s / l;
      even.push_back({a.x + u * (b.x - a.x), a.y + u * (b.y - a.y), a.z + u * (b.z - a.z),
                      a.hw + u * (b.hw - a.hw), a.grip + u * (b.grip - a.grip)});
      s += o.spacing;
    }
    carry = l - (s - o.spacing);
  }
  // Rounded corners: the road map's nodes turn a junction in one point;
  // passes of a 9-point (+-16 m) weighted mean give the corner a radius of
  // roughly 10 to 20 m, cutting the inside by a few metres as a racing
  // line does. The ends stay put.
  for (int pass = 0; pass < o.smooth_passes; ++pass) {
    std::vector<P> s = even;
    for (size_t i = 4; i + 4 < even.size(); ++i) {
      double x = 0, y = 0, z = 0, hw = 0, gr = 0, w = 0;
      for (int k = -4; k <= 4; ++k) {
        const double wk = 5 - std::abs(k);
        const auto& ep = even[i + size_t(k)];
        x += wk * ep.x;
        y += wk * ep.y;
        z += wk * ep.z;
        hw += wk * ep.hw;
        gr += wk * ep.grip;
        w += wk;
      }
      s[i].x = x / w, s[i].y = y / w, s[i].z = z / w, s[i].hw = hw / w, s[i].grip = gr / w;
    }
    even.swap(s);
  }
  out = AiLineFile{};
  out.version = 1;
  out.closed = false;
  out.points.resize(even.size());
  out.surface_grip.resize(even.size());
  for (size_t i = 0; i < even.size(); ++i) {
    const P a = even[i > 0 ? i - 1 : 0], b = even[std::min(i + 1, even.size() - 1)];
    double dx = b.x - a.x, dz = b.z - a.z;
    const double l = std::max(1e-6, std::hypot(dx, dz));
    dx /= l, dz /= l;
    AiLinePoint& p = out.points[i];
    p.x = float(even[i].x), p.y = float(even[i].y), p.z = float(even[i].z);
    // Left of travel: (-dz, dx), at the road-class half width.
    const double hw = std::clamp(even[i].hw, 2.0, 8.0);
    p.lx = float(-dz * hw), p.ly = 0, p.lz = float(dx * hw);
    p.offset = 0;
    out.surface_grip[i] = float(std::clamp(even[i].grip, 0.4, 1.0));
  }
  // The racing offset: a minimum-curvature line inside the road.
  const size_t n = out.points.size();
  std::vector<double> off(n, 0.0);
  auto rx = [&](size_t i) { return out.points[i].x + off[i] * out.points[i].lx; };
  auto rz = [&](size_t i) { return out.points[i].z + off[i] * out.points[i].lz; };
  for (const int k : {12, 8, 5, 3, 2}) {
    const size_t K = size_t(k);
    if (n <= 4 * K) continue;
    for (int pass = 0; pass < o.relax_passes; ++pass)
      for (size_t i = 2 * K; i + 2 * K < n; ++i) {
        const double mx = (4 * (rx(i - K) + rx(i + K)) - (rx(i - 2 * K) + rx(i + 2 * K))) / 6;
        const double mz = (4 * (rz(i - K) + rz(i + K)) - (rz(i - 2 * K) + rz(i + 2 * K))) / 6;
        const auto& p = out.points[i];
        const double hw2 = std::max(1.0, double(p.lx) * double(p.lx) + double(p.lz) * double(p.lz));
        const double d = ((mx - rx(i)) * p.lx + (mz - rz(i)) * p.lz) / hw2;  // in half widths
        off[i] = std::clamp(off[i] + 0.5 * d, -o.max_offset, o.max_offset);
      }
  }
  for (size_t i = 0; i < n; ++i) out.points[i].offset = float(off[i]);
  return true;
}

}  // namespace race

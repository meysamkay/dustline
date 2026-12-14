#include "world.hpp"
#include <queue>
#include <functional>

namespace dl {
void World::addBox(V3 center, V3 size, bool walk) {
    Box b = Box::from(center, size);
    int k = int(solids.size());
    solids.push_back(b);
    floors.push_back(walk);
    for (int j = cellY(b.lo.y); j <= cellY(b.hi.y); j++)
        for (int i = cellX(b.lo.x); i <= cellX(b.hi.x); i++)
            spatial[j * cols + i].push_back(k);
}
static bool inside(V3 p, float radius, const Box& b) {
    float dx = p.x - clamp(p.x, b.lo.x, b.hi.x), dy = p.y - clamp(p.y, b.lo.y, b.hi.y);
    return dx * dx + dy * dy < radius * radius;
}
bool World::free(V3 p, float radius, float height) const {
    bool ok = p.z >= -.008f;
    nearby(p, radius, [&](Box b, int) {
        if (ok && b.hi.z > p.z + .002f && b.lo.z < p.z + height - .002f && inside(p, radius, b))
            ok = false;
    });
    return ok;
}
float World::floorAt(V3 p, float radius, float rise) const {
    float z = 0;
    nearby(p, radius, [&](Box b, int) {
        if (b.hi.z > z && b.hi.z <= p.z + rise + .002f && inside(p, radius, b))
            z = b.hi.z;
    });
    return z;
}
void World::move(V3& p, V3& vel, bool& grounded, float height, float radius, float dt) const {
    // Resolve horizontal motion one axis at a time, with a step for stairs and curbs.
    for (int i = 0; i < 2; i++) {
        if (fabsf(vel[i]) < 1e-7f)
            continue;
        V3 next = p;
        next[i] += vel[i] * dt;
        if (grounded)
            next.z = std::max(next.z, floorAt(next, radius, .29f));
        if (free(next, radius, height))
            p = next;
        else
            vel[i] = 0;
    }
    float z = floorAt(p, radius, .002f);
    if (grounded && vel.z <= 0 && p.z - z < .34f) {
        p.z = z;
        vel.z = 0;
        return;
    }
    vel.z = std::max(-38.f, vel.z - 21.5f * dt);
    float newZ = p.z + vel.z * dt;
    if (newZ <= z) {
        p.z = z;
        vel.z = 0;
        grounded = true;
        return;
    }
    grounded = false;
    if (vel.z > 0) {
        nearby(p, radius, [&](Box b, int) {
            if (b.lo.z >= p.z + height - .003f && b.lo.z < newZ + height && inside(p, radius, b)) {
                newZ = b.lo.z - height;
                vel.z = 0;
            }
        });
    }
    p.z = newZ;
}
SurfaceHit World::cast(V3 start, V3 dir, float range) const {
    SurfaceHit hit{range, {}, -1};
    if (dir.z < -.00001f && start.z >= 0) {
        float d = -start.z / dir.z;
        if (d < range)
            hit = {d, Z, -4};
    }
    auto test = [&](const Box& b, int id) {
        V3 normal;
        float d = b.ray(start, dir, hit.d, &normal);
        if (d < hit.d)
            hit = {d, normal, id};
    };
    test(door(0), -2);
    test(door(1), -3);
    int i = cellX(start.x), j = cellY(start.y), sx = dir.x < 0 ? -1 : 1, sy = dir.y < 0 ? -1 : 1;
    float dx = cell / std::max(fabsf(dir.x), 1e-9f), dy = cell / std::max(fabsf(dir.y), 1e-9f);
    float dx0 = (i + (sx > 0)) * cell - 32, dy0 = (j + (sy > 0)) * cell - 6;
    float tx = fabsf(dir.x) < 1e-9f ? 1e10f : (dx0 - start.x) / dir.x;
    float ty = fabsf(dir.y) < 1e-9f ? 1e10f : (dy0 - start.y) / dir.y;
    while (i >= 0 && i < cols && j >= 0 && j < rows) {
        for (int k : spatial[j * cols + i])
            test(solids[k], k);
        if (std::min(tx, ty) > hit.d)
            break;
        if (tx < ty) {
            i += sx;
            tx += dx;
        } else {
            j += sy;
            ty += dy;
        }
    }
    return hit;
}

void World::navigation() {
    // A cell can have a floor and a second walkable level, for bridges and buildings.
    constexpr int W = 54, H = 146;
    std::vector<std::vector<int>> grid(W * H);
    nodes.clear();
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++) {
            V3 pos{i - 26.5f, j + .5f, 0};
            auto add = [&](V3 p) {
                for (int idx : grid[j * W + i])
                    if (fabsf(nodes[idx].p.z - p.z) < .05f)
                        return;
                if (free(p, .42f, 1.88f)) {
                    grid[j * W + i].push_back(int(nodes.size()));
                    nodes.push_back({p});
                }
            };
            add(pos);
            nearby(pos, .42f, [&](Box box, int k) {
                if (k >= 0 && floors[k] && inside(pos, .33f, box))
                    add({pos.xy(), box.hi.z});
            });
        }
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++)
            for (int idx : grid[j * W + i]) {
                Node& n = nodes[idx];
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        if ((!dx && !dy) || j + dy < 0 || i + dx < 0 || j + dy >= H || i + dx >= W)
                            continue;
                        for (int k : grid[(j + dy) * W + i + dx]) {
                            V3 target = nodes[k].p;
                            if (fabsf(target.z - n.p.z) > .66f || area(target.y) != area(n.p.y))
                                continue;
                            bool open = true;
                            V3 p = n.p;
                            for (int s = 1; s <= 5; s++) {
                                p.x = mix(n.p.x, target.x, s * .2f);
                                p.y = mix(n.p.y, target.y, s * .2f);
                                float z = floorAt(p, .362f, .29f);
                                if (p.z > z + .4f) {
                                    open = false;
                                    break;
                                }
                                p.z = z;
                                if (!free(p, .36f, 1.83f)) {
                                    open = false;
                                    break;
                                }
                            }
                            if (open && fabsf(target.z - p.z) < .3f && n.count < int(n.edge.size()))
                                n.edge[n.count++] = k;
                        }
                    }
            }
}
int World::nearest(V3 p, int region) const {
    int id = -1;
    float best = 1e8f;
    for (int i = 0; i < int(nodes.size()); i++) {
        auto q = nodes[i].p;
        if (region != -1 && area(q.y) != region)
            continue;
        float d = (p - q).len2() + 2 * sq(p.z - q.z);
        if (d < best) {
            best = d;
            id = i;
        }
    }
    return id;
}
std::vector<V3> World::route(V3 start, V3 end) const {
    int region = area(start.y), src = nearest(start, region), dest = nearest(end, region);
    if (src < 0 || dest < 0)
        return {};
    using Q = std::pair<float, int>;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> list;
    std::vector<float> cost(nodes.size(), 1e9f);
    std::vector<int> from(nodes.size(), -1);
    std::vector<uint8_t> done(nodes.size());
    int nearestDest = src;
    float best = 1e9f;
    cost[src] = 0;
    list.push({0, src});
    while (!list.empty()) {
        int i = list.top().second;
        list.pop();
        if (done[i])
            continue;
        done[i] = 1;
        auto& n = nodes[i];
        float d = dist(n.p, nodes[dest].p);
        if (d < best) {
            best = d;
            nearestDest = i;
        }
        if (i == dest)
            break;
        for (int j = 0; j < n.count; j++) {
            int k = n.edge[j];
            if (done[k])
                continue;
            float f = dist(n.p, nodes[k].p) + cost[i];
            if (f >= cost[k])
                continue;
            from[k] = i;
            cost[k] = f;
            list.push({f + dist(nodes[k].p, nodes[dest].p), k});
        }
    }
    std::vector<V3> path;
    for (int n = nearestDest; n != src && n >= 0; n = from[n])
        path.push_back(nodes[n].p);
    std::reverse(path.begin(), path.end());
    return path;
}
} // namespace dl

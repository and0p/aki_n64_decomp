// Staying inside the arena (the collision walls) and pushing apart from the other wrestlers.
//
// A collision set is a 0-ended list of N64 pointers to groups; a group is a (first, last) pair of
// walls, linked through each wall's +0x2C. A wall (48 bytes, static data in the match overlay) is
// four s16 corners (+0x00), its normal (+0x18, three floats filled at match start), an id (+0x24),
// direction bits (+0x26) and flags (+0x28). Walls are read from the RDRAM image.
#include "nm_funcs.h"

namespace nm {

namespace {

enum { WALL_NORMAL = offsetof(Wall, normal), WALL_DIRS = offsetof(Wall, dirs), WALL_NEXT = offsetof(Wall, next) };

Vec3 wall_normal(u32 wall) {
    Vec3 n = {mem_f32(wall + WALL_NORMAL), mem_f32(wall + WALL_NORMAL + 4), mem_f32(wall + WALL_NORMAL + 8)};
    return n;
}

// |a x b| scaled by 0.01 first, as quad_contains_point does it.
f32 cross_len(const Vec3 *a, const Vec3 *b) {
    Vec3 c;
    vec_cross(a, b, &c);
    vec_scale(&c, 0.01f, &c);
    return sqrtf_n64(c.x * c.x + c.y * c.y + c.z * c.z);
}

}  // namespace

// N64 0x8012F000: signed distance of `point` from the plane through `origin` with the given normal.
f32 plane_distance(const Vec3 *origin, const Vec3 *normal, const Vec3 *point) {
    Vec3 diff;
    vec_sub(origin, point, &diff);
    f32 dot = vec_dot(&diff, normal);
    return dot / vec_len(normal);
}

// N64 0x8012EF14: the cosine of the angle between a and b.
f32 vec_cos_angle(const Vec3 *a, const Vec3 *b) {
    Vec3 na = *a, nb = *b;
    vec_normalize(&na);
    vec_normalize(&nb);
    return na.x * nb.x + na.y * nb.y + nb.z * na.z;
}

namespace {

// The quad test of quad_contains_point on four corners already read.
s32 quad_contains(const Vec3 *corners, const Vec3 *point) {
    Vec3 side_a, side_b, side_c, side_d;
    vec_sub(&corners[0], &corners[1], &side_a);
    vec_sub(&corners[0], &corners[2], &side_b);
    vec_sub(&corners[0], &corners[3], &side_c);
    f32 area = cross_len(&side_a, &side_b);
    area = area + cross_len(&side_b, &side_c);
    vec_sub(point, &corners[0], &side_a);
    vec_sub(point, &corners[1], &side_b);
    vec_sub(point, &corners[2], &side_c);
    vec_sub(point, &corners[3], &side_d);
    f32 sum = cross_len(&side_a, &side_b);
    sum = sum + cross_len(&side_b, &side_c);
    sum = sum + cross_len(&side_c, &side_d);
    sum = sum + cross_len(&side_d, &side_a);
    return (f64)absf(area - sum) <= 1.0;
}

}  // namespace

// N64 0x8012F328: whether `point` (on the wall's plane) is inside the wall's quad: the four triangles
// from `point` to the edges add up to the quad's area (within 1, in units of 100).
s32 quad_contains_point(u32 wall, const Vec3 *point) {
    Vec3 corners[4];
    for (s32 k = 0; k < 4; k++)
        vec_from_s16_mem(wall + 6u * (u32)k, &corners[k]);
    return quad_contains(corners, point);
}

// N64 0x8012D58C: whether a move from the wrestler crosses an arena wall.
// - The start: point_120 at pos.y + 10; on the apron pos at y + 10, and with pose_flags 0x800
//   point_120's x on ring sides 0 / 2 and its z on 1 / 3.
// - The walls: the per-state set (bounds_override) or the place's (as keep_in_bounds).
// - The first wall crossed (segment_hit kind 0, groups in order) goes into zone_info and zone_info2.
// - Returns its direction bits (+0x26 & 0xF00), 0 for none.
u16 move_hits_segment(Wrestler *w, const Vec3 *move) {
    Vec3 start;
    if (w->location & location::OnApron) {
        start = w->pos;
        start.y = (f32)((f64)start.y + 10.0);
        if (w->pose_flags & pose_flags::ApronLine) {
            if (w->ring_zone == ring_side::Far || w->ring_zone == ring_side::Near)
                start.x = w->point_120.x;
            else if (w->ring_zone == ring_side::Right || w->ring_zone == ring_side::Left)
                start.z = w->point_120.z;
        }
    } else {
        start = w->point_120;
        start.y = (f32)((f64)w->pos.y + 10.0);
    }
    Vec3 end;
    vec_add(&start, move, &end);
    u32 set = w->bounds_override;
    if (set == 0) {
        u16 loc = w->location;
        if (loc & location::InRing) {
            set = A_WALLSET_RING;
        } else if (loc & location::OnApron) {
            set = mem_u32(A_WALLSETS_APRON + 4 * w->ring_zone);
        } else if (loc & location::OnFloor) {
            s32 arena = mem_s32(A_ARENA);
            s32 area = arena < arena_id::FirstBackstage ? 0 : arena - 9;
            set = mem_u32(A_WALLSETS_FLOOR + 16 * area + 4 * ring_zone_of(&w->point_120));
        } else if (loc & location::Place40) {
            set = A_WALLSET_PLACE40;
        } else if (loc & location::Place80) {
            set = A_WALLSET_PLACE80;
        } else if (loc & location::Place100) {
            set = A_WALLSET_PLACE100;
        } else if (loc & location::CageWall) {
            set = mem_u32(A_WALLSETS_CAGE_WALL + 4 * w->ring_zone);
        } else {
            set = A_WALLSET_DEFAULT;
        }
    }
    u32 hit_wall = 0;
    for (u32 set_entry = set; mem_u32(set_entry) != 0 && !hit_wall; set_entry += 4) {
        u32 group = mem_u32(set_entry);
        for (u32 wall = mem_u32(group);; wall = mem_u32(wall + WALL_NEXT)) {
            if (segment_hit(&start, &end, wall, nullptr, nullptr, 0)) {
                hit_wall = wall;
                break;
            }
            if (wall == mem_u32(group + 4))
                break;
        }
    }
    if (!hit_wall)
        return 0;
    w->zone_info = hit_wall;
    w->zone_info2 = hit_wall;
    return mem_u16(hit_wall + WALL_DIRS) & 0xF00;
}

// N64 0x8012F050: the segment from -> to against one wall quad (4 s16 points, the normal at +0x18).
// - Returns 1 when `to` lies on or behind the plane, `from` on or in front of it, and the crossing
//   point is inside the quad.
// - dist (when given) gets the xz distance from `from` to the crossing; push (when given) the normal
//   scaled by 1.02 x the depth of `to`.
// - The test runs on a copy of the quad:
//   - kind 1 with flags +0x28 0x800: stretched down (the top edge moved to the bottom one, the
//     bottom 1000 lower);
//   - kind 2 with 0x1000: up (the top 1000 higher);
//   - kind 3 unless +0x26 0x01: both ways;
//   - else unchanged.
s32 segment_hit(const Vec3 *from, const Vec3 *to, u32 wall, Vec3 *push, f32 *dist, s32 kind) {
    s16 corner_y[4];
    for (s32 k = 0; k < 4; k++)
        corner_y[k] = mem_s16(wall + 6u * (u32)k + 2);
    if (kind == 1 && (mem_u16(wall + 0x28) & 0x800)) {
        s16 y2 = corner_y[2], y3 = corner_y[3];
        corner_y[1] = y2;
        corner_y[0] = y3;
        corner_y[2] = (s16)(y2 - 1000);
        corner_y[3] = (s16)(y3 - 1000);
    } else if (kind == 2 && (mem_u16(wall + 0x28) & 0x1000)) {
        corner_y[0] = (s16)(corner_y[0] + 1000);
        corner_y[1] = (s16)(corner_y[1] + 1000);
    } else if (kind == 3 && !(mem_u16(wall + 0x26) & 1)) {
        corner_y[0] = (s16)(corner_y[0] + 1000);
        corner_y[1] = (s16)(corner_y[1] + 1000);
        corner_y[2] = (s16)(corner_y[2] - 1000);
        corner_y[3] = (s16)(corner_y[3] - 1000);
    }
    Vec3 corners[4];
    for (s32 k = 0; k < 4; k++) {
        corners[k].x = (f32)mem_s16(wall + 6u * (u32)k);
        corners[k].y = (f32)corner_y[k];
        corners[k].z = (f32)mem_s16(wall + 6u * (u32)k + 4);
    }
    Vec3 normal = {mem_f32(wall + WALL_NORMAL), mem_f32(wall + WALL_NORMAL + 4), mem_f32(wall + WALL_NORMAL + 8)};
    f32 d_to = plane_distance(&corners[0], &normal, to);
    if (!((f64)d_to <= 0.0))
        return 0;
    f32 d_from = plane_distance(&corners[0], &normal, from);
    if (!(0.0 <= (f64)d_from))
        return 0;
    f32 sum = absf(d_to) + d_from;
    if ((f64)sum == 0.0)
        return 0;
    f32 fraction = d_from / sum;
    Vec3 diff, step, crossing;
    vec_sub(from, to, &diff);
    vec_scale(&diff, fraction, &step);
    vec_add(from, &step, &crossing);
    if (!quad_contains(corners, &crossing))
        return 0;
    if (dist)
        *dist = dist_to(from, &crossing);
    if (push)
        vec_scale(&normal, (f32)((f64)absf(d_to) * 1.02), push);
    return 1;
}

// N64 0x8012D404: a sphere at `center` against one wall: 1 with the overlap in *depth when it
// touches the wall's quad (or one of its first two corners).
s32 sphere_touches_wall(u32 wall, const Vec3 *center, f32 radius, f32 *depth) {
    Vec3 corner;
    vec_from_s16_mem(wall, &corner);
    Vec3 normal = wall_normal(wall);
    f32 dist = plane_distance(&corner, &normal, center);
    f32 overlap = dist - radius;
    if (!((f64)overlap < 0.0))
        return 0;
    f64 radius_f64 = radius;
    if (!(radius_f64 == 0.0) && !(-radius < dist))
        return 0;
    Vec3 push, on_plane;
    vec_scale(&normal, -dist, &push);
    vec_add(center, &push, &on_plane);
    f32 corner_reach = (f32)(radius_f64 * 0.98);
    if (!quad_contains_point(wall, &on_plane)) {
        vec_from_s16_mem(wall, &corner);
        if (!(dist_to(&corner, &on_plane) < corner_reach)) {
            vec_from_s16_mem(wall + 6, &corner);
            if (!(dist_to(&corner, &on_plane) < corner_reach))
                return 0;
        }
    }
    *depth = absf(overlap);
    return 1;
}

// N64 0x8012CB8C: pushes the wrestler (and whatever moves with it) back inside its collision set.
// Returns the direction bits (+0x26 & 0xF00) of the walls it touched; with apply, 0xF00 when they have
// none (the mask does not limit that push).
// - other / other2: wrestlers moved by the same push.
// - scale: the push is divided by it.
// - until: an animation player whose pair_free_frame limits when `other` moves.
// - pts3 / pt: points pushed too.
// - mask: the directions allowed to push (0: all).
// - joints: bit k includes joint k in the bounding box (bit 1: point_120 +-30).
// - apply: 0 only measures.
u16 keep_in_bounds(Wrestler *w, Wrestler *other, Wrestler *other2, f32 scale, const AnimPlayer *until, Vec3 *pts3, Vec3 *pt,
                   u16 mask, u32 joints, s32 apply) {
    if (!(g_match_flags[0] & match_flags0::BoundsOn))
        return 0;
    Vec3 center;
    f32 radius = 0.0f;
    if ((w->location & (location::InRing | location::OnApron)) == 2) {
        // On the apron: the position, 10 up; along the apron line the joint centre.
        center = w->pos;
        center.y = (f32)((f64)center.y + 10.0);
        radius = 30.0f;
        if (w->pose_flags & pose_flags::ApronLine) {
            switch (w->ring_zone) {
            case ring_side::Far: case ring_side::Near: center.x = w->point_120.x; break;
            case ring_side::Right: case ring_side::Left: center.z = w->point_120.z; break;
            default: break;
            }
        }
    } else if (w->location & location::CageWall) {
        center = w->point_120;
        radius = 30.0f;
    } else {
        // A box round point_120 (and the joints asked for); the radius is its larger xz half-size.
        Vec3 lo = w->point_120, hi = w->point_120;
        if (joints & 2) {
            lo.x = (f32)((f64)lo.x - 30.0);
            hi.x = (f32)((f64)hi.x + 30.0);
            lo.y = (f32)((f64)lo.y - 30.0);
            hi.y = (f32)((f64)hi.y + 30.0);
            lo.z = (f32)((f64)lo.z - 30.0);
            hi.z = (f32)((f64)hi.z + 30.0);
        }
        u32 bit = 4;
        for (s32 k = 2; k < 20; k++, bit <<= 1) {
            if (!(joints & bit))
                continue;
            const Vec3 *joint = wrestler_joint(w, k - 1);
            if (joint->x < lo.x) lo.x = joint->x;
            if (hi.x < joint->x) hi.x = joint->x;
            if (joint->y < lo.y) lo.y = joint->y;
            if (hi.y < joint->y) hi.y = joint->y;
            if (joint->z < lo.z) lo.z = joint->z;
            if (hi.z < joint->z) hi.z = joint->z;
        }
        center.x = (f32)((f64)(lo.x + hi.x) * 0.5);
        center.y = (f32)((f64)(lo.y + hi.y) * 0.5);
        center.z = (f32)((f64)(lo.z + hi.z) * 0.5);
        f32 half_x = (f32)((f64)(hi.x - lo.x) * 0.5);
        radius = (f32)((f64)(hi.z - lo.z) * 0.5);
        if (radius < half_x)
            radius = half_x;
        if (w->location & (location::Place40 | location::Place100 | location::Place200))
            radius = 30.0f;
        if (w->state == state::GroundHoldDefender && w->state_step == 1)
            radius = 30.0f;
        center.y = (f32)((f64)w->pos.y + 10.0);
    }

    u32 set = w->bounds_override;
    if (set == 0) {
        u16 loc = w->location;
        if (loc & location::InRing) {
            set = A_WALLSET_RING;
        } else if (loc & location::OnApron) {
            set = mem_u32(A_WALLSETS_APRON + 4 * w->ring_zone);
        } else if (loc & location::OnFloor) {
            s32 arena = mem_s32(A_ARENA);
            s32 area = arena < arena_id::FirstBackstage ? 0 : arena - 9;
            set = mem_u32(A_WALLSETS_FLOOR + 16 * area + 4 * ring_zone_of(&w->point_120));
        } else if (loc & location::Place40) {
            set = A_WALLSET_PLACE40;
        } else if (loc & location::Place80) {
            set = A_WALLSET_PLACE80;
        } else if (loc & location::Place100) {
            set = A_WALLSET_PLACE100;
        } else if (loc & location::CageWall) {
            set = mem_u32(A_WALLSETS_CAGE_WALL + 4 * ring_zone_of(&w->point_120));
        } else {
            set = A_WALLSET_DEFAULT;
        }
    }

    // The touched wall with the least overlap, then the same among the others after the first push.
    u16 dirs = 0;
    u32 first = 0, second = 0;
    Vec3 push = {0.0f, 0.0f, 0.0f};
    f32 best = 10000.0f;
    for (u32 set_entry = set; mem_u32(set_entry) != 0; set_entry += 4) {
        u32 group = mem_u32(set_entry);
        for (u32 wall = mem_u32(group);; wall = mem_u32(wall + WALL_NEXT)) {
            f32 depth;
            if (sphere_touches_wall(wall, &center, radius, &depth) && depth < best) {
                best = depth;
                first = wall;
            }
            if (wall == mem_u32(group + 4))
                break;
        }
    }
    if (first) {
        dirs |= mem_u16(first + WALL_DIRS) & 0xF00;
        Vec3 normal = wall_normal(first);
        vec_scale(&normal, best, &push);
        vec_add(&center, &push, &center);
        best = 10000.0f;
        for (u32 set_entry = set; mem_u32(set_entry) != 0; set_entry += 4) {
            u32 group = mem_u32(set_entry);
            for (u32 wall = mem_u32(group);; wall = mem_u32(wall + WALL_NEXT)) {
                f32 depth;
                if (wall != first && sphere_touches_wall(wall, &center, radius, &depth) && depth < best) {
                    best = depth;
                    second = wall;
                }
                if (wall == mem_u32(group + 4))
                    break;
            }
        }
        if (second) {
            dirs |= mem_u16(second + WALL_DIRS) & 0xF00;
            Vec3 normal2 = wall_normal(second), push2;
            vec_scale(&normal2, best, &push2);
            vec_add(&push, &push2, &push);
        }
    }

    if (apply) {
        if (mask == 0)
            mask = 0xF00;
        if (dirs == 0 && first != 0) {
            push.x = push.x / scale;
            push.z = push.z / scale;
            dirs = 0xF00;
        } else {
            if ((dirs & mask) & 0x300)
                push.x = push.x / scale;
            else
                push.x = 0.0f;
            if ((dirs & mask) & 0xC00)
                push.z = push.z / scale;
            else
                push.z = 0.0f;
        }
        push.y = push.y / scale;
        wrestler_translate(w, &push);
        if (!(until && until->pair_free_frame < w->anim_frame)) {
            if (other)
                wrestler_translate(other, &push);
            if (other2)
                wrestler_translate(other2, &push);
        }
        if (pts3) {
            vec_add(&pts3[0], &push, &pts3[0]);
            vec_add(&pts3[1], &push, &pts3[1]);
            vec_add(&pts3[2], &push, &pts3[2]);
        }
        if (pt)
            vec_add(pt, &push, pt);
    }

    if (!first)
        return dirs;
    if (!second) {
        w->zone_info = first;
        w->zone_info2 = first;
        return dirs;
    }
    // Two walls: the one the wrestler faces more squarely is zone_info.
    Vec3 facing_dir;
    vec_from_angle(w->facing, 1.0f, &facing_dir);
    Vec3 normal1 = wall_normal(first), normal2 = wall_normal(second);
    f32 cos_first = absf(vec_cos_angle(&facing_dir, &normal1));
    f32 cos_second = absf(vec_cos_angle(&facing_dir, &normal2));
    if (cos_second <= cos_first) {
        w->zone_info = first;
        w->zone_info2 = second;
    } else {
        w->zone_info = second;
        w->zone_info2 = first;
    }
    return dirs;
}

// N64 0x8012C928
u16 keep_in_bounds_self(Wrestler *w, f32 scale, u16 mask, u32 joints) {
    return keep_in_bounds(w, nullptr, nullptr, scale, nullptr, nullptr, nullptr, mask, joints, 1);
}

// ---- wrestler against wrestler ----

// N64 0x8012EB34: from a to b: the difference, the three planar distances and the three planar
// angles; returns the xz distance.
f32 segment_distance(const Vec3 *a, const Vec3 *b, f32 out[9]) {
    Vec3 diff;
    vec_sub(a, b, &diff);
    f32 result[9];
    result[0] = diff.x;
    result[1] = diff.y;
    result[2] = diff.z;
    result[3] = vec2_len(diff.y, diff.z);
    result[4] = vec2_len(diff.x, diff.z);
    result[5] = vec2_len(diff.x, diff.y);
    result[6] = (f32)vec_xz_angle(diff.z, diff.y);
    result[7] = (f32)vec_xz_angle(diff.x, diff.z);
    result[8] = (f32)vec_xz_angle(diff.x, diff.y);
    if (out)
        for (s32 i = 0; i < 9; i++)
            out[i] = result[i];
    return result[4];
}

// N64 0x8012E434: the radius of an elliptical body toward `point` (the body is rx by rz, turned by
// its angle; a zero radius becomes 0.1, in the body itself).
f32 body_radius_toward(Body *body, const Vec3 *point) {
    if ((f64)body->rx == 0.0)
        body->rx = 0.1f;
    if ((f64)body->rz == 0.0)
        body->rz = 0.1f;
    Vec3 diff, local;
    vec_sub(&body->center, point, &diff);
    point_at_offset(nullptr, &diff, angle_diff(0, body->angle), &local);
    if ((f64)local.x == 0.0)
        return body->rz;
    if ((f64)local.z == 0.0)
        return body->rx;
    f32 slope = local.z / local.x;
    f32 rx_squared = body->rx * body->rx;
    f32 rz_squared = body->rz * body->rz;
    f32 x_squared = rz_squared / rx_squared;
    x_squared = x_squared + slope * slope;
    x_squared = rz_squared / x_squared;
    f32 x_ratio = x_squared / rx_squared;
    f32 z_squared = (f32)((1.0 - (f64)x_ratio) * (f64)rz_squared);
    return sqrtf_n64(x_squared + z_squared);
}

// N64 0x8012E578: the body of a lying wrestler for collision.
// - Normally: an ellipse with half-width 36 and as half-length a quarter of the sum of a left and a
//   right joint distance in xz (at least 29.7): the longest of feet to head, feet to pelvis, hands to
//   feet and hands to head. It lies along their mean angle, from the midpoint of the feet (or hands).
// - Up on the cage wall (location 0x400) the body lies in the wall's plane: joints 17 / 9 / 15 / 8
//   (0x8014DAB0) with y swapped for z (joint_zone 0 / 2) or for x (1 / 3), the pairs 17-8 and 9-15,
//   placed from the midpoint of the first two.
void lying_body_axis(Wrestler *w, Body *out) {
    if (w->location & location::CageWall) {
        Vec3 points[4];
        for (s32 k = 0; k < 4; k++) {
            points[k] = *wrestler_joint(w, mem_s8(0x8014DAB0 + (u32)k) - 1);
            s32 joint_zone = w->joint_zone;
            if (joint_zone == 0 || joint_zone == 2) {
                f32 swap = points[k].y;
                points[k].y = points[k].z;
                points[k].z = swap;
            } else if (joint_zone == 1 || joint_zone == 3) {
                f32 swap = points[k].y;
                points[k].y = points[k].x;
                points[k].x = swap;
            }
        }
        f32 pair0[9], pair1[9];
        segment_distance(&points[0], &points[3], pair0);
        segment_distance(&points[1], &points[2], pair1);
        s32 spread = angle_diff((s32)pair0[7], (s32)pair1[7]);
        out->angle = angle_add((s32)pair1[7], spread / 2);
        out->rx = 36.0f;
        out->rz = (f32)((f64)(pair0[4] + pair1[4]) * 0.25);
        out->ry = 0.0f;
        if ((f64)out->rz < 29.7)
            out->rz = 29.7f;
        Vec3 mid, offset;
        mid.x = (f32)((f64)(points[1].x - points[0].x) * 0.5 + (f64)points[0].x);
        mid.y = 0.0f;
        mid.z = (f32)((f64)(points[1].z - points[0].z) * 0.5 + (f64)points[0].z);
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = out->rz;
        point_at_offset(&mid, &offset, out->angle, &out->center);
        out->center.y = 0.0f;
        return;
    }
    const Vec3 *joint15 = wrestler_joint(w, 14), *joint5 = wrestler_joint(w, 4), *joint8 = wrestler_joint(w, 7);
    const Vec3 *joint1 = wrestler_joint(w, 0), *joint17 = wrestler_joint(w, 16), *joint9 = wrestler_joint(w, 8);
    f32 seg[8][9];
    segment_distance(joint15, joint5, seg[0]);
    segment_distance(joint8, joint5, seg[1]);
    segment_distance(joint15, joint1, seg[2]);
    segment_distance(joint8, joint1, seg[3]);
    segment_distance(joint17, joint15, seg[4]);
    segment_distance(joint9, joint8, seg[5]);
    segment_distance(joint17, joint5, seg[6]);
    segment_distance(joint9, joint5, seg[7]);
    const f32 *seg_far, *seg_near;
    s32 j_far = 15, j_near = 8;
    if (seg[2][4] + seg[3][4] < seg[0][4] + seg[1][4]) {
        seg_far = seg[0];
        seg_near = seg[1];
    } else {
        seg_far = seg[2];
        seg_near = seg[3];
    }
    if (seg_far[4] + seg_near[4] < seg[4][4] + seg[5][4]) {
        seg_far = seg[4];
        seg_near = seg[5];
        j_far = 17;
        j_near = 9;
    }
    if (seg_far[4] + seg_near[4] < seg[6][4] + seg[7][4]) {
        seg_far = seg[6];
        seg_near = seg[7];
        j_far = 17;
        j_near = 9;
    }
    s32 spread = angle_diff((s32)seg_far[7], (s32)seg_near[7]);
    out->angle = angle_add((s32)seg_near[7], spread / 2);
    out->rx = 36.0f;
    out->rz = (f32)((f64)(seg_far[4] + seg_near[4]) * 0.25);
    out->ry = 0.0f;
    if ((f64)out->rz < 29.7)
        out->rz = 29.7f;
    const Vec3 *joint_near = wrestler_joint(w, j_near - 1), *joint_far = wrestler_joint(w, j_far - 1);
    Vec3 mid, offset;
    mid.x = (f32)((f64)(joint_near->x - joint_far->x) * 0.5 + (f64)joint_far->x);
    mid.y = 0.0f;
    mid.z = (f32)((f64)(joint_near->z - joint_far->z) * 0.5 + (f64)joint_far->z);
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = out->rz;
    point_at_offset(&mid, &offset, out->angle, &out->center);
    out->center.y = 0.0f;
}

// N64 0x800EBD2C: everyone in the same place or between places (and, off the apron, every standing
// ladder near in height), nearest first, however far; wrestler_push_apart does the overlap test.
// entries[10] holds the wrestler's own body.
void move_step_collide(Wrestler *w, Contact entries[11]) {
    for (s32 i = 10; i >= 0; i--)
        entries[i].slot = -1;
    Body *self = &entries[10].body;
    if ((w->action_flags & action_flags::Down) || (w->pose_flags & pose_flags::InMove) || (w->location & location::CageWall)) {
        lying_body_axis(w, self);
    } else {
        self->ry = 0.0f;
        self->angle = w->facing;
        self->rx = 33.0f;
        self->rz = 33.0f;
        self->center = w->point_120;
    }
    s32 n = 0;
    f32 seg[9];
    for (s32 i = 0; i < 4; i++) {
        Wrestler *o = &g_wrestlers[i];
        if (o->roster_id == -1)
            continue;
        if (o->slot == w->slot)
            continue;
        if (o->state == state::RunIn && o->state_step < 15)
            continue;
        if (!(w->location & o->location & location::AnyPlace) && !((w->location | o->location) & location::BetweenPlaces))
            continue;
        if (o->pose_flags & pose_flags::Airborne)
            continue;
        if ((o->location & location::CageWall) && o->joint_zone != w->ring_zone)
            continue;
        Contact *entry = &entries[n];
        if ((o->action_flags & action_flags::Down) || (o->pose_flags & pose_flags::InMove) || (o->location & location::CageWall)) {
            lying_body_axis(o, &entry->body);
        } else {
            entry->body.rx = 33.0f;
            entry->body.rz = 33.0f;
            entry->body.ry = 0.0f;
            entry->body.angle = o->facing;
            entry->body.center = o->point_120;
        }
        segment_distance(&self->center, &entry->body.center, seg);
        entry->slot = i;
        entry->dist = seg[4];
        entry->angle = (s32)seg[7];
        n++;
    }
    if (!(w->location & location::OnApron)) {
        for (s32 j = 0; j < 7; j++) {
            u32 obj = A_OBJECTS + 180 * j;
            if (mem_s32(obj + 4) != 25)
                continue;
            u16 obj_flags = mem_u16(obj + 0x20);
            if (!(obj_flags & 4) || !(obj_flags & 0x100))
                continue;
            f32 y = (f32)((f64)mem_f32(obj + 0x48) - 126.0);
            if (w->location & location::BetweenPlaces)
                y = w->pos.y;
            if (!((f64)absf(y - w->pos.y) < 150.0))
                continue;
            Contact *entry = &entries[n];
            entry->body.rx = 60.0f;
            entry->body.rz = 60.0f;
            entry->body.ry = 0.0f;
            entry->body.angle = 0;
            entry->body.center.x = mem_f32(obj + 0x44);
            entry->body.center.y = mem_f32(obj + 0x48);
            entry->body.center.z = mem_f32(obj + 0x4C);
            segment_distance(&self->center, &entry->body.center, seg);
            entry->slot = j + 100;
            entry->dist = seg[4];
            entry->angle = (s32)seg[7];
            n++;
        }
    }
    for (s32 i = 0; i < n - 1; i++) {
        for (s32 k = i + 1; k < n; k++) {
            if (entries[k].dist < entries[i].dist) {
                Contact swap = entries[i];
                entries[i] = entries[k];
                entries[k] = swap;
            }
        }
    }
}

// N64 0x8012C474: pushes the wrestler (and `other`) out of everyone it overlaps. Returns the slot
// of the nearest one it overlapped, or -1. mode 0 only measures; 2 is for an illegal
// man walking back out (state 0x92): pushed 512 (an eighth of a turn) to the side, straight away
// only from a legal man.
s32 wrestler_push_apart(Wrestler *w, Wrestler *other, f32 scale, u32 mask, s32 exclude, s32 mode) {
    if ((mask & 0xFFFF) == 0)
        mask = 0xF00;
    Contact contacts[11];
    move_step_collide(w, contacts);
    s32 nearest_slot = -1;
    Vec3 total_push = {0.0f, 0.0f, 0.0f};
    Wrestler *o = nullptr;
    for (s32 i = 0; i < 10; i++) {
        if (contacts[i].slot == -1)
            continue;
        if (contacts[i].slot == exclude)
            continue;
        f32 reach = body_radius_toward(&contacts[10].body, &contacts[i].body.center);
        reach = reach + body_radius_toward(&contacts[i].body, &contacts[10].body.center);
        f32 overlap = -1.0f;
        if (contacts[i].slot < 4) {
            o = &g_wrestlers[contacts[i].slot];
            if (o->action_flags & action_flags::Down)
                reach = (f32)((f64)reach + 20.0);
            else if (((o->pose_flags & pose_flags::InMove) || (o->location & location::CageWall)) && !(o->pose_flags & pose_flags::Sliding) && pose_lying(o))
                reach = (f32)((f64)reach + 20.0);
        }
        if (contacts[i].dist <= reach)
            overlap = reach - contacts[i].dist;
        if ((f64)overlap == -1.0)
            continue;
        if (mode != 0) {
            Vec3 push;
            if (w->location & location::CageWall) {
                vec_from_angle(angle_add(contacts[i].angle, 2048), overlap, &push);
                f32 up;
                if (w->joint_zone & 1) {
                    up = push.x;
                    push.x = 0.0f;
                } else {
                    up = push.z;
                    push.z = 0.0f;
                }
                push.y = up;
                push.x = push.x / scale;
                push.z = push.z / scale;
                push.y = push.y / scale;
                if (w->state == state::DropDown)
                    push.y = 0.0f;
                wrestler_translate(w, &push);
                if (other)
                    wrestler_translate(other, &push);
            } else {
                s32 push_angle =
                    abs_i(angle_diff(w->facing, contacts[i].angle)) < 512 ? w->facing : contacts[i].angle;
                if (mode == 2) {
                    if (contacts[i].slot < 4 && (o->role_flags & role_flags::Legal))
                        push_angle = contacts[i].angle;
                    else
                        push_angle = angle_add(contacts[i].angle, -512);
                }
                vec_from_angle(angle_add(push_angle, 2048), overlap, &push);
                if (mask & 0x300)
                    push.x = push.x / scale;
                else
                    push.x = 0.0f;
                if (mask & 0xC00)
                    push.z = push.z / scale;
                else
                    push.z = 0.0f;
                push.y = 0.0f;
                vec_add(&total_push, &push, &total_push);
            }
        }
        if (nearest_slot == -1)
            nearest_slot = contacts[i].slot;
        if (contacts[i].slot >= 100)
            w->contact = contacts[i].slot;
    }
    if (nearest_slot == -1 || mode == 0 || (w->location & location::CageWall))
        return nearest_slot;
    if (15.0 <= (f64)vec2_len(total_push.x, total_push.z)) {
        vec_normalize(&total_push);
        vec_scale(&total_push, 7.5f, &total_push);
    }
    wrestler_translate(w, &total_push);
    if (other)
        wrestler_translate(other, &total_push);
    return nearest_slot;
}

// N64 0x8012C00C
s32 wrestler_slide(Wrestler *w, f32 scale) { return wrestler_push_apart(w, nullptr, scale, 0, -1, 1); }

// N64 0x80131BD0: moves the wrestler and its joints.
void wrestler_translate(Wrestler *w, const Vec3 *delta) {
    vec_add(&w->pos, delta, &w->pos);
    for (s32 k = 1; k < 20; k++) {
        Vec3 *joint = wrestler_joint(w, k - 1);
        vec_add(joint, delta, joint);
    }
}

// N64 0x8012DDD8: the floor under (x, z).
// - The floor: the first wall of the arena's floor table (0x8014DA6C by arena, 20-byte entries
//   {group, area by ring zone x 4}) that a drop from y 10000 to -10000 crosses.
// - *area (when given) gets that entry's collision set for the point's ring zone (0 for none).
// - Returns the height of y 0 above the wall's plane (absolute), or 0.
f32 arena_area_lookup(f32 x, f32 z, u32 *area) {
    Vec3 top = {x, 10000.0f, z}, bottom = {x, -10000.0f, z};
    s32 arena = mem_s32(A_ARENA);
    u32 entry = mem_u32(0x8014DA6C + 4u * (u32)(arena < arena_id::FirstBackstage ? 0 : arena - 9));
    u32 hit_wall = 0;
    if (entry) {
        for (;;) {
            u32 group = mem_u32(entry);
            if (group) {
                for (u32 wall = mem_u32(group);; wall = mem_u32(wall + WALL_NEXT)) {
                    if (segment_hit(&top, &bottom, wall, nullptr, nullptr, 0)) {
                        hit_wall = wall;
                        break;
                    }
                    if (wall == mem_u32(group + 4))
                        break;
                }
                if (hit_wall)
                    break;
            } else if (!mem_u32(entry + 4)) {
                break;
            }
            entry += 20;
        }
    }
    if (!hit_wall) {
        if (area)
            *area = 0;
        return 0.0f;
    }
    if (area)
        *area = mem_u32(entry + 4 + 4u * (u32)ring_zone_of(&top));
    top.y = 0.0f;
    Vec3 corner;
    vec_from_s16_mem(hit_wall, &corner);
    Vec3 normal = wall_normal(hit_wall);
    return absf(plane_distance(&corner, &normal, &top));
}

// N64 0x8012ED58: which way a wall faces, as the direction bits a slide may use.
// - Within 2 degrees of the axis at 0x8014D19C (|cos| above 0.99939): 0x300.
// - Within 2 degrees of square to it: 0xC00.
// - Else 0xF00.
// The axis reads (0, 0, 1) in the image, so 0x300 is a wall facing along z and 0xC00 one facing
// along x.
u16 wall_push_mask(const Vec3 *normal) {
    Vec3 axis = {mem_f32(0x8014D19C), mem_f32(0x8014D1A0), mem_f32(0x8014D1A4)};
    f64 cos_axis = (f64)absf(vec_cos_angle(normal, &axis));
    u16 push_mask = 0xF00;
    if (0.999390827 < cos_axis)
        push_mask = 0x300;
    if (cos_axis < 0.034899496)
        push_mask = 0xC00;
    return push_mask;
}

// N64 0x8012C070: wrestler_push_apart with a direction mask (the pushes it may make).
s32 wrestler_move_step_b(Wrestler *w, u16 mask, f32 scale) { return wrestler_push_apart(w, nullptr, scale, mask, -1, 1); }

// N64 0x8012C420: wrestler_push_apart (mode 1) for w against `other`, with mask's low half.
// - Up to the animation's pair frame (anim_player.pair_free_frame): `other` is excluded from
//   the push-out but moved with w.
// - After it: the push-out runs alone (other null, no exclusion).
// No caller found.
s32 wrestler_push_apart_window(Wrestler *w, Wrestler *other, f32 scale, u32 mask) {
    s32 exclude;
    if (w->anim_player.pair_free_frame < w->anim_frame) {
        other = nullptr;
        exclude = -1;
    } else {
        exclude = other->slot;
    }
    return wrestler_push_apart(w, other, scale, mask & 0xFFFF, exclude, 1);
}

}  // namespace nm

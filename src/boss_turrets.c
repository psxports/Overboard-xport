#include "scene_matrices.h"
#include "fixed_angles.h"
#include "boss_turrets.h"
#include "game_random.h"
#include "session.h"
#include "psx.h"
#include "game_signatures.h"
#include "draft_signatures.h"
#include "native_extra_signatures.h"
#include "native_runtime.h"
#include "decomp_208_signatures.h"
#include <string.h>

typedef struct
{
    uint32 shape, node;
    uint16 initial_angle, minimum, maximum;
} TURRET_CONFIG;

typedef struct
{
    uint16 angle, health;
    sint16 speed;
} TURRET;

typedef struct
{
    uint8 count;
    uint8 directions[4];
    uint8 destinations[4];
} BOSS_ROUTE;

static TURRET turrets[4];
static const TURRET_CONFIG mounts[4] = {
    {66008, 65994, 0, 0, 16383},
    {66011, 66000, 20480, 16384, 32767},
    {66010, 65998, 40960, 32768, 49151},
    {66009, 65996, 61440, 49152, 65535}
};
static const uint32 debris_nodes[12] = {
    65986, 65988, 65989, 65983, 65984, 65985,
    65980, 65981, 65982, 65977, 65978, 65979
};
static const sint32 movement_x[4] = {0, 1800, 0, -1800};
static const sint32 movement_z[4] = {-1800, 0, 1800, 0};
static const BOSS_ROUTE routes[9] = {
    {2, {1, 2}, {2, 4}},
    {2, {1, 2}, {3, 5}},
    {2, {2, 3}, {6, 2}},
    {2, {1, 2}, {5, 7}},
    {4, {0, 1, 2, 3}, {2, 6, 8, 4}},
    {3, {0, 2, 3}, {3, 9, 5}},
    {2, {0, 1}, {4, 8}},
    {3, {0, 1, 3}, {5, 9, 7}},
    {2, {0, 3}, {6, 8}}
};

void boss_turrets_reset(void)
{
    memset(turrets, 0, sizeof(turrets));
}

uint32 boss_turrets_alive(void)
{
    return turrets[0].health | turrets[1].health | turrets[2].health | turrets[3].health;
}

uint32 boss_turrets_tick(uint32 object, uint32 context, uint32 time)
{
    FUNCTION_MARKER(0x8009B7A8, "GAME.BIN");
    uint32 local = ob_draft_scratch_acquire(56);
    ob_set_object_time(r_u32(object + 44), time);
    uint32 state = r_u32(object + 288);
    if (state == 2) goto finish;
    if (state == 3)
    {
        uint32 node = sub_800437C4(r_u32(r_u32(object + 44) + 12), 66002);
        ob_set_object_time(node, time);
        if ((sint32)time >= r_s32(object + 316))
        {
            uint32 shape = sub_800437C4(object, 66012);
            ob_main_80044080(shape, 0x800662CC);
            set_node_velocity(node, (SCENE_VELOCITY){0}); set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
            w_u32(object + 288, 29); ob_game_800A2C8C(object);
        }
        else
        {
            ob_game_800A2558(node, time, 1, 75, 700, 800);
            ob_game_800A2558(r_u32(object + 44), time, 1, 75, 700, 800);
            SCENE_VELOCITY velocity = node_velocity(node);
            velocity.y += 500;
            set_node_velocity(node, velocity);
            for (uint32 i = 0; i < 12; ++i)
            {
                node = sub_800437C4(r_u32(r_u32(object + 44) + 12), debris_nodes[i]);
                ob_game_800A2558(node, time, 2, 75, 100, 100);
                ob_game_800B8818(node, 100, 0, time);
            }
        }
        goto finish;
    }
    if (state == 29)
    {
        for (uint32 i = 0; i < 12; ++i)
        {
            ob_game_800B8818(sub_800437C4(r_u32(r_u32(object + 44) + 12), debris_nodes[i]), 100, 0, time);
        }
        goto finish;
    }
    uint32 position = sub_80045464(r_u32(object + 44), time);
    uint32 row = 0x800CBA20 + r_s16(object + 326) * 104;
    (void)vector_polar(r_u32(row + 8) - r_u32(position + 8), r_u32(row) - r_u32(position));
    uint32 player = sub_80045464(r_u32(r_u32(0x8006C134) + 44), time);
    for (uint32 i = 0; i < 4; ++i)
    {
        uint32 node = sub_800437C4(r_u32(r_u32(object + 44) + 12), mounts[i].node);
        position = sub_80045464(node, time);
        POLAR_VECTOR polar = vector_polar(r_u32(player + 8) - r_u32(position + 8), r_u32(player) - r_u32(position));
        if (r_u32(object + 288) == 31)
        {
            TURRET *turret = &turrets[i];
            if (r_s32(object + 316) < (sint32)time)
            {
                sint32 delta = (sint16)(polar.angle - (uint32)turret->angle);
                if (delta < 0) delta = -delta;
                if (delta < 500) { w_u32(object + 288, 30); w_u32(object + 316, time + 750); }
            }
            uint32 movement = (time - r_u32(object + 28)) * turret->speed;
            if ((sint32)movement < 0)
            {
                uint32 limit = (uint32)turret->angle - mounts[i].minimum;
                if (0 - movement >= limit) { turret->speed = 6; movement = limit; }
            }
            else
            {
                uint32 limit = (uint32)mounts[i].maximum - (uint32)turret->angle;
                if (movement >= limit) { turret->speed = -6; movement = limit; }
            }
            uint32 angle = (uint32)turret->angle + movement;
            turret->angle = (uint16)angle;
            uint32 matrix = ob_game_800AD6E0(local + 24, (sint16)angle);
            sub_80045848(node, matrix);
        }
    }
    position = sub_80045464(r_u32(object + 44), time);
    POLAR_VECTOR polar = vector_polar(r_u32(player + 8) - r_u32(position + 8), r_u32(player) - r_u32(position));
    if (!r_u32(object + 288))
    {
        set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){0});
        sint32 angle = r_s16(r_u32(r_u32(object + 108)) + 26);
        ob_game_800B7C7C(r_u32(object + 120), 12, 4);
        w_u8(r_u32(object + 120) + 113, 4);
        for (uint32 i = 0; i < 4; ++i)
        {
            if (i) { uint32 animation = r_u32(object + 120); w_u8(animation + 113, r_u8(animation + 113) + 1); }
            boss_turrets_fire(object, 1, angle, time);
        }
        w_u32(object + 288, 31); w_u16(object + 308, 150);
        sint32 elapsed = (sint32)(time - r_u32(object + 332));
        w_u32(object + 316, time + 750);
        w_u32(object + 284, elapsed > 50000 ? time + 400 : time + ((sint32)(50000 - (uint32)elapsed) >> 3) + 400);
    }
    ob_game_800B7C7C(r_u32(object + 120), 7, 4);
    uint32 side = ((((sint16)polar.angle + 0x2000) >> 14) & 3) * 3, phase = time & 0x1C00;
    if (phase == 3072 || phase == 2048 || phase == 1024)
    {
        w_u8(r_u32(object + 120) + 112, side + (phase / 1024 - 1));
        boss_turrets_fire(object, 0, 0, time);
    }
    if (r_s32(object + 284) < (sint32)time)
    {
        w_u32(object + 316, time + 250);
        uint32 state_index = r_u8(object + 339);
        if (state_index < 1u || state_index > 9u)
            ob_native_missing(0x8009B7A8u, 9u, state_index);
        const BOSS_ROUTE *route = &routes[state_index - 1u];
        uint32 choice = (scene_random15() >> 3) % route->count;
        uint32 index = route->directions[choice];
        uint32 next = route->destinations[choice];
        set_node_velocity(r_u32(object + 44), (SCENE_VELOCITY){
            (uint32)movement_x[index], 0, (uint32)movement_z[index]});
        w_u32(object + 288, 0); w_u16(object + 308, 2702); w_u8(object + 339, next);
    }
    if (r_u32(object + 288) == 30)
    {
        if (r_s32(object + 316) < (sint32)time) { w_u32(object + 316, time + 250); w_u32(object + 288, 31); }
        else
        {
            uint32 direction = polar.angle >> 14;
            if ((sint16)turrets[direction].health > 0)
            {
                ob_game_800B7C7C(r_u32(object + 120), 0, 0);
                w_u8(r_u32(object + 120) + 113, direction);
                boss_turrets_fire(object, 1, (sint16)turrets[direction].angle, time);
            }
        }
    }
finish:;
    sint32 interval = r_s16(object + 308);
    w_u32(object + 28, time);
    uint32 result = ob_game_800BCB90(object, 0, time + interval);
    ob_draft_scratch_release(local);
    return result;
}

uint32 boss_turrets_fire(uint32 object, uint32 side, uint32 angle, uint32 time)
{
    FUNCTION_MARKER(0x8009BF8C, "GAME.BIN");
    uint32 child = ob_game_800B5CB4(object, (uint8)side, (sint16)angle, time), result = child;
    if (child)
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            result = sub_800465E8(r_u32(child + 52), r_u32(0x800C84A0 + i * 4));
        }
    }
    return result;
}

uint32 boss_turrets_init(uint32 unused, uint32 object, uint32 time)
{
    FUNCTION_MARKER(0x8009C428, "GAME.BIN");
    uint32 attributes = ob_draft_scratch_acquire(88);
    w_u32(attributes, 0);
    ob_game_800C0F70(attributes, 1000, 5000);
    w_u32(attributes + 32, 1000);
    w_u32(attributes + 36, 0x4000000);
    w_u32(attributes + 40, 0);
    w_u32(attributes + 44, 0x1090C420);
    w_u32(attributes + 48, 0x1090C420);
    w_u32(attributes + 52, 0);
    w_u32(attributes + 56, 0);
    w_u32(attributes + 60, 0x1090C420);
    w_u32(attributes + 64, 0);
    w_u32(attributes + 68, 0);
    w_u32(attributes + 72, object);
    w_u32(attributes + 80, 0x8009C2C8);
    for (uint32 index = 0; index < 4; ++index)
    {
        uint32 identifier = mounts[index].node;
        w_u32(attributes + 76, index);
        w_u32(attributes + 4, identifier);
        uint32 result = sub_80046184(object, attributes, time);
        w_u32(0x800C84A0 + index * 4, result);
        turrets[index].health = 16000;
        turrets[index].speed = 6;
        turrets[index].angle = mounts[index].initial_angle;
    }
    w_u32(object + 288, 31);
    uint32 result = time + 2500;
    w_u32(object + 284, result);
    ob_draft_scratch_release(attributes);
    return result;
}

uint32 boss_turret_hit(uint32 object, uint32 record, uint32 time)
{
    FUNCTION_MARKER(0x8009C2C8, "GAME.BIN");
    ob_set_object_time(r_u32(object + 44), time);
    if (r_u32(record + 28) & 0x10904400)
    {
        uint32 source = r_u32(record + 52);
        uint32 index = r_u32(record + 44);
        sint32 rate = (sint16)ob_game_800B8FBC(object, source);
        if (rate)
        {
            if (index >= 4u)
                ob_native_missing(0x8009C2C8u, 4u, index);
            uint32 part = sub_800437C4(object, mounts[index].shape);
            TURRET *turret = &turrets[index];
            uint32 damage = (uint32)rate << 6;
            turret->health = (uint16)(turret->health - damage);
            w_u16(part + 56, r_u16(part + 56) | 0x4000);
            uint32 total = level_hud.health;
            sint32 remaining = (sint16)turret->health;
            level_hud.health = total - damage;
            if (remaining < 0)
            {
                turret->health = 0;
                ob_main_80044080(part, 0x800662CC);
                uint32 node = r_u32(object + 44);
                uint32 identifier = mounts[index].node;
                part = sub_800437C4(r_u32(node + 12), identifier);
                ob_draft_unresolved_call(0x800A2558, 6, part, time, 5, 50, 400, 400);
                sub_80046544(r_u32(record + 8));
            }
        }
    }
    return (uint32)sub_80047FF0(record);
}

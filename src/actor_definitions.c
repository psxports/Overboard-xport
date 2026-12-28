#include <string.h>
#include <stdio.h>

#include "actor_definitions.h"
#include "boss_behavior.h"
#include "actors.h"
#include "heap_blocks.h"
#include "scene_matrices.h"
#include "xport.h"
#include "sprite_packets.h"
#include "psx.h"
#include "native_runtime.h"
#include "actor_motion.h"
#include "ship_ai.h"
#include "emplacement.h"
#include "triggers.h"
#include "collectibles.h"
#include "particle_effects.h"

static const ACTOR_DEFAULTS actor_defaults[] = {
    {27000, 11000, 4000,  2048,  3000},
    {27000, 11000, 4000,  8192,  3000},
    {27000, 11000, 4000,  8192,  3000},
    {27000, 11000, 4000,  2048,  3000},
    {54000, 11000, 3500,  25600, 3000},
    {54000, 11000, 3500,  8192,  3000},
    {54000, 11000, 3500,  8192,  3000},
    {27000, 11000, 4000,  1024,  3000},
    {27000, 11000, 4000,  1,     3000},
    {11000, 11000, 0,     1,     0   },
    {27000, 11000, 4000,  1280,  3000},
    {27000, 11000, 4000,  1280,  3000},
    {27000, 11000, 0,     16320, 0   },
    {27000, 11000, 4000,  8192,  3000},
    {27000, 11000, 50000, 1,     1000},
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     8192,  0   },
    {11000, 11000, 0,     6144,  0   },
    {20000, 60,    2000,  25600, 3000},
    {11000, 11000, 0,     1,     0   },
    {11000, 11000, 0,     1,     0   },
    {55000, 11000, 1500,  3072,  500 },
    {27000, 11000, 0,     2048,  0   },
    {27000, 11000, 4000,  8192,  3000},
    {20000, 11000, 2000,  16000, 3000},
    {55000, 11000, 1500,  2560,  500 },
    {55000, 11000, 0,     3072,  400 },
    {27000, 11000, 4000,  3840,  1500},
    {55000, 11000, 1500,  3072,  500 },
    {55000, 8000,  0,     3840,  400 },
    {27000, 11000, 4000,  3072,  3000},
    {55000, 11000, 1500,  3072,  500 },
    {55000, 11000, 100,   3072,  500 },
    {27000, 11000, 4000,  2560,  3000},
    {55000, 11000, 0,     2560,  900 },
    {27000, 11000, 4000,  2560,  3000},
    {55000, 11000, 100,   3072,  500 },
    {0,     0,     0,     16320, 0   },
    {55000, 11000, 2000,  2048,  300 },
    {20000, 11000, 2000,  19200, 3000},
    {27000, 11000, 4000,  1,     3000},
    {15000, 11000, 2000,  2048,  0   },
    {27000, 11000, 4000,  2048,  3000},
    {27000, 11000, 4000,  1,     3000},
    {27000, 11000, 1,     1024,  1   },
    {44000, 11000, 1,     512,   3000},
    {54000, 11000, 3500,  51200, 3000},
};

static const ACTOR_MOTION actor_motion[] = {
    {1500, 2,  14,  10 },
    {1500, 2,  140, 100},
    {1500, 2,  140, 100},
    {600,  5,  1,   1  },
    {0,    0,  14,  10 },
    {0,    0,  14,  10 },
    {0,    0,  14,  10 },
    {1500, 2,  14,  10 },
    {5000, 10, 25,  10 },
    {1500, 2,  14,  10 },
    {1500, 2,  14,  10 },
    {1500, 2,  140, 100},
    {1500, 2,  140, 100},
    {1500, 2,  140, 100},
    {1500, 2,  14,  10 },
    {2200, 3,  14,  10 },
    {1500, 2,  140, 100},
    {1500, 2,  140, 100},
    {1000, 25, 10,  2  },
    {2200, 3,  14,  10 },
    {2200, 5,  20,  15 },
    {1800, 2,  14,  10 },
    {2200, 3,  17,  10 },
    {2200, 5,  20,  15 },
    {1500, 2,  14,  10 },
    {1800, 3,  14,  10 },
    {1700, 3,  14,  10 },
    {1500, 2,  14,  10 },
    {2200, 5,  20,  15 },
    {1500, 2,  14,  10 },
    {2200, 3,  14,  10 },
    {2200, 3,  14,  10 },
    {1500, 25, 10,  2  },
    {1500, 2,  14,  10 },
    {3500, 8,  20,  20 },
    {1500, 2,  140, 100},
    {1500, 2,  30,  100},
    {1500, 2,  14,  14 },
    {1500, 6,  8,   8  },
    {2200, 50, 14,  12 },
};

static const uint32 muzzle_ids[] = {
    65710, 65710, 65811, 65804, 65803, 65802, 65807, 65622, 65621, 65620, 65619, 65626, 65625, 65624, 65623, 66052, 66055, 65859, 65855, 65853, 65851, 65849, 65931, 65922, 65837, 65864, 65601, 65600, 65599, 65598, 65597, 65596, 65595, 65594, 65553, 65554, 65555, 65556, 65579, 65538, 65872, 65871, 65589, 65588, 65587, 65586, 65829, 65895, 65868, 65766, 65823, 65543, 65986, 65988, 65989, 65983, 65984, 65985, 65980, 65981, 65982, 65977, 65978, 65979, 65995, 66001, 65999, 65997, 66006, 66003, 66004, 66005, 65715, 65567, 65566, 65565, 65564, 65563, 65562, 65561, 65560, 65548, 65693, 65773, 65774, 65796, 65702, 65652, 65651, 65681, 65679, 65789, 65816, 65888, 65906,
};

static uint16 muzzle_angles[138];

void reset_muzzle_angles(void)
{
    static const uint16 initial[] = {
        0, 0, 32768, 0, 49152, 0, 16384, 0, 49152, 0, 16384, 0, 0, 0, 54613, 10923, 32768, 0, 0, 0, 49152, 49152, 49152, 49152, 16384, 16384, 16384, 16384, 0, 0, 0, 0, 0, 0, 0, 16384, 32768, 49152, 0, 0, 32768, 0, 0, 0, 0, 0, 24576, 16384, 8192, 0, 57344, 49152, 40960, 32768, 20480, 28672, 36864, 45056, 32768, 0, 0, 0, 0, 0, 32768, 0, 0, 16384, 32768, 49152, 0, 0, 0, 0, 0, 0, 32768, 0, 0, 0, 0, 0, 0, 16384, 16384, 16384, 32768, 32768, 32768, 49152, 49152, 49152, 0, 0, 0, 0, 0, 16384, 32768, 49152, 0, 0, 49152, 49152, 49152, 49152, 16384, 16384, 16384, 16384, 0, 0, 0, 0, 49152, 0, 16384, 0, 0, 0, 0, 0, 49152, 0, 16384, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    };
    memcpy(muzzle_angles, initial, sizeof(initial));
}

static ACTOR_MODEL actor_models[] = {
    {&actor_motion[1],  {0, 2346, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  64,  128},
    {&actor_motion[0],  {2465, 2466, 0, 0},                   {&muzzle_ids[0], &muzzle_ids[1]},   {&muzzle_angles[8], &muzzle_angles[10]},    {1, 1},  100, 128},
    {NULL,              {0, 2467, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {NULL,              {0, 2765, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {&actor_motion[1],  {2340, 2341, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  64,  128},
    {&actor_motion[2],  {2273, 2274, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  64,  128},
    {&actor_motion[3],  {2763, 2764, 0, 0},                   {&muzzle_ids[2], NULL},             {&muzzle_angles[12], NULL},                 {1, 0},  100, 128},
    {NULL,              {0, 41, 0, 0},                        {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {1574, 1575, 1576, 0},                {NULL, NULL},                       {NULL, NULL},                               {0, 0},  0,   0  },
    {NULL,              {3575, 3575, 3575, 0},                {NULL, NULL},                       {NULL, NULL},                               {0, 0},  0,   0  },
    {&actor_motion[4],  {4668, 4669, 0, 0},                   {&muzzle_ids[15], &muzzle_ids[16]}, {&muzzle_angles[28], &muzzle_angles[30]},   {1, 1},  255, 32 },
    {NULL,              {0, 4672, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 32 },
    {NULL,              {4670, 4671, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 32 },
    {&actor_motion[5],  {3128, 3127, 0, 0},                   {&muzzle_ids[17], &muzzle_ids[18]}, {&muzzle_angles[32], &muzzle_angles[34]},   {1, 4},  255, 0  },
    {&actor_motion[6],  {3130, 3129, 0, 0},                   {&muzzle_ids[25], &muzzle_ids[25]}, {&muzzle_angles[44], &muzzle_angles[44]},   {1, 1},  128, 128},
    {&actor_motion[7],  {0, 2288, 2289, 2290},                {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {&actor_motion[7],  {0, 2291, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {&actor_motion[7],  {0, 2292, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {NULL,              {0, 1447, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {&actor_motion[8],  {1473, 1474, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {NULL,              {4035, 4036, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {4037, 4038, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {287, 286, 288, 289},                 {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {0, 340, 341, 0},                     {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {2708, 2709, 2711, 2710},             {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {&actor_motion[9],  {2766, 2767, 0, 0},                   {&muzzle_ids[3], NULL},             {&muzzle_angles[14], NULL},                 {3, 0},  100, 128},
    {&actor_motion[10], {2778, 2779, 0, 0},                   {&muzzle_ids[6], NULL},             {&muzzle_angles[18], NULL},                 {1, 0},  100, 128},
    {&actor_motion[11], {0, 163, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 32 },
    {NULL,              {0, 270, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  0,   0  },
    {&actor_motion[12], {0, 2444, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  64,  128},
    {&actor_motion[13], {0, 348, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  64,  128},
    {NULL,              {0, 178, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  20,  1  },
    {NULL,              {0, 3618, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  8,   8  },
    {NULL,              {0, 255, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  0,   0  },
    {NULL,              {0, 2486, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  0,   0  },
    {NULL,              {0, 2487, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  0,   0  },
    {&actor_motion[14], {0, 178, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  80,  32 },
    {NULL,              {325, 0, 326, 327},                   {&muzzle_ids[26], NULL},            {&muzzle_angles[46], NULL},                 {8, 0},  255, 64 },
    {NULL,              {2328, 0, 2329, 327},                 {&muzzle_ids[26], NULL},            {&muzzle_angles[46], NULL},                 {8, 0},  255, 64 },
    {NULL,              {200, 0, 201, 202},                   {&muzzle_ids[34], NULL},            {&muzzle_angles[54], NULL},                 {4, 0},  255, 255},
    {NULL,              {259, 0, 260, 202},                   {&muzzle_ids[38], NULL},            {&muzzle_angles[58], NULL},                 {1, 0},  255, 255},
    {NULL,              {129, 130, 131, 133},                 {&muzzle_ids[39], NULL},            {&muzzle_angles[60], NULL},                 {1, 0},  255, 255},
    {NULL,              {3264, 3265, 3266, 133},              {&muzzle_ids[40], &muzzle_ids[41]}, {&muzzle_angles[62], &muzzle_angles[64]},   {1, 1},  255, 255},
    {NULL,              {300, 301, 302, 133},                 {&muzzle_ids[42], NULL},            {&muzzle_angles[66], NULL},                 {4, 0},  255, 255},
    {NULL,              {2821, 2822, 2823, 133},              {&muzzle_ids[46], NULL},            {&muzzle_angles[70], NULL},                 {1, 0},  255, 255},
    {NULL,              {3552, 3553, 3554, 133},              {&muzzle_ids[47], NULL},            {&muzzle_angles[72], NULL},                 {1, 0},  255, 255},
    {NULL,              {3247, 0, 3248, 202},                 {&muzzle_ids[48], NULL},            {&muzzle_angles[74], NULL},                 {1, 0},  255, 255},
    {NULL,              {2606, 0, 2607, 202},                 {&muzzle_ids[49], NULL},            {&muzzle_angles[76], NULL},                 {1, 0},  255, 255},
    {NULL,              {2803, 2804, 162, 133},               {&muzzle_ids[50], NULL},            {&muzzle_angles[78], NULL},                 {1, 0},  255, 255},
    {NULL,              {160, 161, 0, 0},                     {&muzzle_ids[51], NULL},            {&muzzle_angles[2], NULL},                  {1, 0},  255, 255},
    {NULL,              {160, 161, 0, 0},                     {&muzzle_ids[51], NULL},            {&muzzle_angles[2], NULL},                  {1, 0},  255, 255},
    {NULL,              {160, 161, 0, 0},                     {&muzzle_ids[51], NULL},            {&muzzle_angles[2], NULL},                  {1, 0},  255, 255},
    {NULL,              {160, 161, 0, 0},                     {&muzzle_ids[51], NULL},            {&muzzle_angles[0], NULL},                  {1, 0},  255, 255},
    {NULL,              {4153, 4154, 0, 0},                   {&muzzle_ids[52], &muzzle_ids[64]}, {&muzzle_angles[80], &muzzle_angles[92]},   {12, 8}, 255, 32 },
    {NULL,              {0, 275, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 283, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 284, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 285, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 2330, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 2337, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 2338, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 2339, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 64 },
    {NULL,              {0, 2992, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {&actor_motion[15], {0, 2747, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  16,  128},
    {&actor_motion[16], {0, 3313, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  80,  32 },
    {NULL,              {0, 3314, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  80,  32 },
    {&actor_motion[17], {0, 311, 311, 310},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  64,  128},
    {&actor_motion[18], {2521, 2522, 0, 0},                   {NULL, &muzzle_ids[72]},            {NULL, &muzzle_angles[100]},                {0, 1},  255, 32 },
    {&actor_motion[19], {215, 216, 0x00010021, 0x00010023},   {&muzzle_ids[73], &muzzle_ids[77]}, {&muzzle_angles[102], &muzzle_angles[106]}, {4, 4},  16,  128},
    {&actor_motion[20], {188, 189, 0x0001000E, 0},            {&muzzle_ids[81], NULL},            {&muzzle_angles[110], NULL},                {1, 0},  16,  128},
    {&actor_motion[21], {2445, 2446, 0x000100A1, 0},          {&muzzle_ids[82], NULL},            {&muzzle_angles[112], NULL},                {1, 0},  100, 128},
    {&actor_motion[22], {2696, 2697, 0x000100F0, 0x000100F2}, {&muzzle_ids[83], &muzzle_ids[84]}, {&muzzle_angles[114], &muzzle_angles[116]}, {1, 1},  16,  128},
    {&actor_motion[23], {2755, 2756, 0x00010107, 0},          {&muzzle_ids[85], NULL},            {&muzzle_angles[118], NULL},                {1, 0},  16,  128},
    {&actor_motion[24], {2461, 2462, 0x000100AA, 0},          {&muzzle_ids[86], NULL},            {&muzzle_angles[120], NULL},                {1, 0},  100, 128},
    {&actor_motion[25], {2248, 2249, 0x00010076, 0x00010078}, {&muzzle_ids[87], &muzzle_ids[88]}, {&muzzle_angles[122], &muzzle_angles[124]}, {1, 1},  16,  128},
    {&actor_motion[26], {2385, 2386, 0, 0},                   {&muzzle_ids[89], &muzzle_ids[90]}, {&muzzle_angles[126], &muzzle_angles[128]}, {1, 1},  16,  128},
    {&actor_motion[27], {2731, 2732, 0x00010101, 0},          {&muzzle_ids[91], NULL},            {&muzzle_angles[130], NULL},                {1, 0},  100, 128},
    {&actor_motion[28], {2797, 2798, 0x0001011B, 0},          {&muzzle_ids[92], NULL},            {&muzzle_angles[132], NULL},                {1, 0},  16,  128},
    {&actor_motion[29], {3497, 3498, 0x00010163, 0},          {&muzzle_ids[93], NULL},            {&muzzle_angles[134], NULL},                {1, 0},  100, 128},
    {&actor_motion[30], {3585, 3586, 0, 0},                   {&muzzle_ids[94], NULL},            {&muzzle_angles[136], NULL},                {1, 0},  16,  128},
    {&actor_motion[39], {1065, 1066, 0x00010060, 0x00010062}, {&muzzle_ids[7], &muzzle_ids[11]},  {&muzzle_angles[20], &muzzle_angles[24]},   {4, 4},  16,  128},
    {&actor_motion[39], {1065, 5978, 0x00010060, 0x00010062}, {&muzzle_ids[7], &muzzle_ids[11]},  {&muzzle_angles[20], &muzzle_angles[24]},   {4, 4},  16,  128},
    {NULL,              {0, 0, 0, 0},                         {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {&actor_motion[31], {0, 2677, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  16,  128},
    {NULL,              {0, 615, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {0, 624, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {&actor_motion[32], {3604, 3605, 0, 0},                   {&muzzle_ids[22], &muzzle_ids[23]}, {&muzzle_angles[38], &muzzle_angles[40]},   {1, 1},  255, 32 },
    {NULL,              {227, 228, 0, 0},                     {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 8  },
    {NULL,              {0, 229, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 8  },
    {&actor_motion[33], {3555, 3556, 0, 0},                   {NULL, NULL},                       {NULL, NULL},                               {0, 0},  100, 128},
    {NULL,              {0, 178, 0, 0},                       {NULL, NULL},                       {NULL, NULL},                               {0, 0},  80,  32 },
    {&actor_motion[34], {0, 2263, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  128, 128},
    {&actor_motion[35], {0, 3030, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  128, 128},
    {NULL,              {0, 44, 0, 0},                        {NULL, NULL},                       {NULL, NULL},                               {0, 0},  128, 128},
    {&actor_motion[36], {0, 2417, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {NULL,              {0, 2418, 0, 0},                      {NULL, NULL},                       {NULL, NULL},                               {0, 0},  255, 255},
    {&actor_motion[37], {0, 2641, 2642, 2643},                {NULL, NULL},                       {NULL, NULL},                               {0, 0},  128, 128},
    {&actor_motion[38], {3002, 3003, 0, 0},                   {&muzzle_ids[24], NULL},            {&muzzle_angles[42], NULL},                 {1, 0},  128, 128},
};

const ACTOR_DEFINITION actor_definitions[] = {
    {&actor_models[80], 2,  6,   0,    0, 0,     23, 0x04000416, NULL,                          3, 5, 1,  0,   &actor_defaults[47]},
    {&actor_models[81], 2,  6,   0,    0, 0,     23, 0x04000416, NULL,                          3, 5, 1,  0,   &actor_defaults[47]},
    {&actor_models[82], 2,  102, 0,    0, 0,     2,  1,          NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[68], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 0,  17,  &actor_defaults[35]},
    {&actor_models[69], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 0,  17,  &actor_defaults[36]},
    {&actor_models[70], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 0,  17,  &actor_defaults[37]},
    {&actor_models[71], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 15, 17,  &actor_defaults[38]},
    {&actor_models[72], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 15, 17,  &actor_defaults[39]},
    {&actor_models[73], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 15, 17,  &actor_defaults[40]},
    {&actor_models[74], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 3,  17,  &actor_defaults[41]},
    {&actor_models[75], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 3,  17,  &actor_defaults[42]},
    {&actor_models[76], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 3,  17,  &actor_defaults[43]},
    {&actor_models[77], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 12, 17,  &actor_defaults[44]},
    {&actor_models[78], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 12, 17,  &actor_defaults[45]},
    {&actor_models[79], 15, 6,   2,    1, 50,    2,  0x02000217, tick_ai_ship,                  2, 1, 9,  17,  &actor_defaults[46]},
    {&actor_models[63], 15, 6,   2,    1, 50,    2,  533,        tick_ai_ship,                  1, 0, 0,  2,   &actor_defaults[31]},
    {&actor_models[1],  2,  6,   2,    1, 75,    0,  0x02000087, tick_air_actor,                2, 3, 7,  4,   &actor_defaults[0] },
    {&actor_models[2],  2,  6,   2,    0, 250,   0,  0x02000002, tick_air_actor,                2, 3, 7,  4,   NULL               },
    {&actor_models[6],  2,  6,   2,    1, 75,    0,  0x02000087, tick_air_actor,                2, 3, 7,  0,   &actor_defaults[3] },
    {&actor_models[3],  2,  6,   2,    0, 250,   0,  0x02000002, tick_air_actor,                2, 3, 7,  4,   NULL               },
    {&actor_models[19], 2,  6,   2,    0, 30000, 31, 0x12000005, tick_air_actor,                2, 0, 0,  4,   &actor_defaults[8] },
    {&actor_models[97], 2,  1,   0,    1, 150,   2,  7,          tick_mobile_actor,             1, 4, 26, 24,  &actor_defaults[55]},
    {&actor_models[83], 2,  1,   0,    1, 150,   2,  517,        tick_ai_ship,                  1, 0, 0,  18,  &actor_defaults[48]},
    {&actor_models[15], 2,  6,   2,    1, 50,    2,  0x02000007, tick_ground_attachment_motion, 2, 3, 7,  4,   &actor_defaults[7] },
    {&actor_models[16], 2,  6,   2,    0, 50,    2,  0x02000005, tick_moving_trail,             2, 0, 0,  4,   &actor_defaults[7] },
    {&actor_models[17], 2,  6,   2,    0, 50,    2,  5,          tick_moving_trail,             1, 0, 0,  4,   &actor_defaults[7] },
    {&actor_models[92], 2,  1,   0,    1, 150,   2,  7,          tick_mobile_actor,             1, 3, 8,  18,  &actor_defaults[52]},
    {&actor_models[96], 2,  1,   2,    1, 150,   2,  5,          tick_mobile_actor,             1, 0, 0,  32,  &actor_defaults[54]},
    {&actor_models[91], 2,  1,   2,    1, 150,   2,  0x01000007, tick_mobile_actor,             1, 3, 8,  18,  &actor_defaults[51]},
    {&actor_models[67], 2,  6,   4,    0, 250,   2,  4103,       NULL,                          1, 2, 9,  128, &actor_defaults[34]},
    {&actor_models[86], 2,  6,   4,    0, 200,   2,  4103,       tick_actor_36,                 1, 3, 5,  128, &actor_defaults[49]},
    {&actor_models[10], 2,  6,   0,    0, 300,   0,  0x02001006, tick_actor_41,                 2, 2, 9,  128, &actor_defaults[4] },
    {&actor_models[11], 2,  6,   0,    0, 300,   0,  0,          NULL,                          1, 0, 0,  128, NULL               },
    {&actor_models[12], 2,  6,   2,    0, 300,   6,  0,          tick_actor_37,                 1, 0, 0,  128, &actor_defaults[56]},
    {&actor_models[53], 2,  6,   4,    0, 150,   0,  0x00800006, boss_turrets_tick,             1, 2, 0,  128, &actor_defaults[28]},
    {&actor_models[27], 2,  101, 0,    1, 250,   2,  0x00100004, NULL,                          1, 0, 0,  128, &actor_defaults[12]},
    {&actor_models[13], 2,  6,   4,    0, 250,   13, 0x00800002, tick_paired_actor_rotation,    1, 2, 5,  128, &actor_defaults[5] },
    {&actor_models[14], 2,  6,   2,    0, 250,   2,  0x00800002, NULL,                          1, 2, 9,  128, &actor_defaults[6] },
    {&actor_models[37], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 0,  0,   &actor_defaults[15]},
    {&actor_models[38], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 0,  0,   &actor_defaults[16]},
    {&actor_models[39], 13, 6,   1032, 1, 250,   2,  66,         tick_emplacement,              1, 4, 0,  0,   &actor_defaults[17]},
    {&actor_models[40], 13, 6,   1026, 1, 250,   2,  66,         tick_emplacement,              1, 4, 3,  0,   &actor_defaults[18]},
    {&actor_models[41], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 3,  0,   &actor_defaults[19]},
    {&actor_models[42], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 3,  0,   &actor_defaults[20]},
    {&actor_models[43], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 15, 0,   &actor_defaults[21]},
    {&actor_models[44], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 15, 0,   &actor_defaults[22]},
    {&actor_models[45], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 9,  0,   &actor_defaults[23]},
    {&actor_models[46], 13, 6,   1026, 1, 250,   2,  66,         tick_emplacement,              1, 4, 20, 0,   &actor_defaults[24]},
    {&actor_models[47], 13, 6,   1026, 1, 250,   2,  66,         tick_emplacement,              1, 4, 23, 0,   &actor_defaults[25]},
    {&actor_models[48], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 23, 0,   &actor_defaults[26]},
    {&actor_models[49], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 3,  0,   &actor_defaults[27]},
    {&actor_models[50], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 20, 0,   &actor_defaults[27]},
    {&actor_models[51], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 20, 0,   &actor_defaults[27]},
    {&actor_models[52], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 4, 23, 0,   &actor_defaults[27]},
    {&actor_models[32], 2,  6,   2,    0, 3000,  2,  20,         tick_vertical_model_change,    1, 0, 0,  0,   NULL               },
    {&actor_models[64], 2,  6,   0,    1, 150,   2,  0x02002004, NULL,                          2, 0, 0,  128, &actor_defaults[32]},
    {&actor_models[65], 2,  1,   0,    1, 0,     0,  0,          NULL,                          1, 0, 0,  64,  NULL               },
    {&actor_models[29], 2,  6,   2,    1, 250,   2,  20,         tick_rocking_ship,             1, 0, 0,  0,   &actor_defaults[13]},
    {&actor_models[66], 2,  6,   2,    1, 250,   2,  20,         tick_rocking_ship,             1, 0, 0,  0,   &actor_defaults[33]},
    {&actor_models[30], 2,  6,   2,    1, 250,   0,  20,         tick_rocking_ship,             1, 0, 0,  0,   NULL               },
    {&actor_models[0],  2,  6,   2,    1, 250,   0,  20,         NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[4],  2,  6,   2,    1, 250,   2,  0x00800014, tick_trigger_rotation,         1, 0, 0,  0,   &actor_defaults[1] },
    {&actor_models[5],  2,  6,   2,    1, 250,   2,  0x00800014, tick_trigger_rotation,         1, 0, 0,  0,   &actor_defaults[13]},
    {&actor_models[54], 2,  6,   2,    1, 250,   13, 0x48020000, tick_gate,                     4, 0, 0,  0,   &actor_defaults[29]},
    {&actor_models[55], 2,  1,   2,    0, 0,     0,  0,          NULL,                          3, 0, 0,  64,  &actor_defaults[29]},
    {&actor_models[56], 2,  6,   2,    0, 0,     0,  0,          NULL,                          2, 0, 0,  0,   &actor_defaults[29]},
    {&actor_models[57], 2,  1,   2,    0, 0,     0,  0,          NULL,                          1, 0, 0,  64,  &actor_defaults[29]},
    {&actor_models[58], 2,  6,   2,    1, 250,   13, 0x48020000, tick_gate,                     4, 0, 0,  0,   &actor_defaults[30]},
    {&actor_models[59], 2,  1,   2,    0, 0,     0,  0,          NULL,                          3, 0, 0,  64,  &actor_defaults[30]},
    {&actor_models[60], 2,  6,   2,    0, 0,     0,  0,          NULL,                          2, 0, 0,  0,   &actor_defaults[30]},
    {&actor_models[61], 2,  1,   2,    0, 0,     0,  0,          NULL,                          1, 0, 0,  64,  &actor_defaults[30]},
    {&actor_models[31], 2,  101, 0,    0, 150,   2,  4,          NULL,                          1, 0, 0,  128, NULL               },
    {&actor_models[31], 2,  101, 0,    1, 250,   2,  0,          empty_actor_tick,              1, 0, 0,  128, NULL               },
    {&actor_models[23], 2,  6,   2,    1, 250,   0,  0,          NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[18], 2,  6,   0,    0, 250,   0,  0,          NULL,                          1, 0, 0,  128, NULL               },
    {&actor_models[84], 2,  3,   2,    0, 250,   0,  0,          NULL,                          1, 0, 0,  64,  NULL               },
    {&actor_models[85], 2,  4,   2,    0, 250,   0,  0,          NULL,                          2, 0, 0,  0,   NULL               },
    {&actor_models[87], 2,  6,   2,    1, 150,   0,  0x02001000, tick_actor_159,                2, 0, 0,  0,   NULL               },
    {&actor_models[88], 2,  1,   2,    1, 0,     0,  0,          NULL,                          1, 0, 0,  64,  NULL               },
    {&actor_models[22], 15, 6,   2,    0, 0,     0,  0x00400000, NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[28], 2,  6,   2,    1, 500,   2,  32788,      tick_map_collectible,          1, 0, 0,  0,   NULL               },
    {&actor_models[36], 15, 101, 0,    0, 250,   0,  0x00200005, tick_formation,                1, 0, 0,  128, &actor_defaults[14]},
    {&actor_models[90], 15, 101, 0,    0, 250,   0,  4,          NULL,                          1, 0, 0,  128, NULL               },
    {&actor_models[8],  2,  6,   2,    0, 500,   0,  4,          tick_random_displacement,      1, 0, 0,  128, NULL               },
    {&actor_models[9],  2,  6,   0,    0, 50,    0,  262,        tick_scaling_actor,            1, 3, 19, 128, NULL               },
    {&actor_models[89], 2,  6,   0,    1, 50,    0,  0x40020005, tick_rotating_follower,        1, 0, 0,  128, &actor_defaults[50]},
    {&actor_models[62], 2,  6,   0,    1, 0,     0,  0,          NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[24], 2,  6,   1026, 0, 150,   0,  0x00800000, tick_rotating_actor_165,       1, 0, 0,  0,   NULL               },
    {&actor_models[31], 2,  101, 2,    1, 250,   2,  0,          NULL,                          1, 0, 0,  0,   NULL               },
    {NULL,              2,  102, 2,    1, 250,   28, 0,          NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[33], 2,  4,   2,    0, 250,   28, 0,          NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[34], 2,  6,   2,    0, 250,   28, 0x02000000, NULL,                          2, 0, 0,  0,   NULL               },
    {&actor_models[35], 2,  1,   2,    0, 0,     0,  0,          NULL,                          1, 0, 0,  64,  NULL               },
    {NULL,              0,  100, 2,    1, 250,   0,  32768,      tick_pickup,                   1, 0, 0,  0,   NULL               },
    {&actor_models[93], 0,  1,   2,    1, 250,   0,  32770,      NULL,                          1, 3, 8,  0,   NULL               },
    {NULL,              2,  102, 2,    1, 250,   0,  16384,      NULL,                          1, 0, 0,  0,   NULL               },
    {NULL,              2,  102, 2,    1, 250,   0,  16384,      NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[7],  2,  6,   0,    0, 250,   0,  0,          NULL,                          1, 0, 0,  128, NULL               },
    {&actor_models[94], 2,  6,   2,    0, 150,   0,  0x02000005, tick_turn_cycle_attack,        2, 0, 0,  128, &actor_defaults[53]},
    {&actor_models[95], 2,  1,   2,    0, 0,     0,  0,          NULL,                          1, 0, 0,  128, NULL               },
    {&actor_models[20], 2,  6,   1026, 1, 250,   13, 0x42020000, tick_offset_pair,              2, 0, 0,  0,   NULL               },
    {&actor_models[21], 2,  1,   2,    1, 250,   13, 0,          NULL,                          1, 0, 0,  0,   NULL               },
    {&actor_models[25], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 2, 7,  0,   &actor_defaults[10]},
    {&actor_models[26], 13, 6,   2,    1, 250,   2,  66,         tick_emplacement,              1, 3, 9,  0,   &actor_defaults[11]},
};

const ACTOR_DEFINITION *actor_definition(uint32 object_type, uint32 variant)
{
    FUNCTION_MARKER(0x800901FC, "GAME.BIN");
    uint16 selection = (uint16)variant;
    if (object_type >= 20 && object_type <= 31)
        return &actor_definitions[selection == 0 ? object_type - 17 : selection == 1 ? 75 : 15];
    switch (object_type)
    {
        case 2:
            return &actor_definitions[21];
        case 3:
            return &actor_definitions[selection == 0 ? 16 : selection == 1 ? 74 : 21];
        case 4:
            return &actor_definitions[selection == 0 ? 18 : selection == 1 ? 74 : 21];
        case 6:
            return &actor_definitions[22];
        case 7:
            return &actor_definitions[28];
        case 8:
            return &actor_definitions[26];
        case 10:
            return &actor_definitions[selection == 0 ? 23 : selection == 1 ? 74 : 25];
        case 11:
            return &actor_definitions[15];
        case 12:
            return &actor_definitions[27];
        case 13:
            if (!selection)
                return &actor_definitions[98];
            if (selection == 1)
                return &actor_definitions[99];
            return &actor_definitions[94];
        case 15:
            return &actor_definitions[102];
        case 16:
            return &actor_definitions[103];

        case 32:
            return &actor_definitions[34];
        case 33:
            return &actor_definitions[29];
        case 36:
            return &actor_definitions[30];
        case 37:
            return &actor_definitions[33];
        case 38:
            return &actor_definitions[35];
        case 39:
            return &actor_definitions[36];
        case 40:
            return &actor_definitions[37];
        case 41:
            if (!selection)
                return &actor_definitions[31];
            if (selection == 1)
                return &actor_definitions[32];
            return &actor_definitions[33];
        case 48:
        case 49:
            return &actor_definitions[38];
        case 50:
        case 51:
            return &actor_definitions[39];
        case 52:
        case 53:
            return &actor_definitions[40];
        case 54:
        case 55:
            return &actor_definitions[41];
        case 56:
        case 57:
            return &actor_definitions[42];
        case 58:
        case 59:
            return &actor_definitions[43];
        case 60:
        case 61:
            return &actor_definitions[44];
        case 62:
        case 63:
            return &actor_definitions[45];
        case 64:
        case 65:
            return &actor_definitions[46];
        case 66:
        case 67:
        case 68:
        case 69:
            return &actor_definitions[47];
        case 70:
        case 71:
            return &actor_definitions[48];
        case 72:
        case 73:
            return &actor_definitions[49];
        case 74:
            return &actor_definitions[50];
        case 75:
            return &actor_definitions[51];
        case 76:
            return &actor_definitions[52];
        case 77:
            return &actor_definitions[53];
        case 149:
            return &actor_definitions[selection < 4 ? 63 + selection : 85];
        case 150:
            return &actor_definitions[selection == 0 ? 17 : selection == 1 ? 74 : 21];
        case 151:
            return &actor_definitions[selection == 0 ? 19 : selection == 1 ? 74 : 21];
        case 153:
            return &actor_definitions[selection < 4 ? 67 + selection : 85];
        case 156:
            return &actor_definitions[selection == 0 ? 20 : selection == 1 ? 74 : 21];
        case 157:
            return &actor_definitions[57];
        case 158:
            return &actor_definitions[58];
        case 159:
            if (!selection)
                return &actor_definitions[77];
            if (selection == 1)
                return &actor_definitions[78];
            return &actor_definitions[81];
        case 160:
        case 247:
            return &actor_definitions[89];
        case 161:
        case 168:
            return &actor_definitions[88];
        case 162:
            return &actor_definitions[61];
        case 163:
            return &actor_definitions[62];
        case 164:
            return &actor_definitions[95];
        case 165:
            return &actor_definitions[87];
        case 166:
            return &actor_definitions[97];
        case 167:
            return &actor_definitions[96];
        case 171:
            return &actor_definitions[94];
        case 172:
            return &actor_definitions[59];
        case 173:
            return &actor_definitions[60];
        case 174:
            if (!selection)
                return &actor_definitions[100];
            if (selection == 1)
                return &actor_definitions[101];
        default:
        {
            char text[56];
            snprintf(text, sizeof(text), "GetObjectDetails failed on object type %d", (sint32)object_type);
            native_pump();
            native_missing(0x800901FC, object_type, variant);
        }
        case 175:
            return &actor_definitions[72];
        case 180:
            return &actor_definitions[selection == 0 ? 24 : selection == 1 ? 74 : 25];
        case 181:
            return &actor_definitions[25];
        case 224:
            if (!selection)
                return &actor_definitions[55];
            if (selection == 1)
                return &actor_definitions[56];
            return &actor_definitions[57];
        case 229:
        case 230:
            return &actor_definitions[93];
        case 231:
            return &actor_definitions[71];
        case 232:
            return &actor_definitions[73];
        case 233:
            return &actor_definitions[74];
        case 234:
            return &actor_definitions[81];
        case 235:
            return &actor_definitions[79];
        case 236:
            return &actor_definitions[80];
        case 237:
            return &actor_definitions[83];
        case 238:
            return &actor_definitions[85];
        case 239:
            return &actor_definitions[86];
        case 240:
            return &actor_definitions[84];
        case 241:
            return &actor_definitions[54];
        case 242:
            return &actor_definitions[90];
        case 243:
        case 244:
        case 245:
        case 246:
            if (!selection)
                return &actor_definitions[91];
            if (selection == 1)
                return &actor_definitions[92];
            return &actor_definitions[89];
        case 248:
        case 249:
            return &actor_definitions[2];
        case 254:
            return &actor_definitions[82];
        case 255:
            return &actor_definitions[selection == 0 ? 0 : selection == 1 ? 76 : selection == 2 ? 75 : 2];
    }
}

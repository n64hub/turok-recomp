#ifndef __T1_ADDRESSES_H__
#define __T1_ADDRESSES_H__

// Where the game's own data and functions are that src/ and us.toml's hooks use, in the version of the game that is
// playing: src/main/versions.cpp has the table, a column for each version. C, since the generated code includes it.

#include <stdint.h>

struct t1_addresses {
    uint32_t main_size;           // the main program's size, unpacked
    uint32_t clock_rate;          // osClockRate
    uint32_t view_projection;     // the camera's float view-projection matrix, which the culling reads
    uint32_t view_matrix;         // the pointer to the Mtx the view loads and the camera makes
    uint32_t camera_to_world;     // the camera's float matrix to the world
    uint32_t cinematic;           // set while a cinematic plays
    uint32_t demo;                // the struct of the title's demo that plays
    uint32_t pad_data;            // the pads, as osContGetReadData gives them
    uint32_t retraces_a_frame;    // the retraces a frame is shown for
    uint32_t retraces_since_swap; // the retraces since the frame on the screen was swapped in
    uint32_t transform_point;     // function: a point (a1) through a matrix (a0), to a2
    uint32_t pyramid_planes;      // function: a view pyramid's planes, to a0
    uint32_t ground_box;          // function: the box on the ground of a1 points at a2, to a0
    uint32_t points_in_planes;    // function: whether any of a1 points at a2 is in the planes at a0
};

#ifdef __cplusplus
extern "C" {
#endif

extern const struct t1_addresses* const t1_address;

#ifdef __cplusplus
}
#endif

#endif

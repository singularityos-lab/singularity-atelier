#define _GNU_SOURCE
#include "core.h"
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    atomic_int owners;
    AtCloth *cloth;
    AtSdf *sdf;
    pthread_mutex_t guard;
    pthread_mutex_t shot_guard;
    float *shot_pos;
    float *shot_scalar;
    int shot_count;
    int shot_has_scalar;
    double shot_gap;
    float *scratch;
    int scratch_count;
    atomic_int frame;
    atomic_int substeps;
    atomic_int map;
    atomic_int steps;
    atomic_int running;
    int dressed;
    pthread_t worker;
} garment;

static garment *of(uint64_t handle)
{
    return (garment *)(uintptr_t)handle;
}

static float *numbers(size_t count)
{
    float *data = calloc(count ? count : 1, sizeof *data);
    if (!data)
        abort();
    return data;
}

uint64_t atelier_garment_new(int32_t dressed)
{
    garment *g = calloc(1, sizeof *g);
    if (!g)
        abort();
    g->owners = 1;
    g->cloth = at_cloth_new();
    g->dressed = dressed;
    g->substeps = 14;
    pthread_mutex_init(&g->guard, NULL);
    pthread_mutex_init(&g->shot_guard, NULL);
    return (uint64_t)(uintptr_t)g;
}

uint64_t atelier_garment_retain(uint64_t handle)
{
    if (handle)
        atomic_fetch_add(&of(handle)->owners, 1);
    return handle;
}

void atelier_garment_halt(uint64_t handle)
{
    garment *g = of(handle);
    if (!g || !atomic_exchange(&g->running, 0))
        return;
    pthread_join(g->worker, NULL);
}

void atelier_garment_release(uint64_t handle)
{
    garment *g = of(handle);
    if (!g || atomic_fetch_sub(&g->owners, 1) != 1)
        return;
    atelier_garment_halt(handle);
    at_cloth_free(g->cloth);
    if (g->sdf)
        at_sdf_free(g->sdf);
    pthread_mutex_destroy(&g->guard);
    pthread_mutex_destroy(&g->shot_guard);
    free(g->shot_pos);
    free(g->shot_scalar);
    free(g->scratch);
    free(g);
}

void atelier_garment_lock(uint64_t handle)
{
    pthread_mutex_lock(&of(handle)->guard);
}

void atelier_garment_unlock(uint64_t handle)
{
    pthread_mutex_unlock(&of(handle)->guard);
}

void atelier_garment_uncollide(uint64_t handle)
{
    at_cloth_set_collider(of(handle)->cloth, NULL, 0);
}

void atelier_garment_collide(uint64_t handle, const float *positions, int32_t vertices, const uint32_t *triangles,
                             int32_t triangle_count, double cell, double margin, double offset)
{
    garment *g = of(handle);
    at_cloth_set_collider(g->cloth, NULL, 0);
    if (g->sdf)
        at_sdf_free(g->sdf);
    g->sdf = at_sdf_build(positions, vertices, triangles, triangle_count, cell, margin);
    at_cloth_set_collider(g->cloth, g->sdf, offset);
}

/* Tells how far a place is from the surface under the cloth, or one part of the slope there. */
double atelier_garment_distance(uint64_t handle, double x, double y, double z, int32_t part)
{
    float slope[3] = { 0, 0, 0 };
    float far = at_sdf_sample(of(handle)->sdf, (float)x, (float)y, (float)z, slope);
    return part < 0 ? far : slope[part];
}

static AtFabric singles(const double *v)
{
    AtFabric result = { (float)v[0], (float)v[1], (float)v[2], (float)v[3], (float)v[4], (float)v[5],
                        (float)v[6], (float)v[7], (float)v[8], (float)v[9], (float)v[10] };
    return result;
}

int32_t atelier_garment_add_fabric(uint64_t handle, const double *fabric)
{
    AtFabric values = singles(fabric);
    return at_cloth_add_fabric(of(handle)->cloth, &values);
}

void atelier_garment_set_fabric(uint64_t handle, int32_t index, const double *fabric)
{
    AtFabric values = singles(fabric);
    at_cloth_set_fabric(of(handle)->cloth, index, &values);
}

void atelier_garment_add_particle(uint64_t handle, double x, double y, double z, double u, double v, int32_t piece)
{
    at_cloth_add_particle(of(handle)->cloth, x, y, z, u, v, piece);
}

void atelier_garment_add_triangle(uint64_t handle, int32_t a, int32_t b, int32_t c, int32_t fabric)
{
    at_cloth_add_triangle(of(handle)->cloth, a, b, c, fabric);
}

void atelier_garment_add_seam(uint64_t handle, int32_t i, int32_t j, int32_t k, double w, double gap)
{
    at_cloth_add_seam(of(handle)->cloth, i, j, k, w, gap);
}

void atelier_garment_clear_seams(uint64_t handle)
{
    at_cloth_clear_seams(of(handle)->cloth);
}

void atelier_garment_finish(uint64_t handle, double extra)
{
    garment *g = of(handle);
    at_cloth_finalize(g->cloth);
    at_cloth_separate(g->cloth, extra);
}

void atelier_garment_prepare(uint64_t handle)
{
    garment *g = of(handle);
    free(g->scratch);
    g->scratch_count = at_cloth_count(g->cloth);
    g->scratch = numbers((size_t)g->scratch_count);
}

int32_t atelier_garment_count(uint64_t handle)
{
    return at_cloth_count(of(handle)->cloth);
}

int32_t atelier_garment_triangles(uint64_t handle)
{
    return at_cloth_triangle_count(of(handle)->cloth);
}

double atelier_garment_position(uint64_t handle, int32_t index)
{
    return at_cloth_positions(of(handle)->cloth)[index];
}

void atelier_garment_pin(uint64_t handle, int32_t index, int32_t pinned)
{
    at_cloth_pin(of(handle)->cloth, index, pinned);
}

void atelier_garment_grab(uint64_t handle, int32_t index, double x, double y, double z, double radius)
{
    at_cloth_grab(of(handle)->cloth, index, x, y, z, radius);
}

void atelier_garment_grab_move(uint64_t handle, double x, double y, double z)
{
    at_cloth_grab_move(of(handle)->cloth, x, y, z);
}

void atelier_garment_let_go(uint64_t handle)
{
    at_cloth_release(of(handle)->cloth);
}

double atelier_garment_motion(uint64_t handle)
{
    return at_cloth_kinetic(of(handle)->cloth);
}

int32_t atelier_garment_setting(uint64_t handle, int32_t which)
{
    garment *g = of(handle);
    switch (which) {
    case 0:
        return atomic_load(&g->frame);
    case 1:
        return atomic_load(&g->substeps);
    case 2:
        return atomic_load(&g->map);
    case 3:
        return atomic_load(&g->steps);
    default:
        return atomic_load(&g->running);
    }
}

void atelier_garment_set_setting(uint64_t handle, int32_t which, int32_t value)
{
    garment *g = of(handle);
    if (which == 0)
        atomic_store(&g->frame, value);
    if (which == 1)
        atomic_store(&g->substeps, value);
    if (which == 2)
        atomic_store(&g->map, value);
}

static void publish(garment *g)
{
    int count = at_cloth_count(g->cloth);
    int map = atomic_load(&g->map);
    if (map == 1)
        at_cloth_strain(g->cloth, g->scratch);
    else if (map == 2)
        at_cloth_distance(g->cloth, g->scratch);
    float gap = at_cloth_seam_gap(g->cloth);
    pthread_mutex_lock(&g->shot_guard);
    if (g->shot_count != count || !g->shot_pos) {
        free(g->shot_pos);
        free(g->shot_scalar);
        g->shot_pos = numbers((size_t)count * 3);
        g->shot_scalar = numbers((size_t)count);
        g->shot_count = count;
    }
    memcpy(g->shot_pos, at_cloth_positions(g->cloth), (size_t)count * 3 * sizeof(float));
    g->shot_has_scalar = map != 0;
    if (g->shot_has_scalar)
        memcpy(g->shot_scalar, g->scratch, (size_t)count * sizeof(float));
    g->shot_gap = gap;
    pthread_mutex_unlock(&g->shot_guard);
}

static double limit(double value, double low, double high)
{
    return value < low ? low : value > high ? high : value;
}

void atelier_garment_step(uint64_t handle)
{
    garment *g = of(handle);
    pthread_mutex_lock(&g->guard);
    int frame = atomic_load(&g->frame);
    double gap = frame < 300 ? at_cloth_seam_gap(g->cloth) : 0;
    at_cloth_set_gravity(g->cloth, (float)(9810 * limit((30 - gap) / 22, 0, 1)));
    if (!g->dressed)
        at_cloth_set_drag(g->cloth, frame < 300 && gap > 5 ? 0.9f : (frame < 420 ? 0.97f : 1.0f));
    at_cloth_step(g->cloth, 1.0f / 60, atomic_load(&g->substeps));
    atomic_fetch_add(&g->frame, 1);
    publish(g);
    pthread_mutex_unlock(&g->guard);
}

void atelier_garment_refresh(uint64_t handle)
{
    garment *g = of(handle);
    if (pthread_mutex_trylock(&g->guard) != 0)
        return;
    publish(g);
    pthread_mutex_unlock(&g->guard);
}

/* Copies the last published frame of one piece. Gives -1 without a frame, 1 with colours, 0 without. */
int32_t atelier_garment_snapshot(uint64_t handle, int32_t first, int32_t count, float *positions, float *scalars)
{
    garment *g = of(handle);
    int32_t result = -1;
    pthread_mutex_lock(&g->shot_guard);
    if (g->shot_pos && g->shot_count == at_cloth_count(g->cloth)) {
        memcpy(positions, g->shot_pos + (size_t)first * 3, (size_t)count * 3 * sizeof(float));
        if (g->shot_has_scalar)
            memcpy(scalars, g->shot_scalar + first, (size_t)count * sizeof(float));
        result = g->shot_has_scalar;
    }
    pthread_mutex_unlock(&g->shot_guard);
    return result;
}

double atelier_garment_gap(uint64_t handle)
{
    return of(handle)->shot_gap;
}

static void hold_scratch(uint64_t handle)
{
    garment *g = of(handle);
    if (g->scratch == NULL || g->scratch_count != at_cloth_count(g->cloth))
        atelier_garment_prepare(handle);
}

double atelier_garment_most_strain(uint64_t handle)
{
    garment *g = of(handle);
    double worst = 0;
    hold_scratch(handle);
    at_cloth_strain(g->cloth, g->scratch);
    for (int i = 0; i < g->scratch_count; i++)
        if (g->scratch[i] > worst)
            worst = g->scratch[i];
    return worst;
}

double atelier_garment_least_distance(uint64_t handle)
{
    garment *g = of(handle);
    double best = INFINITY;
    hold_scratch(handle);
    at_cloth_distance(g->cloth, g->scratch);
    for (int i = 0; i < g->scratch_count; i++)
        if (g->scratch[i] < best)
            best = g->scratch[i];
    return best;
}

static int64_t now_micros(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}

static void *work(void *data)
{
    garment *g = data;
    while (atomic_load(&g->running)) {
        int64_t begun = now_micros();
        atelier_garment_step((uint64_t)(uintptr_t)g);
        atomic_fetch_add(&g->steps, 1);
        int64_t spent = now_micros() - begun;
        int64_t rest = spent < 15000 ? 16000 - spent : 1000;
        struct timespec pause = { 0, rest * 1000 };
        nanosleep(&pause, NULL);
    }
    return NULL;
}

int32_t atelier_garment_run(uint64_t handle)
{
    garment *g = of(handle);
    if (atomic_exchange(&g->running, 1))
        return 1;
    if (pthread_create(&g->worker, NULL, work, g) != 0) {
        atomic_store(&g->running, 0);
        return 0;
    }
    pthread_setname_np(g->worker, "atelier-cloth");
    return 1;
}

typedef struct {
    double *points;
    int *triangles;
    int point_count;
    int triangle_count;
} mesh;

uint64_t atelier_triangulate(const double *boundary, int32_t count, double spacing)
{
    mesh *m = calloc(1, sizeof *m);
    if (!m)
        abort();
    at_triangulate(boundary, count, NULL, 0, spacing, &m->points, &m->point_count, &m->triangles, &m->triangle_count);
    return (uint64_t)(uintptr_t)m;
}

int32_t atelier_mesh_points(uint64_t handle)
{
    return ((mesh *)(uintptr_t)handle)->point_count;
}

int32_t atelier_mesh_triangles(uint64_t handle)
{
    return ((mesh *)(uintptr_t)handle)->triangle_count;
}

double atelier_mesh_point(uint64_t handle, int32_t index)
{
    return ((mesh *)(uintptr_t)handle)->points[index];
}

int32_t atelier_mesh_corner(uint64_t handle, int32_t index)
{
    return ((mesh *)(uintptr_t)handle)->triangles[index];
}

void atelier_mesh_release(uint64_t handle)
{
    mesh *m = (mesh *)(uintptr_t)handle;
    if (!m)
        return;
    at_free(m->points);
    at_free(m->triangles);
    free(m);
}
